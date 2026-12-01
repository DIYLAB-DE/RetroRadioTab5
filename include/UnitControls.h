#ifndef UNIT_CONTROLS_H
#define UNIT_CONTROLS_H

#include <stdint.h>

/** @brief Bedienlogik für Bedieneinheiten an Port A: macht aus Drehschritten und Buttons die Befehle an Radio und SD-Player und rechnet das Bild der LEDs aus. Frei von Hardware und von den Ansichten, damit Hosttests sie unverändert übersetzen. */
namespace UnitControls
{
    constexpr uint8_t Knobs = 2;         ///< Drehgeber: 0 Lautstärke, 1 Auswahl
    constexpr uint8_t Keys = 8;          ///< Buttons T1 bis T8, Bit 0 bis 7 der Maske
    constexpr uint8_t KeyLeds = 9;       ///< LEDs des ByteButton, die neunte gehört zu keinem Button und bleibt aus
    constexpr uint32_t HoldMs = 800;     ///< Ab dieser Dauer gilt ein Druck als gehalten, wie das Haus in Radio und SD-Player
    constexpr uint32_t FlashMs = 150;    ///< Dauer des hellen Blitzes nach einem Druck
    constexpr int32_t CountsPerStep = 2; ///< Zählschritte des 8Encoder je Rastung
    constexpr int32_t VolumeStep = 2;    ///< Lautstärkestufen je Rastung
    constexpr int32_t MaxSelectSteps = 10; ///< Obergrenze der Auswahlschritte aus einem Ereignis, damit schnelles Drehen nicht durch die ganze Liste springt
    constexpr uint8_t SleepOptions = 5;  ///< Zeiten im Sleep-Timer-Dialog, T3 bis T7

    constexpr uint32_t Red = 0xFF0000, Green = 0x00FF00, White = 0xFFFFFF, WarmYellow = 0xFFB000, DeepOrange = 0xFF4000; ///< LED-Farben der Buttons als 0xRRGGBB
    constexpr uint32_t PresetsKnob = 0x201000, FolderKnob = 0x201600;                                                    ///< LED des Auswahlknopfs bei offenem Favoriten- und offenem Ordnerdialog
    constexpr uint8_t LevelDim = 8, LevelStandby = 16, LevelOn = 32, LevelFlash = 255;                                   ///< Helligkeiten der Button-LEDs: Funktion vorhanden, Ruhezustand, aktiv, Blitz
    constexpr uint8_t PulseMin = 4, PulseMax = 48;                                                                       ///< Grenzen des weichen Pulses für Stumm und Pause
    constexpr uint32_t PulseMs = 2000;                                                                                   ///< Periode des Pulses

    /** @brief Bediensatz an Port A. Die Erkennung wählt genau einen. */
    enum class Set : uint8_t
    {
        None,       ///< Nichts angeschlossen, das Tab5 verhält sich wie ohne Port A
        Units,      ///< 8Encoder und ByteButton, auch einzeln: Drehgeber, Buttons und LEDs
        EncoderPair ///< Zwei einzelne Drehgeber für Lautstärke und Sender, 8Encoder und ByteButton ruhen dann
    };

    /** @brief Wählt den Bediensatz aus dem, was an Port A antwortet. @param pair Beide einzelnen Drehgeber gefunden. @param encoder 8Encoder gefunden. @param keys ByteButton gefunden. @return EncoderPair hat Vorrang vor Units. */
    constexpr Set chooseSet(bool pair, bool encoder, bool keys)
    {
        return pair ? Set::EncoderPair : (encoder || keys) ? Set::Units
                                                           : Set::None;
    }

    /** @brief Ansicht, auf die sich die Bedienung bezieht. */
    enum class Screen : uint8_t
    {
        Home,
        Radio,
        Settings,
        Sd
    };

    /** @brief Wiedergabezustand des SD-Players für die LEDs. */
    enum class Playback : uint8_t
    {
        Idle,
        Starting,
        Playing,
        Paused,
        Stopped,
        Ended,
        Error
    };

    /** @brief Button des SD-Players, den ein Button der Einheit auslöst. */
    enum class SdKey : uint8_t
    {
        Previous,
        PlayPause,
        Stop,
        Next,
        Folder,      ///< Ordnerdialog öffnen, im offenen Dialog die Auswahl übernehmen
        FolderCancel ///< Ordnerdialog ohne Übernahme schließen
    };

    /** @brief Ein Ereignis aus dem Treiber, in der Reihenfolge des Auftretens. */
    struct Event
    {
        enum class Type : uint8_t
        {
            Turn, ///< Drehgeber index hat sich um value Zählschritte bewegt
            Knob, ///< Taster des Drehgebers index, value 1 gedrückt, 0 losgelassen
            Keys, ///< Neue Maske der Buttons in value, Bit gesetzt heißt gedrückt
            Reset ///< Eine Einheit ist neu da oder antwortet nicht mehr, gehaltene Drücke verfallen ohne Wirkung
        };
        Type type = Type::Reset;
        uint8_t index = 0;
        int32_t value = 0;
        uint32_t at = 0; ///< millis() der Abfrage
    };

    /** @brief Abbild der Zentrale im Augenblick eines Ereignisses. */
    struct State
    {
        Screen screen = Screen::Home;
        bool sleeping = false, locked = false;           ///< Schlafzustand des Zeitfensters, PIN-Sperre sichtbar
        bool muted = false;                              ///< Vom Benutzer stumm
        uint8_t volume = 0, maxVolume = 100;             ///< Stellung und Anschlag des Lautstärkeknopfs
        bool modal = false;                              ///< In Radio oder SD-Player ist irgendein Dialog offen
        bool presets = false, folder = false;            ///< Favoritendialog des Radios offen, Ordnerdialog des SD-Players offen
        bool sleepDialog = false, sleepRunning = false;  ///< Sleep-Timer-Dialog offen, Countdown läuft
        uint8_t preset = 0;                              ///< Nummer des gewählten Senders unter den Favoriten, 0 ohne
        Playback playback = Playback::Idle;              ///< Zustand des SD-Players
    };

    /** @brief Wunschbild aller LEDs. Der Treiber überträgt nur, was sich geändert hat. */
    struct Leds
    {
        uint32_t knob[Knobs]{};  ///< LED je Drehgeber als 0xRRGGBB, die Helligkeit steckt in den Farbwerten
        uint32_t key[KeyLeds]{}; ///< Farbe je Button-LED als 0xRRGGBB
        uint8_t level[KeyLeds]{}; ///< Helligkeit je Button-LED, 0 aus
    };

    /** @brief Befehle an die Zentrale. Sie führt sie über dieselben Wege aus wie Touch, nur im UI-Task. */
    class Actions
    {
    public:
        /** @brief Stellt die Lautstärke. @param volume Neue Stellung 0..maxVolume. */
        virtual void changeVolume(uint8_t volume) = 0;
        /** @brief Schaltet die Stummschaltung um. */
        virtual void toggleMute() = 0;
        /** @brief Wechselt den Sender im Radio. @param steps Zahl der Sender vor (positiv) oder zurück. */
        virtual void stepStation(int steps) = 0;
        /** @brief Öffnet oder schließt den Favoritendialog des Radios. */
        virtual void togglePresets() = 0;
        /** @brief Wählt einen Favoriten und öffnet dafür nötigenfalls das Radio. @param number Nummer des Favoriten ab 1, wie auf seinem Button im Dialog. */
        virtual void selectPreset(uint8_t number) = 0;
        /** @brief Bewegt die Markierung in der sichtbaren Liste: Favoritendialog, Playlist oder Ordnerdialog. @param steps Zeilen vor (positiv) oder zurück. */
        virtual void moveCursor(int steps) = 0;
        /** @brief Löst die markierte Zeile aus. @param held Im Ordnerdialog markiert ein gehaltener Druck den Eintrag, statt den Ordner zu öffnen. */
        virtual void confirmCursor(bool held) = 0;
        /** @brief Löst einen Button des SD-Players aus. */
        virtual void pressSdKey(SdKey key) = 0;
        /** @brief Öffnet den Sleep-Timer der sichtbaren Ansicht. */
        virtual void openSleepTimer() = 0;
        /** @brief Wählt im offenen Sleep-Timer. @param choice 1..SleepOptions wählt die Zeit in der Reihenfolge des Dialogs, 0 führt ins Hauptmenü, -1 bricht ab und stoppt dabei einen laufenden Countdown. */
        virtual void chooseSleep(int choice) = 0;
        /** @brief Wechselt die Ansicht. */
        virtual void switchTo(Screen screen) = 0;
        /** @brief Versetzt das Tab5 in den Schlafzustand des Zeitfensters. */
        virtual void standby() = 0;
        /** @brief Weckt das Tab5 aus diesem Schlafzustand wie eine Berührung. */
        virtual void wake() = 0;

    protected:
        ~Actions() = default;
    };

    /** @brief Zustandsmaschine der Bedienung. Ein Objekt, nur im UI-Task. */
    class Controller
    {
    public:
        /** @brief Verarbeitet ein Ereignis. @param event Aus dem Treiber. @param state Abbild unmittelbar vor diesem Ereignis, nach jedem Befehl neu zu holen. @param app Empfänger der Befehle. */
        void handle(const Event &event, const State &state, Actions &app);
        /** @brief Erkennt gehaltene Buttons, auch ohne neues Ereignis. In jedem Durchlauf des UI-Tasks aufrufen. @param now millis(). */
        void update(uint32_t now, const State &state, Actions &app);
        /** @brief Rechnet das Wunschbild der LEDs. @param now millis(), treibt Puls und Blitz. */
        Leds leds(uint32_t now, const State &state);
        /** @brief Vergisst gehaltene Drücke und angefangene Drehschritte, ohne einen Befehl auszulösen. */
        void reset();

    private:
        /** @brief Sammelt Zählschritte zu Rastungen: Knopf 0 stellt die Lautstärke, Knopf 1 wechselt den Sender oder bewegt die Markierung. */
        void turn(uint8_t index, int32_t counts, const State &state, Actions &app);
        /** @brief Taster der Drehgeber: Knopf 0 schaltet stumm, Knopf 1 öffnet die Favoriten oder löst die Markierung aus. */
        void knob(uint8_t index, bool down, uint32_t at, const State &state, Actions &app);
        /** @brief Buttons T1 bis T8 aus der neuen Maske. Favoriten, SD-Buttons und Zeiten wirken beim Drücken, T1 und T2 beim Loslassen oder nach HoldMs. */
        void keys(uint8_t mask, uint32_t at, const State &state, Actions &app);

        int32_t m_counts[Knobs]{};                          ///< Zählschritte, die noch keine ganze Rastung ergeben
        bool m_knobDown[Knobs]{};                           ///< Letzter Stand der Taster der Drehgeber
        bool m_folderPress = false;                         ///< Der Auswahlknopf wurde im Ordnerdialog gedrückt, die Wirkung folgt beim Loslassen
        uint32_t m_folderAt = 0;                            ///< Zeitpunkt dieses Drucks
        uint8_t m_keys = 0;                                 ///< Letzte Maske der Buttons
        bool m_powerHeld = false, m_powerLong = false;      ///< T1 liegt gedrückt, der Sleep-Timer ist dafür schon geöffnet
        bool m_modeHeld = false, m_modeLong = false;        ///< T2 liegt gedrückt, das Hauptmenü ist dafür schon geöffnet
        uint32_t m_powerAt = 0, m_modeAt = 0;               ///< Zeitpunkte der Drücke
        Screen m_modeScreen = Screen::Home;                 ///< Ansicht beim Druck auf T2, ein Wechsel entwertet ihn
        bool m_mutePulse = false, m_pausePulse = false;     ///< Puls läuft, damit er dunkel beginnt
        uint32_t m_muteAt = 0, m_pauseAt = 0;               ///< Beginn der Pulse
        bool m_transportFlash[2]{};                         ///< Blitz von T3 und T6 im SD-Player läuft
        uint32_t m_transportAt[2]{};                        ///< Beginn dieser Blitze
        bool m_choiceFlash = false;                         ///< Blitz nach einer Auswahl im Sleep-Timer läuft
        uint8_t m_choiceKey = 0;                            ///< Button dieses Blitzes
        uint32_t m_choiceColor = 0, m_choiceAt = 0;         ///< Farbe und Beginn dieses Blitzes
    };
}

#endif
