#ifndef AM_DDS_H
#define AM_DDS_H

#include <cstddef>
#include <cstdint>

/**
 * @brief Datenworte für den DDS-Baustein AD9838, der auf einer Adapterplatine den Träger eines AM-Modulators für Mittelwelle erzeugt. Reine Rechnung ohne Hardware, für Tab5 und Hosttest.
 *
 * Der Baustein nimmt 16-Bit-Worte über FSYNC, SCLK und SDATA an und lässt sich nicht lesen. Die Register sind dieselben wie bei AD9833 und AD9834 (Datenblatt AD9838 Rev. A, Abschnitte „Control Register“ und „Frequency and Phase Registers“). Die Ausgangsfrequenz ist fMCLK / 2^28 x Frequenzwort.
 */
namespace AmDds
{
    constexpr uint32_t MclkHz = 16000000;                    ///< Nennfrequenz des Oszillators am Baustein in Hz. 16 MHz ist die Grenze der B-Ausführung des AD9838 und deckt die ganze Mittelwelle ab. Die A-Ausführung verträgt nur 5 MHz, mit ihr stimmt die Frequenz nicht
    constexpr uint32_t MinKhz = 531, MaxKhz = 1602;          ///< Mittelwellenband in kHz
    constexpr uint32_t StepKhz = 9, DefaultKhz = MinKhz;     ///< Kanalraster der Mittelwelle in Europa und Vorgabe der Frequenz
    constexpr uint8_t ModeUnused = 0;                        ///< AM-Sender nie eingeschaltet: das Tab5 fasst die drei Leitungen nicht an
    constexpr uint8_t ModeOff = 1;                           ///< AM-Sender aus: das Tab5 schaltet den Baustein bei jedem Start stumm
    constexpr uint8_t ModeOn = 2;                            ///< AM-Sender an: das Tab5 stellt den Träger ein
    constexpr uint16_t ControlB28 = 0x2000;                  ///< Steuerwort: ein Frequenzregister wird mit zwei Worten ganz geladen, erst die unteren 14 Bit
    constexpr uint16_t ControlFsel = 0x0800;                 ///< Steuerwort: FREQ1 statt FREQ0 bestimmt die Ausgangsfrequenz
    constexpr uint16_t ControlReset = 0x0100;                ///< Steuerwort: Phasenakkumulator steht, der Ausgang liegt auf Mittelwert
    constexpr uint16_t ControlSleep1 = 0x0080;               ///< Steuerwort: interner Takt aus
    constexpr uint16_t ControlSleep12 = 0x0040;              ///< Steuerwort: DAC aus
    constexpr uint16_t Freq0 = 0x4000, Freq1 = 0x8000;       ///< Adressen der Frequenzregister in den oberen zwei Bit, darunter 14 Bit Daten
    constexpr uint16_t Phase0 = 0xC000, Phase1 = 0xE000;     ///< Adressen der Phasenregister, darunter 12 Bit Daten
    constexpr size_t MaxWords = 8;                           ///< Längste Wortfolge, die carrier() schreibt

    /** @brief Prüft eine Trägerfrequenz. @param khz Frequenz in kHz. @return true im Mittelwellenband, auch neben dem Kanalraster. */
    constexpr bool validKhz(uint32_t khz)
    {
        return khz >= MinKhz && khz <= MaxKhz;
    }

    /** @brief Prüft den gespeicherten Zustand des AM-Senders. @return true für ModeUnused, ModeOff und ModeOn. */
    constexpr bool validMode(uint8_t mode)
    {
        return mode <= ModeOn;
    }

    /** @brief Rechnet das 28-Bit-Frequenzwort, auf das nächste Wort gerundet. @param hz Ausgangsfrequenz in Hz, höchstens die halbe Taktfrequenz. @param mclkHz Taktfrequenz des Bausteins in Hz. */
    constexpr uint32_t frequencyWord(uint32_t hz, uint32_t mclkHz = MclkHz)
    {
        return static_cast<uint32_t>(((static_cast<uint64_t>(hz) << 28) + mclkHz / 2) / mclkHz) & 0x0FFFFFFFu;
    }

    /** @brief Nächster Kanal im 9-kHz-Raster über khz, am Bandende MaxKhz. Eine Frequenz neben dem Raster rückt auf den nächsten Kanal. */
    constexpr uint32_t stepUp(uint32_t khz)
    {
        if (khz < MinKhz)
            return MinKhz;
        const uint32_t next = MinKhz + ((khz - MinKhz) / StepKhz + 1) * StepKhz;
        return next > MaxKhz ? MaxKhz : next;
    }

    /** @brief Nächster Kanal im 9-kHz-Raster unter khz, am Bandanfang MinKhz. Eine Frequenz neben dem Raster rückt auf den nächsten Kanal. */
    constexpr uint32_t stepDown(uint32_t khz)
    {
        if (khz <= MinKhz)
            return MinKhz;
        if (khz > MaxKhz)
            return MaxKhz;
        return MinKhz + (khz - MinKhz - 1) / StepKhz * StepKhz;
    }

    /**
     * @brief Schreibt die Wortfolge, die den Träger einstellt, Sinus am Ausgang, Steuerung über die Register statt über die Pins des Bausteins.
     *
     * Mit fresh hält die Folge den Baustein im Reset, lädt beide Frequenz- und Phasenregister und gibt ihn dann mit FREQ0 frei. So verlangt es das Datenblatt nach dem Einschalten, weil die Register dann beliebige Werte tragen. Ohne fresh lädt sie nur das gerade nicht gewählte Frequenzregister und schaltet danach darauf um: Der Träger läuft ohne Unterbrechung weiter, und der Baustein sieht nie ein halb geladenes Register. Diese Folge stellt auch einen Baustein richtig ein, der zwischendurch ohne Spannung war.
     * @param words Ziel für mindestens MaxWords Worte.
     * @param khz Trägerfrequenz in kHz.
     * @param fresh true für die erste Einstellung nach dem Start oder nach silence().
     * @param second Nur ohne fresh: true, wenn FREQ1 gerade gewählt ist. Die Folge wählt danach das andere Register.
     * @param mclkHz Taktfrequenz des Bausteins in Hz.
     * @return Anzahl der Worte.
     */
    constexpr size_t carrier(uint16_t *words, uint32_t khz, bool fresh, bool second, uint32_t mclkHz = MclkHz)
    {
        const uint32_t word = frequencyWord(khz * 1000u, mclkHz);
        const uint16_t low = static_cast<uint16_t>(word & 0x3FFFu), high = static_cast<uint16_t>(word >> 14 & 0x3FFFu);
        size_t n = 0;
        if (fresh)
        {
            words[n++] = ControlB28 | ControlReset;
            words[n++] = Freq0 | low;
            words[n++] = Freq0 | high;
            words[n++] = Freq1 | low;
            words[n++] = Freq1 | high;
            words[n++] = Phase0;
            words[n++] = Phase1;
            words[n++] = ControlB28;
            return n;
        }
        const uint16_t target = second ? Freq0 : Freq1;
        words[n++] = static_cast<uint16_t>(ControlB28 | (second ? ControlFsel : 0));
        words[n++] = target | low;
        words[n++] = target | high;
        words[n++] = Phase0;
        words[n++] = Phase1;
        words[n++] = static_cast<uint16_t>(ControlB28 | (second ? 0 : ControlFsel));
        return n;
    }

    /** @brief Schreibt das Wort, das den Träger abschaltet: Reset, interner Takt und DAC aus. @param words Ziel für mindestens ein Wort. @return Anzahl der Worte. */
    constexpr size_t silence(uint16_t *words)
    {
        words[0] = ControlB28 | ControlReset | ControlSleep1 | ControlSleep12;
        return 1;
    }

    /**
     * @brief Schiebt ein Wort mit dem höchsten Bit zuerst in den Baustein.
     *
     * SCLK und FSYNC ruhen auf High. FSYNC geht für das Wort auf Low, während SCLK High ist. Jedes Bit liegt an SDATA, bevor SCLK fällt, denn der Baustein übernimmt mit der fallenden Flanke. Nach sechzehn Flanken geht FSYNC wieder auf High.
     * @param lines Leitungen mit den Methoden fsync(bool), sclk(bool) und sdata(bool), true ist High. Sie sorgen selbst für den Abstand der Flanken.
     * @param word Datenwort.
     */
    template <typename Lines>
    void shift(Lines &lines, uint16_t word)
    {
        lines.sclk(true);
        lines.fsync(false);
        for (int bit = 15; bit >= 0; --bit)
        {
            lines.sdata(word >> bit & 1);
            lines.sclk(false);
            lines.sclk(true);
        }
        lines.fsync(true);
    }
}

#endif
