#ifndef TAB5_BOARD_H
#define TAB5_BOARD_H

#include <cstddef>
#include <cstdint>

namespace Tab5Board
{
    constexpr uint8_t I2cSda = 31;                 ///< SDA des internen I2C-Busses (GPIO)
    constexpr uint8_t I2cScl = 32;                 ///< SCL des internen I2C-Busses (GPIO)
    constexpr uint8_t CodecAddress = 0x10;         ///< 7-Bit-I2C-Adresse des ES8388
    constexpr uint8_t ExpanderAddress = 0x43;      ///< PI4IOE5V6408 E1 mit dem Lautsprecherverstärker
    constexpr uint8_t Expander2Address = 0x44;     ///< PI4IOE5V6408 E2 mit WLAN-Versorgung, USB-A und Abschaltimpuls. Die Firmware liest ihn zur Diagnose und schreibt dort nur den Abschaltimpuls
    constexpr uint8_t SpeakerMask = 1U << 1;       ///< E1.P1: Lautsprecherverstärker, High = freigegeben
    constexpr uint8_t BusPowerMask = 1U << 2;      ///< E1.P2: EXT5V_EN, Lastschalter der 5 V an M5-Bus 28, Port A und der 2x5-Leiste. Eingang, Pull-up = an, Pull-down = aus
    constexpr uint8_t PowerOffMask = 1U << 4;      ///< E2.P4: PWROFF_PLUSE, Ausgang mit Ruhepegel Low. Eine Folge von Pegelwechseln schaltet die Versorgung des Tab5 ab
    constexpr int PowerOffEdges = 10;              ///< Pegelwechsel der Abschaltfolge, beginnend mit Low, wie M5Unified Power.powerOff
    constexpr uint32_t PowerOffEdgeMs = 50;        ///< Abstand der Pegelwechsel in Millisekunden, wie M5Unified Power.powerOff
    constexpr uint32_t PowerOffSettleMs = 500;     ///< Wartezeit nach der Folge in Millisekunden, danach gilt das Tab5 als weiterlaufend
    constexpr uint8_t HeadphoneMask = 1U << 7;     ///< E1.P7: Kopfhörer-Erkennung der 3,5-mm-Buchse, Eingang ohne internen Pull, High = Stecker steckt
    constexpr uint8_t ExpanderDirectionRegister = 0x03;     ///< PI4IOE5V6408-Richtung, 1 = Ausgang
    constexpr uint8_t ExpanderOutputRegister = 0x05;        ///< PI4IOE5V6408-Ausgangslatch
    constexpr uint8_t ExpanderHighImpedanceRegister = 0x07; ///< PI4IOE5V6408-Ausgang hochohmig, 1 = hochohmig
    constexpr uint8_t ExpanderPullEnableRegister = 0x0b;    ///< PI4IOE5V6408-Pull-Freigabe, 1 = Pull aktiv
    constexpr uint8_t ExpanderPullSelectRegister = 0x0d;    ///< PI4IOE5V6408-Pull-Auswahl, 1 = Pull-up, 0 = Pull-down
    constexpr uint8_t ExpanderInputRegister = 0x0f;         ///< PI4IOE5V6408-Eingangszustand, nur lesen. Zeigt auch bei Eingängen mit Pull den Pegel am Pin
    constexpr uint32_t HeadphonePollMs = 50;       ///< Abstand der Abfragen von E1.P7 im UI-Task
    constexpr uint8_t HeadphoneStableReads = 3;    ///< So viele gleiche Abfragen in Folge übernehmen einen neuen Steckerzustand
    constexpr uint8_t CodecMuteRegister = 0x19;    ///< ES8388-Register mit dem DAC-Mute-Bit
    constexpr uint8_t DacFormat = 0xa0;        ///< ES8388 DACCONTROL1 (0x17): Philips-I2S, 32-Bit-Wort in den 32-Bit-Slots von audio-lite, dazu Kanaltausch (Bit 7). Ohne den Kanaltausch gibt die Kopfhörerbuchse links und rechts vertauscht aus. Der Tonstrom zum Pico bleibt davon unberührt, der Lautsprecher bekommt die Monomischung. Gegen einen stummen Start hilft nicht die Wortbreite, sondern der Reset der DAC-Zustandsmaschine (0x02 Bit 4) am Ende der Startfolge
    constexpr uint8_t CodecMuteMask = 1U << 2;     ///< DAC-Mute im Register 0x19
    constexpr uint8_t CodecVolumeLeftRegister = 0x1a;  ///< ES8388 LDACVOL: Dämpfung des linken DAC-Kanals in Schritten von 0,5 dB, 0 = 0 dB
    constexpr uint8_t CodecVolumeRightRegister = 0x1b; ///< ES8388 RDACVOL: Dämpfung des rechten DAC-Kanals, Schritte wie links
    constexpr uint8_t CodecSilent = 0xc0;          ///< Größte Dämpfung des DAC: 192 Schritte, -96 dB. Zugleich die Vorgabe des ES8388 nach seinem Reset
    constexpr uint8_t CodecMonoRegister = 0x1d;    ///< ES8388 DACCONTROL7 mit dem Mono-Bit, die übrigen Bits bleiben 0
    constexpr uint8_t CodecMonoMask = 1U << 5;     ///< Mono im Register 0x1d: Beide DAC-Kanäle bekommen (L+R)/2
    constexpr uint32_t I2cFrequency = 400000;      ///< Bustakt für Codec und Expander in Hz
    constexpr uint8_t I2sMclk = 30;                ///< I2S-Mastertakt (GPIO)
    constexpr uint8_t I2sBclk = 27;                ///< I2S-Bittakt (GPIO)
    constexpr uint8_t I2sLrck = 29;                ///< I2S-Wortauswahl (GPIO)
    constexpr uint8_t I2sData = 26;                ///< I2S-Daten zum Codec (GPIO)
    constexpr uint8_t BtUartTx = 6;                ///< UART zum Bluetooth-Sender, M5-Bus 16 -> Pico G25
    constexpr uint8_t BtUartRx = 7;                ///< UART vom Bluetooth-Sender, M5-Bus 15 <- Pico G22
    constexpr uint8_t BtBclk = 16;                 ///< I2S-Bittakt zum Bluetooth-Sender, M5-Bus 2 -> Pico G18
    constexpr uint8_t BtWs = 17;                   ///< I2S-Wortauswahl zum Bluetooth-Sender, M5-Bus 4 -> Pico G19
    constexpr uint8_t BtData = 18;                 ///< I2S-Daten zum Bluetooth-Sender, M5-Bus 7 -> Pico G21
    constexpr uint8_t BtMclk = 19;                 ///< I2S-Mastertakt mit 256 fs für einen DAC auf einer Adapterplatine, M5-Bus 9. Führt zu keinem Pico-Eingang
    constexpr uint8_t AmFsync = 45;                ///< FSYNC zum DDS-Baustein des AM-Senders auf einer Adapterplatine, M5-Bus 8
    constexpr uint8_t AmSclk = 52;                 ///< SCLK zum DDS-Baustein des AM-Senders, M5-Bus 10
    constexpr uint8_t AmSdata = 48;                ///< SDATA zum DDS-Baustein des AM-Senders, M5-Bus 22

    /** @brief Schaltet vor der Displayinitialisierung den Verstärker aus und den ES8388 stumm. @return true bei bestätigten I2C-Zugriffen. */
    bool silenceBeforeDisplay();

    /** @brief Prüft einen eigenen PSRAM-Puffer mit zwei Mustern und gibt ihn wieder frei. @param bytes Größe des Prüfpuffers in Bytes, durch vier teilbar. @return true bei vollständig erfolgreicher Prüfung. */
    bool testPsram(size_t bytes);

    /**
     * @brief Rechnet eine Knopfstellung in die Dämpfung des DAC um.
     *
     * Maß ist die Kennlinie von audio-lite für 100 Stufen (-112 t³ + 172 t² - 60 dB mit t = Stellung / 100). Der Tonstrom hat immer vollen Pegel, laut und leise macht für Lautsprecher und Buchse der DAC. Die Klangregelung senkt den Tonstrom um ihre größte Anhebung, damit er nicht übersteuert. boost gleicht das aus, höchstens bis 0 dB.
     * @param volume Knopfstellung 0..100, 0 ergibt CodecSilent.
     * @param boost Größte Anhebung der Klangregelung in halben dB.
     * @return Wert für LDACVOL und RDACVOL in halben dB, 0 (0 dB) bis CodecSilent.
     */
    constexpr uint8_t codecAttenuation(uint8_t volume, uint8_t boost = 0)
    {
        if (volume == 0)
            return CodecSilent;
        const float t = volume >= 100 ? 1.0f : volume / 100.0f;
        const float halfDb = 2.0f * (60.0f - 172.0f * t * t + 112.0f * t * t * t);
        const int steps = halfDb <= 0.0f ? 0 : static_cast<int>(halfDb + 0.5f);
        return static_cast<uint8_t>(steps > boost ? steps - boost : 0);
    }

    /** @brief Fährt den ES8388 vollständig herunter und initialisiert ihn für audio-lite mit 32-Bit-I2S, ausgeschaltetem Verstärker und größter Dämpfung des DAC (CodecSilent). I2S-Takte müssen bereits laufen, M5.Speaker darf nicht laufen. Nur zur Audioinitialisierung aus dem UI-Task aufrufen. @return true bei bestätigter Konfiguration. */
    bool prepareRadioCodec();

    /** @brief Fährt den ES8388 bei noch laufenden I2S-Takten vollständig herunter, bevor die Quelle ihre Takte ändert oder stoppt. Verstärker bleibt aus. M5.Speaker darf nicht laufen. Bis zu drei Versuche, zusammen schlimmstenfalls einige Millisekunden. @return true bei bestätigtem Power-down. */
    bool powerDownRadioCodec();

    /** @brief Schaltet ausschließlich Codec und Verstärker stumm, ohne I2S zu beenden. Nur aus dem UI-Task aufrufen. @return true bei bestätigten I2C-Zugriffen. */
    bool muteRadio();

    /** @brief Gibt den vorbereiteten Codec frei und den Verstärker nur für den Lautsprecher. Vorher stellt sie Mono oder Stereo und die Dämpfung des DAC ein und liest beides zurück, weil der Tonstrom mit vollem Pegel ankommt. Der Aufrufer muss frisches PCM sicherstellen. @param speaker true gibt den Lautsprecherverstärker frei und mischt im DAC zu Mono. false lässt ihn aus und gibt Stereo, etwa bei gestecktem Kopfhörer. @param attenuation Dämpfung des DAC aus codecAttenuation(). @return true bei bestätigter Freigabe, sonst bleiben Codec und Verstärker stumm. */
    bool unmuteRadio(bool speaker, uint8_t attenuation);

    /** @brief Stellt die Dämpfung beider DAC-Kanäle im laufenden Betrieb und liest sie zurück. Der ES8388 blendet mit seiner Soft-Ramp über (Register 0x19 Bit 5). Nur aus dem UI-Task aufrufen. @param attenuation Dämpfung aus codecAttenuation(), Werte über CodecSilent gelten als CodecSilent. @return true, wenn beide Register den Wert bestätigen. */
    bool setRadioVolume(uint8_t attenuation);

    /** @brief Schaltet den Lautsprecherverstärker E1.P1 per Lesen, Ändern, Schreiben und dazu die Kanalwahl im DAC: Monomischung, bevor der Lautsprecher spielt, Stereo für die Buchse, nachdem er schweigt. Übrige Codecregister und Expanderbits bleiben unverändert. Nur aus dem UI-Task aufrufen. @param on true schaltet ihn ein. @return true bei bestätigten I2C-Zugriffen. */
    bool setSpeaker(bool on);

    /** @brief Liest den Lautsprecherverstärker E1.P1 aus dem Ausgangslatch. @param on Erhält den Zustand, nur bei Erfolg gültig. @return true bei bestätigtem I2C-Zugriff. */
    bool readSpeaker(bool &on);

    /** @brief Liest die Kopfhörer-Erkennung E1.P7 einmal, ohne Expanderregister zu schreiben. @param inserted Erhält true bei gestecktem Stecker, nur bei Erfolg gültig. @return true bei bestätigtem I2C-Zugriff. */
    bool readHeadphone(bool &inserted);

    /** @brief Register eines PI4IOE5V6408 zur Diagnose. */
    struct ExpanderRegisters
    {
        uint8_t direction = 0;     ///< Register 0x03
        uint8_t output = 0;        ///< Register 0x05
        uint8_t highImpedance = 0; ///< Register 0x07
        uint8_t pullEnable = 0;    ///< Register 0x0b
        uint8_t pullSelect = 0;    ///< Register 0x0d
        uint8_t input = 0;         ///< Register 0x0f, Pegel an den Pins
    };

    /** @brief Liest die sechs Register eines Expanders, ohne zu schreiben. @param address ExpanderAddress (E1) oder Expander2Address (E2). @param out Erhält die Werte, nur bei Erfolg vollständig. @return true bei bestätigten I2C-Zugriffen. */
    bool readExpander(uint8_t address, ExpanderRegisters &out);

    /** @brief Liest ein ES8388-Register zur Diagnose, ohne zu schreiben. @param value Erhält den Wert, nur bei Erfolg gültig. @return true bei bestätigtem I2C-Zugriff. */
    bool readCodecRegister(uint8_t address, uint8_t &value);

    /** @brief Schreibt zur Diagnose ein ES8388-Register und liest es zurück. Nur für USB-Versuche, ändert keinen gespeicherten Zustand. @return true, wenn der Rückleser den Wert bestätigt. */
    bool writeCodecRegister(uint8_t address, uint8_t value);

    /**
     * @brief Schaltet die 5 V an M5-Bus 28 über EXT5V_EN (E1.P2), wie M5Unified setExtOutput(on, ext_PA): an = Pull-up und Latch 1, aus = Pull-down und Latch 0.
     *
     * Ändert per Lesen, Ändern, Schreiben nur Bit 2 von Pull-Auswahl, Pull-Freigabe und Ausgangslatch. Die Richtung bleibt Eingang, wie M5Unified Power.begin sie setzt. Alle übrigen Bits von E1 und ganz E2 (USB-A an E2.P3) bleiben unverändert. Nur aus dem UI-Task aufrufen.
     * @param on true schaltet ein.
     * @return true bei bestätigten I2C-Zugriffen.
     */
    bool setBusPower(bool on);

    /**
     * @brief Schaltet das Tab5 über PWROFF_PLUSE (E2.P4) aus, mit der Folge von M5Unified Power.powerOff: PowerOffEdges Pegelwechsel im Abstand von PowerOffEdgeMs, beginnend mit Low.
     *
     * Ändert per Lesen, Ändern, Schreiben nur Bit 4 im Ausgangslatch von E2. Alle übrigen Bits von E2 und ganz E1 bleiben unverändert. Wirkt die Folge, endet die Versorgung und die Funktion kehrt nicht zurück. Sonst wartet sie PowerOffSettleMs, stellt den Ruhepegel Low wieder her und kehrt nach rund 1 s zurück. Der Aufrufer stoppt vorher den Ton und wartet auf gesicherte Daten. Nur aus dem UI-Task aufrufen.
     * @return true bei bestätigten I2C-Zugriffen, false bei einem I2C-Fehler. In beiden Fällen läuft das Tab5 weiter.
     */
    bool powerOff();

    /** @brief Ob EXT5V_EN laut gelesener E1-Register freigeben soll: als treibender Ausgang das Latch, sonst ein aktiver Pull-up. Den tatsächlichen Pegel zeigt ExpanderRegisters::input. */
    inline bool busPowerSelected(const ExpanderRegisters &e1)
    {
        if ((e1.direction & BusPowerMask) && !(e1.highImpedance & BusPowerMask))
            return e1.output & BusPowerMask;
        return (e1.pullEnable & BusPowerMask) && (e1.pullSelect & BusPowerMask);
    }

    /** @brief Entprellt die Kopfhörer-Erkennung aus zyklischen Abfragen im UI-Task, ohne zu warten. Bis zur ersten Bestätigung gilt die Buchse als frei, der Lautsprecher arbeitet dann wie ohne Erkennung. */
    class HeadphoneDebounce
    {
    public:
        /** @brief Prüft, ob die nächste Abfrage fällig ist. Überlaufsicher. @param now millis(). */
        bool due(uint32_t now) const
        {
            return static_cast<int32_t>(now - m_nextPoll) >= 0;
        }

        /** @brief Übernimmt eine Abfrage und plant die nächste. Ein abweichender Zustand gilt erst nach HeadphoneStableReads gleichen Abfragen in Folge. Ein Lesefehler ändert nichts und beginnt die Zählung neu. @param now millis(). @param read I2C-Lesen bestätigt. @param inserted Gelesener Steckerzustand. @return true, wenn sich der entprellte Zustand geändert hat. */
        bool update(uint32_t now, bool read, bool inserted)
        {
            m_nextPoll = now + HeadphonePollMs;
            if (!read || inserted == m_inserted)
            {
                m_count = 0;
                return false;
            }
            if (++m_count < HeadphoneStableReads)
                return false;
            m_count = 0;
            m_inserted = inserted;
            return true;
        }

        /** @brief Entprellter Steckerzustand. */
        bool inserted() const
        {
            return m_inserted;
        }

    private:
        uint32_t m_nextPoll = 0; ///< millis() der nächsten fälligen Abfrage
        uint8_t m_count = 0;     ///< Gleiche abweichende Abfragen in Folge
        bool m_inserted = false; ///< Entprellter Zustand, true bei gestecktem Stecker
    };
}

#endif
