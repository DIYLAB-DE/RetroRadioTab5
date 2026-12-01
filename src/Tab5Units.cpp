#include "Tab5Units.h"
#include "Logger.h"
#include <Arduino.h>
#include <M5Unified.h>
#include <esp_heap_caps.h>

namespace
{
    constexpr uint8_t EncoderAddress = 0x41, KeysAddress = 0x47; ///< M5Stack 8Encoder und ByteButton im Auslieferungszustand
    constexpr uint8_t PairAddress[2] = {0, 0};                   ///< Die beiden einzelnen Drehgeber für Lautstärke und Sender. 0 heißt noch nicht festgelegt und wird nie gefunden. Ihr Treiber folgt mit den Adressen
    constexpr uint32_t Frequency = 100000;                       ///< Bustakt in Hz
    constexpr uint32_t ReadGapUs = 200;                          ///< Pause zwischen Registeradresse und Lesen
    constexpr uint8_t EncoderCounter = 0x00, EncoderButton = 0x50, EncoderRgb = 0x70; ///< 8Encoder: Zähler (4 Byte, Little Endian, je Drehgeber + 4), Taster (je + 1, 0 gedrückt), LED (R, G, B, je + 3)
    constexpr uint8_t KeysStatus = 0x00, KeysLevel = 0x10, KeysLedMode = 0x19, KeysRgb = 0x20; ///< ByteButton: Maske (Bit 0 gedrückt), Helligkeit (je LED + 1), LED-Modus (0 lässt die Firmware die LEDs stellen), Farbe (B, G, R, 0, je LED + 4)
    constexpr uint32_t SettleMs = 1000;                          ///< Anlaufzeit der Einheiten nach dem Einschalten der Bus-5-V
    constexpr uint32_t CycleMs = 40;                             ///< Takt der Abfrage
    constexpr uint32_t SearchMs = 2000;                          ///< Abstand der Suche nach fehlenden Einheiten
    constexpr uint8_t ErrorLimit = 5;                            ///< Fehlerrunden in Folge, nach denen eine Einheit als abgezogen gilt
    constexpr uint8_t LedWritesPerCycle = 4;                     ///< Obergrenze der LEDs, die eine Runde überträgt
    constexpr UBaseType_t EventSlots = 16;                       ///< Länge der Ereignisqueue
    constexpr uint32_t StackBytes = 6144;                        ///< Stack des Tasks im PSRAM

    /** @brief Fragt eine Adresse an Port A ab. @return true, wenn ein Gerät antwortet. */
    bool answers(uint8_t address)
    {
        return M5.Ex_I2C.scanID(address, Frequency);
    }
}

bool Tab5Units::begin()
{
    if (m_task)
        return true;
    m_events = xQueueCreate(EventSlots, sizeof(UnitControls::Event));
    if (!m_events)
        return false;
    // Der Stack liegt im PSRAM. Das ist zulässig, weil der Task nie in den Flash schreibt.
    if (xTaskCreatePinnedToCoreWithCaps(task, "units", StackBytes, this, 1, &m_task, 0, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT) == pdPASS)
        return true;
    m_task = nullptr;
    return false;
}

void Tab5Units::start()
{
    if (m_task)
        xTaskNotifyGive(m_task);
}

bool Tab5Units::poll(UnitControls::Event &event)
{
    return m_events && xQueueReceive(m_events, &event, 0) == pdPASS;
}

void Tab5Units::setLeds(const UnitControls::Leds &leds)
{
    portENTER_CRITICAL(&m_lock);
    m_wanted = leds;
    portEXIT_CRITICAL(&m_lock);
}

bool Tab5Units::takeScan(Scan &scan)
{
    const uint32_t revision = m_scanRevision.load();
    if (revision == m_scanTaken)
        return false;
    m_scanTaken = revision;
    portENTER_CRITICAL(&m_lock);
    scan = m_scan;
    portEXIT_CRITICAL(&m_lock);
    return true;
}

Tab5Units::Stats Tab5Units::stats() const
{
    Stats out;
    out.cycles = m_cycles.load();
    out.errors = m_errors.load();
    out.dropped = m_dropped.load();
    out.lastUs = m_lastUs.load();
    out.maxUs = m_maxUs.load();
    out.encoder = m_encoderShown.load();
    out.keys = m_keysShown.load();
    return out;
}

void Tab5Units::task(void *self)
{
    static_cast<Tab5Units *>(self)->run();
}

void Tab5Units::run()
{
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
    vTaskDelay(pdMS_TO_TICKS(SettleMs));
    TickType_t wake = xTaskGetTickCount();
    uint32_t searchAt = millis();
    for (;;)
    {
        const uint32_t began = micros(), now = millis();
        if ((!m_encoder || !m_keys) && static_cast<int32_t>(now - searchAt) >= 0)
        {
            search();
            searchAt = now + SearchMs;
        }
        if (m_encoder)
            pollEncoder(now);
        if (m_keys)
            pollKeys(now);
        if (m_encoder || m_keys)
            writeLeds();
        const uint32_t took = micros() - began;
        m_lastUs.store(took);
        if (took > m_maxUs.load())
            m_maxUs.store(took);
        m_cycles.fetch_add(1);
        vTaskDelayUntil(&wake, pdMS_TO_TICKS(CycleMs));
    }
}

void Tab5Units::search()
{
    if (!m_open)
    {
        const int sda = M5.Ex_I2C.getSDA(), scl = M5.Ex_I2C.getSCL();
        if (sda < 0 || scl < 0)
            return;
        // Eine auf Low gezogene Leitung gilt als blockierter Bus und wird nicht abgefragt, etwa mit Einheiten ohne Bus-5-V.
        pinMode(sda, INPUT_PULLUP);
        pinMode(scl, INPUT_PULLUP);
        delayMicroseconds(50);
        if (!digitalRead(sda) || !digitalRead(scl))
        {
            if (!m_blocked || !m_scanned)
            {
                Scan scan;
                scan.blocked = true;
                publish(scan);
                LOG_INFO("UNITS Port A blockiert, SDA oder SCL liegt auf Low");
            }
            m_blocked = m_scanned = true;
            return;
        }
        if (!M5.Ex_I2C.begin())
            return;
        m_open = true;
    }
    const bool encoder = m_encoder || answers(EncoderAddress), keys = m_keys || answers(KeysAddress);
    const bool pair = PairAddress[0] && PairAddress[1] && answers(PairAddress[0]) && answers(PairAddress[1]);
    if (m_scanned && !m_blocked && encoder == m_encoder && keys == m_keys && pair == m_pair)
        return;
    Scan scan;
    for (uint8_t address = 0x08; address < 0x78; ++address)
        if (answers(address))
            scan.found[address >> 3] |= 1U << (address & 7);
    scan.set = UnitControls::chooseSet(pair, encoder, keys);
    // 8Encoder und ByteButton arbeiten nur als Bediensatz Units, neben den einzelnen Drehgebern ruhen sie.
    const bool units = scan.set == UnitControls::Set::Units;
    if (units && encoder && !m_encoder)
        m_encoder = attachEncoder();
    if (units && keys && !m_keys)
        m_keys = attachKeys();
    m_pair = pair;
    m_blocked = false;
    m_scanned = true;
    scan.encoder = m_encoder;
    scan.keys = m_keys;
    m_encoderShown.store(m_encoder);
    m_keysShown.store(m_keys);
    publish(scan);
    const char *name = scan.set == UnitControls::Set::EncoderPair ? "Drehgeberpaar" : units ? "Units"
                                                                                            : "keiner";
    LOG_INFO_F("UNITS Bediensatz=%s 8Encoder=%u ByteButton=%u", name, m_encoder, m_keys);
}

bool Tab5Units::attachEncoder()
{
    for (uint8_t i = 0; i < UnitControls::Knobs; ++i)
    {
        uint8_t data[4], raw = 1;
        if (!read(EncoderAddress, EncoderCounter + i * 4, data, sizeof(data)) || !read(EncoderAddress, EncoderButton + i, &raw, 1))
            return false;
        m_counter[i] = static_cast<int32_t>(static_cast<uint32_t>(data[0]) | static_cast<uint32_t>(data[1]) << 8 | static_cast<uint32_t>(data[2]) << 16 | static_cast<uint32_t>(data[3]) << 24);
        m_knobDown[i] = raw == 0;
        m_knobLedValid[i] = false;
    }
    m_encoderErrors = 0;
    send(UnitControls::Event::Type::Reset, 0, 0, millis());
    return true;
}

bool Tab5Units::attachKeys()
{
    uint8_t raw = 0xFF;
    if (!M5.Ex_I2C.writeRegister8(KeysAddress, KeysLedMode, 0, Frequency) || !read(KeysAddress, KeysStatus, &raw, 1))
        return false;
    m_mask = static_cast<uint8_t>(~raw);
    for (bool &valid : m_keyLedValid)
        valid = false;
    m_keysErrors = 0;
    send(UnitControls::Event::Type::Reset, 0, 0, millis());
    return true;
}

void Tab5Units::pollEncoder(uint32_t now)
{
    bool ok = true;
    for (uint8_t i = 0; i < UnitControls::Knobs; ++i)
    {
        uint8_t data[4], raw = 1;
        if (!read(EncoderAddress, EncoderCounter + i * 4, data, sizeof(data)) || !read(EncoderAddress, EncoderButton + i, &raw, 1))
        {
            ok = false;
            continue;
        }
        const uint32_t counter = static_cast<uint32_t>(data[0]) | static_cast<uint32_t>(data[1]) << 8 | static_cast<uint32_t>(data[2]) << 16 | static_cast<uint32_t>(data[3]) << 24;
        // Der gemerkte Stand rückt erst mit einem angenommenen Ereignis nach, bei voller Queue wächst der Schritt bis zur nächsten Runde.
        const int32_t moved = static_cast<int32_t>(counter - static_cast<uint32_t>(m_counter[i]));
        if (moved && send(UnitControls::Event::Type::Turn, i, moved, now))
            m_counter[i] = static_cast<int32_t>(counter);
        const bool down = raw == 0;
        if (raw <= 1 && down != m_knobDown[i] && send(UnitControls::Event::Type::Knob, i, down, now))
            m_knobDown[i] = down;
    }
    judge(m_encoderErrors, ok, m_encoder, "8Encoder");
}

void Tab5Units::pollKeys(uint32_t now)
{
    uint8_t raw = 0xFF;
    const bool ok = read(KeysAddress, KeysStatus, &raw, 1);
    const uint8_t mask = static_cast<uint8_t>(~raw);
    if (ok && mask != m_mask && send(UnitControls::Event::Type::Keys, 0, mask, now))
        m_mask = mask;
    judge(m_keysErrors, ok, m_keys, "ByteButton");
}

void Tab5Units::writeLeds()
{
    UnitControls::Leds wanted;
    portENTER_CRITICAL(&m_lock);
    wanted = m_wanted;
    portEXIT_CRITICAL(&m_lock);
    uint8_t writes = 0;
    bool encoderOk = true, keysOk = true;
    for (uint8_t i = 0; m_encoder && i < UnitControls::Knobs && writes < LedWritesPerCycle; ++i)
    {
        if (m_knobLedValid[i] && m_knobLed[i] == wanted.knob[i])
            continue;
        ++writes;
        const uint8_t rgb[3] = {static_cast<uint8_t>(wanted.knob[i] >> 16), static_cast<uint8_t>(wanted.knob[i] >> 8), static_cast<uint8_t>(wanted.knob[i])};
        m_knobLedValid[i] = M5.Ex_I2C.writeRegister(EncoderAddress, EncoderRgb + i * 3, rgb, sizeof(rgb), Frequency);
        m_knobLed[i] = wanted.knob[i];
        encoderOk &= m_knobLedValid[i];
    }
    for (uint8_t i = 0; m_keys && i < UnitControls::KeyLeds && writes < LedWritesPerCycle; ++i)
    {
        if (m_keyLedValid[i] && m_keyLed[i] == wanted.key[i] && m_keyLevel[i] == wanted.level[i])
            continue;
        ++writes;
        const uint8_t bgr[4] = {static_cast<uint8_t>(wanted.key[i]), static_cast<uint8_t>(wanted.key[i] >> 8), static_cast<uint8_t>(wanted.key[i] >> 16), 0};
        m_keyLedValid[i] = M5.Ex_I2C.writeRegister8(KeysAddress, KeysLevel + i, wanted.level[i], Frequency) && M5.Ex_I2C.writeRegister(KeysAddress, KeysRgb + i * 4, bgr, sizeof(bgr), Frequency);
        m_keyLed[i] = wanted.key[i];
        m_keyLevel[i] = wanted.level[i];
        keysOk &= m_keyLedValid[i];
    }
    // Ein gescheiterter Schreibzugriff zählt nur als Fehler, die Abfrage derselben Runde hat über die Einheit schon geurteilt.
    if (!encoderOk || !keysOk)
        m_errors.fetch_add(1);
}

void Tab5Units::judge(uint8_t &errors, bool ok, bool &present, const char *name)
{
    if (ok)
    {
        errors = 0;
        return;
    }
    m_errors.fetch_add(1);
    if (++errors < ErrorLimit)
        return;
    present = false;
    errors = 0;
    // Die nächste Suche liest die Adressliste neu, damit die Infoseite die abgezogene Einheit nicht weiter nennt.
    m_scanned = false;
    m_encoderShown.store(m_encoder);
    m_keysShown.store(m_keys);
    send(UnitControls::Event::Type::Reset, 0, 0, millis());
    LOG_INFO_F("UNITS %s antwortet nicht mehr", name);
    if (!m_encoder && !m_keys && m_open)
    {
        // Ohne Einheit gibt der Task den Bus frei, die nächste Suche prüft dann zuerst wieder, ob beide Leitungen frei sind.
        M5.Ex_I2C.release();
        m_open = false;
    }
}

void Tab5Units::publish(const Scan &scan)
{
    portENTER_CRITICAL(&m_lock);
    m_scan = scan;
    portEXIT_CRITICAL(&m_lock);
    m_scanRevision.fetch_add(1);
}

bool Tab5Units::send(UnitControls::Event::Type type, uint8_t index, int32_t value, uint32_t now)
{
    UnitControls::Event event;
    event.type = type;
    event.index = index;
    event.value = value;
    event.at = now;
    if (xQueueSend(m_events, &event, 0) == pdPASS)
        return true;
    m_dropped.fetch_add(1);
    return false;
}

bool Tab5Units::read(uint8_t address, uint8_t reg, uint8_t *data, size_t length)
{
    const bool addressed = M5.Ex_I2C.start(address, false, Frequency) && M5.Ex_I2C.write(reg);
    if (!M5.Ex_I2C.stop() || !addressed)
        return false;
    delayMicroseconds(ReadGapUs);
    const bool received = M5.Ex_I2C.start(address, true, Frequency) && M5.Ex_I2C.read(data, length, true);
    return M5.Ex_I2C.stop() && received;
}
