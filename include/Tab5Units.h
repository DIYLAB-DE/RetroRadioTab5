#ifndef TAB5_UNITS_H
#define TAB5_UNITS_H

#include "UnitControls.h"
#include <atomic>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <freertos/task.h>

/** @brief Bedieneinheiten an Port A (externer I2C-Bus, SDA 53, SCL 54): M5Stack 8Encoder an 0x41 und ByteButton an 0x47. Ein eigener Task sucht sie, fragt sie ab und überträgt die LEDs. Der UI-Task holt fertige Ereignisse aus einer Queue und wartet nie am Bus. Port A gehört ab start() allein diesem Task. */
class Tab5Units
{
public:
    /** @brief Ergebnis einer Suche an Port A, für die Infoseite und das Log. */
    struct Scan
    {
        bool blocked = false;                             ///< SDA oder SCL lag auf Low, es wurde nicht abgefragt
        uint8_t found[16]{};                              ///< Bitfeld der antwortenden Adressen 0..127
        UnitControls::Set set = UnitControls::Set::None;  ///< Gewählter Bediensatz
        bool encoder = false, keys = false;               ///< 8Encoder und ByteButton in Betrieb
    };

    /** @brief Zähler des Tasks für die Diagnose. */
    struct Stats
    {
        uint32_t cycles = 0, errors = 0, dropped = 0; ///< Abfragerunden, gescheiterte Buszugriffe, wegen voller Queue aufgeschobene Ereignisse
        uint32_t lastUs = 0, maxUs = 0;               ///< Dauer der letzten und der längsten Runde am Bus in Mikrosekunden
        bool encoder = false, keys = false;           ///< 8Encoder und ByteButton in Betrieb
    };

    /** @brief Legt Queue und Task an. Der Task wartet danach auf start(). @return false ohne Speicher, dann bleibt Port A unbenutzt. */
    bool begin();
    /** @brief Gibt die Suche frei, sobald die Bus-5-V geschaltet sind. Der Task wartet danach selbst, bis die Einheiten hochgelaufen sind. */
    void start();
    /** @brief Holt das nächste Ereignis, ohne zu warten. Nur im UI-Task. @return false ohne Ereignis. */
    bool poll(UnitControls::Event &event);
    /** @brief Übergibt das Wunschbild der LEDs. Der Task überträgt nur Änderungen. Nur im UI-Task. */
    void setLeds(const UnitControls::Leds &leds);
    /** @brief Liefert ein neues Suchergebnis genau einmal. @return false ohne neues Ergebnis. */
    bool takeScan(Scan &scan);
    /** @brief Liefert die Zähler des Tasks. */
    Stats stats() const;

    /** @brief Meldet, ob gerade eine Bedieneinheit in Betrieb ist. Ohne sie rechnet der UI-Task weder Logik noch LEDs. */
    bool active() const
    {
        return m_encoderShown.load() || m_keysShown.load();
    }

private:
    /** @brief Einstieg des Tasks. @param self Zeiger auf das Objekt. */
    static void task(void *self);
    /** @brief Schleife des Tasks: suchen, abfragen, LEDs übertragen, im festen Takt. */
    void run();
    /** @brief Öffnet Port A, wenn beide Leitungen frei sind, sucht fehlende Einheiten und veröffentlicht nach jeder Änderung die ganze Adressliste. */
    void search();
    /** @brief Nimmt den 8Encoder in Betrieb: Zählerstände und Taster als Ausgangswert, ohne Ereignis. @return false, wenn er nicht antwortet. */
    bool attachEncoder();
    /** @brief Nimmt den ByteButton in Betrieb: LEDs in den Benutzermodus, Buttons als Ausgangswert. @return false, wenn er nicht antwortet. */
    bool attachKeys();
    /** @brief Fragt beide Drehgeber und ihre Taster ab. @param now millis() für die Ereignisse. */
    void pollEncoder(uint32_t now);
    /** @brief Fragt die Buttons ab. @param now millis() für das Ereignis. */
    void pollKeys(uint32_t now);
    /** @brief Überträgt geänderte LEDs, je Runde nur wenige, damit die Abfrage ihren Takt hält. */
    void writeLeds();
    /** @brief Zählt Fehler in Folge und nimmt die Einheit nach zu vielen außer Betrieb. @param errors Zähler der Einheit. @param ok Ergebnis der Runde. @param present Betriebsmerker der Einheit. @param name Name für das Log. */
    void judge(uint8_t &errors, bool ok, bool &present, const char *name);
    /** @brief Veröffentlicht ein Suchergebnis für takeScan(). */
    void publish(const Scan &scan);
    /** @brief Legt ein Ereignis in die Queue. @return false bei voller Queue, der Aufrufer meldet den Stand dann in der nächsten Runde. */
    bool send(UnitControls::Event::Type type, uint8_t index, int32_t value, uint32_t now);
    /** @brief Liest ein Register mit getrennter Schreib- und Lesetransaktion und kurzer Pause dazwischen, wie beide Einheiten es brauchen. @return false bei einem Busfehler. */
    bool read(uint8_t address, uint8_t reg, uint8_t *data, size_t length);

    TaskHandle_t m_task = nullptr;                             ///< Task, nullptr ohne begin()
    QueueHandle_t m_events = nullptr;                          ///< Ereignisse vom Task an den UI-Task
    mutable portMUX_TYPE m_lock = portMUX_INITIALIZER_UNLOCKED; ///< Schützt m_wanted und m_scan zwischen Task und UI-Task
    UnitControls::Leds m_wanted;                               ///< Wunschbild der LEDs vom UI-Task
    Scan m_scan;                                               ///< Letztes Suchergebnis
    std::atomic<uint32_t> m_scanRevision{0};                   ///< Zählt veröffentlichte Suchergebnisse
    uint32_t m_scanTaken = 0;                                  ///< Zuletzt abgeholtes Suchergebnis, nur im UI-Task
    std::atomic<uint32_t> m_cycles{0}, m_errors{0}, m_dropped{0}, m_lastUs{0}, m_maxUs{0}; ///< Zähler für stats()
    std::atomic<bool> m_encoderShown{false}, m_keysShown{false}; ///< Betriebsmerker für stats()

    // Ab hier nur im Task.
    bool m_open = false, m_scanned = false, m_blocked = false; ///< Port A geöffnet, Adressliste aktuell, zuletzt blockiert gemeldet
    bool m_encoder = false, m_keys = false, m_pair = false;    ///< 8Encoder, ByteButton und die einzelnen Drehgeber gefunden
    uint8_t m_encoderErrors = 0, m_keysErrors = 0;             ///< Fehler in Folge je Einheit
    int32_t m_counter[UnitControls::Knobs]{};                  ///< Zuletzt gemeldete Zählerstände
    bool m_knobDown[UnitControls::Knobs]{};                    ///< Zuletzt gemeldete Taster
    uint8_t m_mask = 0;                                        ///< Zuletzt gemeldete Maske der Buttons
    uint32_t m_knobLed[UnitControls::Knobs]{}, m_keyLed[UnitControls::KeyLeds]{}; ///< Zuletzt übertragene Farben
    uint8_t m_keyLevel[UnitControls::KeyLeds]{};               ///< Zuletzt übertragene Helligkeiten
    bool m_knobLedValid[UnitControls::Knobs]{}, m_keyLedValid[UnitControls::KeyLeds]{}; ///< Die Einheit hat den gemerkten Wert wirklich
};

#endif
