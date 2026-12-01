#ifndef AM_SENDER_H
#define AM_SENDER_H

#include <cstdint>

/**
 * @brief AM-Sender einer Adapterplatine am M5-Bus: stellt den DDS-Baustein AD9838 über drei von Hand getaktete Leitungen ein (FSYNC, SCLK und SDATA nach Tab5Board).
 *
 * Der Baustein antwortet nicht, das Tab5 erkennt ihn also nicht. Solange der AM-Sender nie eingeschaltet war (AmDds::ModeUnused), bleiben die drei Leitungen unberührt. Sonst treibt das Tab5 sie, sobald die Platine versorgt ist, und schreibt den Stand nach jeder Änderung und danach regelmäßig neu, weil der Baustein seine Einstellung ohne Spannung verliert. Alle Methoden außer releaseAfterReset() nur aus dem UI-Task.
 */
class AmSender
{
public:
    /** @brief Stand für Statuszeile und Log. */
    struct Status
    {
        uint8_t mode = 0;     ///< Gewünschter Zustand nach AmDds::ModeUnused, ModeOff, ModeOn
        uint32_t khz = 0;     ///< Gewünschte Trägerfrequenz in kHz
        bool powered = false; ///< Die Platine gilt als versorgt
        bool driven = false;  ///< Die drei Leitungen sind Ausgänge
        bool carrier = false; ///< Zuletzt wurde ein Träger eingestellt, sonst stumm oder nichts geschrieben
        uint32_t word = 0;    ///< Frequenzwort des zuletzt eingestellten Trägers
        uint32_t writes = 0;  ///< Geschriebene Wortfolgen seit dem Start
        uint32_t faults = 0;  ///< Pegel, die eine Leitung beim Schreiben nicht angenommen hat. Mehr als 0 heißt Kurzschluss oder fremder Treiber an einer Leitung
    };

    /**
     * @brief Stellt die drei Leitungen auf Eingang mit Pull-down, sofern sie treiben. Als Erstes im Setup: Ein Software-Neustart lässt die Ausgänge des P4 stehen, sie speisten sonst eine Platine, deren Versorgung beim Start kurz ausfällt.
     * @return Bitmaske der freigegebenen Leitungen: Bit 0 FSYNC, Bit 1 SCLK, Bit 2 SDATA. 0, wenn keine trieb.
     */
    static uint8_t releaseAfterReset();
    /** @brief Übernimmt den Wunsch aus Konfiguration oder Vorschau. Geschrieben wird beim nächsten service(). @param mode AmDds::ModeUnused, ModeOff oder ModeOn. @param khz Trägerfrequenz in kHz im Mittelwellenband. */
    void set(uint8_t mode, uint32_t khz);
    /**
     * @brief Schreibt einen geänderten Wunsch sofort und den Stand sonst alle zehn Sekunden neu. Ohne Versorgung gibt es die Leitungen frei. Ein Durchlauf mit Schreiben dauert rund eine Millisekunde.
     * @param now Zeit in ms.
     * @param powered true, wenn die Platine versorgt ist: Bus-5-V an oder ein laufender Pico.
     */
    void service(uint32_t now, bool powered);
    /** @brief Liefert den Stand. */
    Status status() const;

private:
    /** @brief Macht die drei Leitungen zu Ausgängen in Ruhelage: FSYNC und SCLK High, SDATA Low. @return false, wenn der Treiber eine Leitung nicht einstellt. */
    bool drive();
    /** @brief Stellt die drei Leitungen auf Eingang mit Pull-down. */
    void release();
    /** @brief Schreibt die Wortfolge für den Wunsch und meldet sie im Log, wenn changed gesetzt ist. */
    void write(uint32_t now, bool changed);

    uint8_t m_mode = 0;         ///< Gewünschter Zustand
    uint32_t m_khz = 0;         ///< Gewünschte Trägerfrequenz in kHz
    bool m_pending = false;     ///< Der Wunsch ist noch nicht geschrieben
    bool m_engaged = false;     ///< Die Leitungen wurden seit dem Start schon getrieben. Ab dann schaltet auch ModeUnused den Baustein stumm, etwa nach einer verworfenen Vorschau
    bool m_powered = false;     ///< Versorgung beim letzten service()
    bool m_driven = false;      ///< Die Leitungen sind Ausgänge
    bool m_fresh = true;        ///< Die nächste Trägereinstellung läuft mit Reset: nach dem Start, nach fehlender Versorgung und nach dem Abschalten
    bool m_second = false;      ///< FREQ1 des Bausteins ist gewählt
    bool m_carrier = false;     ///< Zuletzt wurde ein Träger eingestellt
    uint32_t m_poweredAt = 0;   ///< Zeit, seit der die Platine versorgt ist
    uint32_t m_writtenAt = 0;   ///< Zeit der letzten Wortfolge
    uint32_t m_word = 0;        ///< Frequenzwort des zuletzt eingestellten Trägers
    uint32_t m_writes = 0;      ///< Geschriebene Wortfolgen
    uint32_t m_faults = 0;      ///< Nicht angenommene Pegel
};

#endif
