#include "AmSender.h"
#include "AmDds.h"
#include "Logger.h"
#include "Tab5Board.h"
#include <Arduino.h>
#include <driver/gpio.h>
#include <esp_rom_sys.h>

namespace
{
    constexpr gpio_num_t Fsync = static_cast<gpio_num_t>(Tab5Board::AmFsync); ///< FSYNC des Bausteins
    constexpr gpio_num_t Sclk = static_cast<gpio_num_t>(Tab5Board::AmSclk);   ///< SCLK des Bausteins
    constexpr gpio_num_t Sdata = static_cast<gpio_num_t>(Tab5Board::AmSdata); ///< SDATA des Bausteins
    constexpr gpio_num_t ReleaseOrder[] = {Sclk, Sdata, Fsync};               ///< Reihenfolge beim Freigeben: SCLK fällt, solange FSYNC noch High ist, der Baustein zählt die Flanke dann nicht
    constexpr gpio_drive_cap_t WeakDrive = GPIO_DRIVE_CAP_0;                  ///< Schwächste Treiberstufe wie an den Leitungen zum Bluetooth-Sender. Begrenzt den Strom an einer falsch beschalteten Leitung und reicht für den langsamen Takt
    constexpr uint32_t EdgeUs = 2;            ///< Wartezeit nach jeder Flanke in µs. Der Baustein verlangt nur 10 ns je Takthälfte, die Pause lässt den Pegel an der schwachen Treiberstufe sicher einschwingen
    constexpr uint32_t StartDelayMs = 500;    ///< Frühestens so lange nach dem Einschalten der Versorgung wird geschrieben, damit Regler und Oszillator der Platine stehen
    constexpr uint32_t RefreshMs = 10000;     ///< Abstand, in dem der Stand ohne Änderung neu geschrieben wird

    /** @brief Stellt pin auf Eingang mit Pull-down. Der Ausgang treibt danach nicht mehr. */
    bool makeInput(gpio_num_t pin)
    {
        gpio_config_t config = {};
        config.pin_bit_mask = 1ULL << pin;
        config.mode = GPIO_MODE_INPUT;
        config.pull_up_en = GPIO_PULLUP_DISABLE;
        config.pull_down_en = GPIO_PULLDOWN_ENABLE;
        config.intr_type = GPIO_INTR_DISABLE;
        return gpio_config(&config) == ESP_OK;
    }

    /** @brief Macht pin zum Ausgang mit dem Pegel high, der Eingang bleibt zum Rücklesen an. Der Pegel steht, bevor der Ausgang treibt. */
    bool makeOutput(gpio_num_t pin, bool high)
    {
        gpio_config_t config = {};
        config.pin_bit_mask = 1ULL << pin;
        config.mode = GPIO_MODE_INPUT_OUTPUT;
        config.pull_up_en = GPIO_PULLUP_DISABLE;
        config.pull_down_en = GPIO_PULLDOWN_DISABLE;
        config.intr_type = GPIO_INTR_DISABLE;
        return gpio_set_level(pin, high) == ESP_OK && gpio_config(&config) == ESP_OK && gpio_set_level(pin, high) == ESP_OK && gpio_set_drive_capability(pin, WeakDrive) == ESP_OK;
    }

    /** @brief Die drei Leitungen für AmDds::shift(): setzt den Pegel, wartet EdgeUs und zählt, wenn die Leitung ihn nicht annimmt. */
    struct Lines
    {
        uint32_t faults = 0; ///< Nicht angenommene Pegel

        void put(gpio_num_t pin, bool high)
        {
            gpio_set_level(pin, high);
            esp_rom_delay_us(EdgeUs);
            if ((gpio_get_level(pin) != 0) != high)
                ++faults;
        }

        void fsync(bool high)
        {
            put(Fsync, high);
        }

        void sclk(bool high)
        {
            put(Sclk, high);
        }

        void sdata(bool high)
        {
            put(Sdata, high);
        }
    };
}

uint8_t AmSender::releaseAfterReset()
{
    uint8_t released = 0;
    constexpr gpio_num_t pins[] = {Fsync, Sclk, Sdata};
    for (gpio_num_t pin : ReleaseOrder)
    {
        gpio_io_config_t config{};
        if (gpio_get_io_config(pin, &config) != ESP_OK || !config.oe)
            continue;
        makeInput(pin);
        for (size_t i = 0; i < 3; ++i)
            if (pins[i] == pin)
                released |= static_cast<uint8_t>(1u << i);
    }
    return released;
}

void AmSender::set(uint8_t mode, uint32_t khz)
{
    if (!AmDds::validMode(mode) || !AmDds::validKhz(khz) || (mode == m_mode && khz == m_khz))
        return;
    m_mode = mode;
    m_khz = khz;
    m_pending = true;
}

bool AmSender::drive()
{
    // SCLK zuerst: Aus der Ruhe mit Pull-down steigt es bei FSYNC Low, der Baustein zählt nur fallende Flanken. Danach wählt FSYNC High ihn ab.
    const bool ok = makeOutput(Sclk, true) && makeOutput(Fsync, true) && makeOutput(Sdata, false);
    if (!ok)
    {
        release();
        return false;
    }
    m_driven = m_engaged = true;
    return true;
}

void AmSender::release()
{
    for (gpio_num_t pin : ReleaseOrder)
        makeInput(pin);
    m_driven = false;
}

void AmSender::write(uint32_t now, bool changed)
{
    if (!m_driven && !drive())
    {
        ++m_faults;
        if (changed)
            LOG_ERROR("AM Leitungen lassen sich nicht einstellen");
        m_writtenAt = now;
        return;
    }
    uint16_t words[AmDds::MaxWords];
    size_t count;
    const bool on = m_mode == AmDds::ModeOn;
    if (on)
    {
        count = AmDds::carrier(words, m_khz, m_fresh, m_second);
        m_second = !m_fresh && !m_second;
        m_fresh = false;
        m_word = AmDds::frequencyWord(m_khz * 1000u);
    }
    else
    {
        count = AmDds::silence(words);
        m_fresh = true;
    }
    Lines lines;
    for (size_t i = 0; i < count; ++i)
        AmDds::shift(lines, words[i]);
    m_carrier = on;
    m_faults += lines.faults;
    ++m_writes;
    m_writtenAt = now;
    if (!changed)
        return;
    if (on)
        LOG_INFO_F("AM Sender an: %lu kHz, Frequenzwort 0x%07lx bei %lu Hz Takt, %u Worte, Leitungen %s", static_cast<unsigned long>(m_khz), static_cast<unsigned long>(m_word), static_cast<unsigned long>(AmDds::MclkHz), static_cast<unsigned>(count), lines.faults ? "FEHLER" : "ok");
    else
        LOG_INFO_F("AM Sender aus: Baustein stumm geschaltet, Leitungen %s", lines.faults ? "FEHLER" : "ok");
}

void AmSender::service(uint32_t now, bool powered)
{
    if (!powered)
    {
        // Getriebene Leitungen speisten die stromlose Platine über die Schutzdioden des Bausteins.
        if (m_driven)
            release();
        m_powered = m_carrier = false;
        return;
    }
    if (!m_powered)
    {
        m_powered = true;
        m_poweredAt = now;
        m_fresh = true;
        m_pending = true;
    }
    if (m_mode == AmDds::ModeUnused && !m_engaged)
        return;
    if (now - m_poweredAt < StartDelayMs)
        return;
    if (!m_pending && now - m_writtenAt < RefreshMs)
        return;
    const bool changed = m_pending;
    m_pending = false;
    write(now, changed);
}

AmSender::Status AmSender::status() const
{
    Status status;
    status.mode = m_mode;
    status.khz = m_khz;
    status.powered = m_powered;
    status.driven = m_driven;
    status.carrier = m_carrier;
    status.word = m_word;
    status.writes = m_writes;
    status.faults = m_faults;
    return status;
}
