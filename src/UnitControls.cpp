#include "UnitControls.h"

namespace UnitControls
{
    namespace
    {
        constexpr uint8_t KeyPower = 1U << 0, KeyMode = 1U << 1; ///< T1 schaltet Schlaf und Sleep-Timer, T2 wechselt die Ansicht
        constexpr uint8_t FirstPreset = 2;                       ///< T3 ist der erste Favorit und die erste Zeit im Sleep-Timer
        constexpr uint8_t LastKey = Keys - 1;                    ///< T8
        static_assert(LastKey - FirstPreset == SleepOptions, "T3 bis T7 müssen genau die Zeiten des Sleep-Timers tragen");

        /** @brief Vergangene Zeit mit Vorzeichen: Ein Ereignis darf jünger sein als das now des laufenden Durchlaufs und gilt dann nicht als abgelaufen. */
        int32_t elapsed(uint32_t now, uint32_t since)
        {
            return static_cast<int32_t>(now - since);
        }

        /** @brief Begrenzt value auf low..high. */
        int32_t clamp(int32_t value, int32_t low, int32_t high)
        {
            return value < low ? low : value > high ? high
                                                    : value;
        }

        /** @brief Weicher Puls zwischen PulseMin und PulseMax, bei age 0 dunkel. @param age Zeit seit Beginn in ms. */
        uint8_t pulse(uint32_t age)
        {
            const uint32_t half = PulseMs / 2, phase = age % PulseMs;
            const uint32_t x = (phase <= half ? phase : PulseMs - phase) * 1000 / half; // 0..1000 und zurück
            const uint32_t smooth = x * x * (3000 - 2 * x) / 1000000;                   // Smoothstep, 0..1000
            return static_cast<uint8_t>(PulseMin + (PulseMax - PulseMin) * smooth / 1000);
        }

        /** @brief Radio oder SD-Player ist zu sehen. Nur dort wirken Lautstärke, Stumm und Auswahl. */
        bool playerView(const State &state)
        {
            return state.screen == Screen::Radio || state.screen == Screen::Sd;
        }
    }

    void Controller::reset()
    {
        m_counts[0] = m_counts[1] = 0;
        m_knobDown[0] = m_knobDown[1] = false;
        m_folderPress = false;
        m_keys = 0;
        m_powerHeld = m_modeHeld = false;
    }

    void Controller::handle(const Event &event, const State &state, Actions &app)
    {
        switch (event.type)
        {
        case Event::Type::Turn:
            if (event.index < Knobs)
                turn(event.index, event.value, state, app);
            break;
        case Event::Type::Knob:
            if (event.index < Knobs)
                knob(event.index, event.value != 0, event.at, state, app);
            break;
        case Event::Type::Keys:
            keys(static_cast<uint8_t>(event.value), event.at, state, app);
            break;
        case Event::Type::Reset:
            reset();
            break;
        }
    }

    void Controller::turn(uint8_t index, int32_t counts, const State &state, Actions &app)
    {
        if (state.sleeping || state.locked || !playerView(state))
        {
            m_counts[index] = 0;
            return;
        }
        // In 64 Bit, damit ein Sprung des Zählers nicht überläuft.
        const int64_t total = static_cast<int64_t>(m_counts[index]) + counts;
        m_counts[index] = static_cast<int32_t>(total % CountsPerStep);
        const int64_t steps = total / CountsPerStep;
        if (!steps)
            return;
        if (index == 0)
        {
            const int32_t limited = static_cast<int32_t>(steps < -state.maxVolume ? -state.maxVolume : steps > state.maxVolume ? state.maxVolume
                                                                                                                               : steps);
            const int32_t target = clamp(state.volume + limited * VolumeStep, 0, state.maxVolume);
            if (target != state.volume)
                app.changeVolume(static_cast<uint8_t>(target));
            return;
        }
        const int select = static_cast<int>(steps < -MaxSelectSteps ? -MaxSelectSteps : steps > MaxSelectSteps ? MaxSelectSteps
                                                                                                               : steps);
        if (state.screen == Screen::Radio)
        {
            if (state.presets)
                app.moveCursor(select);
            else if (!state.modal)
                app.stepStation(select);
        }
        else if (state.folder || !state.modal)
            app.moveCursor(select);
    }

    void Controller::knob(uint8_t index, bool down, uint32_t at, const State &state, Actions &app)
    {
        if (down == m_knobDown[index])
            return;
        m_knobDown[index] = down;
        if (state.sleeping || state.locked || !playerView(state))
        {
            m_folderPress = false;
            return;
        }
        if (index == 0)
        {
            if (down)
                app.toggleMute();
            return;
        }
        if (state.screen == Screen::Radio)
        {
            if (!down)
                return;
            if (state.presets)
                app.confirmCursor(false);
            else if (!state.modal)
                app.togglePresets();
            return;
        }
        if (!state.folder)
        {
            m_folderPress = false;
            if (down && !state.modal)
                app.confirmCursor(false);
        }
        else if (down)
        {
            // Im Ordnerdialog entscheidet erst die Dauer des Drucks zwischen Öffnen und Markieren.
            m_folderPress = true;
            m_folderAt = at;
        }
        else if (m_folderPress)
        {
            m_folderPress = false;
            app.confirmCursor(elapsed(at, m_folderAt) >= static_cast<int32_t>(HoldMs));
        }
    }

    void Controller::keys(uint8_t mask, uint32_t at, const State &state, Actions &app)
    {
        const uint8_t pressed = mask & ~m_keys, released = m_keys & ~mask;
        m_keys = mask;
        if (pressed & KeyPower)
        {
            m_modeHeld = false;
            if (state.sleeping)
            {
                // Das Loslassen nach dem Wecken darf nicht gleich wieder schlafen legen.
                m_powerHeld = false;
                app.wake();
                return;
            }
            m_powerHeld = true;
            m_powerLong = false;
            m_powerAt = at;
        }
        if ((released & KeyPower) && m_powerHeld)
        {
            m_powerHeld = false;
            if (!m_powerLong)
            {
                app.standby();
                return;
            }
        }
        // T1 hat Vorrang: Solange er gedrückt liegt, wirkt kein anderer Button.
        if (state.sleeping || state.locked || (mask & KeyPower))
        {
            m_modeHeld = false;
            return;
        }
        if (state.sleepDialog)
        {
            m_modeHeld = false;
            for (uint8_t key = 1; key < Keys; ++key)
            {
                if (!(pressed & (1U << key)))
                    continue;
                if (key == 1)
                    app.chooseSleep(0);
                else
                {
                    const bool cancel = key == LastKey;
                    m_choiceFlash = true;
                    m_choiceKey = key;
                    m_choiceColor = cancel && state.sleepRunning ? DeepOrange : White;
                    m_choiceAt = at;
                    app.chooseSleep(cancel ? -1 : key - FirstPreset + 1);
                }
                break;
            }
            return;
        }
        const bool modeAllowed = state.screen == Screen::Home || (playerView(state) && !state.modal);
        if (!modeAllowed)
            m_modeHeld = false;
        else if (pressed & KeyMode)
        {
            m_modeHeld = true;
            m_modeLong = false;
            m_modeAt = at;
            m_modeScreen = state.screen;
        }
        else if ((released & KeyMode) && m_modeHeld)
        {
            m_modeHeld = false;
            if (!m_modeLong && state.screen == m_modeScreen)
            {
                app.switchTo(state.screen == Screen::Radio ? Screen::Sd : Screen::Radio);
                return;
            }
        }
        if (state.screen == Screen::Sd)
        {
            if (!state.modal)
            {
                if (pressed & (1U << 2))
                {
                    m_transportFlash[0] = true;
                    m_transportAt[0] = at;
                    app.pressSdKey(SdKey::Previous);
                }
                else if (pressed & (1U << 3))
                    app.pressSdKey(SdKey::PlayPause);
                else if (pressed & (1U << 4))
                    app.pressSdKey(SdKey::Stop);
                else if (pressed & (1U << 5))
                {
                    m_transportFlash[1] = true;
                    m_transportAt[1] = at;
                    app.pressSdKey(SdKey::Next);
                }
            }
            if (pressed & (1U << 6))
            {
                if (state.folder || !state.modal)
                    app.pressSdKey(SdKey::Folder);
            }
            else if ((pressed & (1U << 7)) && state.folder)
                app.pressSdKey(SdKey::FolderCancel);
            return;
        }
        // Favoriten: im Radio auch aus dem offenen Favoritendialog, im Hauptmenü öffnen sie das Radio mit dem Sender.
        if (state.screen == Screen::Radio ? (!state.modal || state.presets) : state.screen == Screen::Home)
            for (uint8_t key = FirstPreset; key < Keys; ++key)
                if (pressed & (1U << key))
                {
                    app.selectPreset(key - FirstPreset + 1);
                    break;
                }
    }

    void Controller::update(uint32_t now, const State &state, Actions &app)
    {
        const bool idle = !state.sleeping && !state.locked;
        if (m_powerHeld && !m_powerLong && idle && playerView(state) && !state.modal && elapsed(now, m_powerAt) >= static_cast<int32_t>(HoldMs))
        {
            m_powerLong = true;
            app.openSleepTimer();
            return;
        }
        if (!m_modeHeld)
            return;
        if (!idle || state.screen != m_modeScreen || (playerView(state) && state.modal))
            m_modeHeld = false;
        else if (!m_modeLong && elapsed(now, m_modeAt) >= static_cast<int32_t>(HoldMs))
        {
            m_modeLong = true;
            if (playerView(state))
                app.switchTo(Screen::Home);
        }
    }

    Leds Controller::leds(uint32_t now, const State &state)
    {
        Leds out;
        const bool awake = !state.sleeping && !state.locked, player = playerView(state);
        const bool transport = awake && state.screen == Screen::Sd && !state.modal;
        const bool muted = awake && player && state.muted, paused = transport && state.playback == Playback::Paused;
        if (muted && !m_mutePulse)
            m_muteAt = now;
        if (paused && !m_pausePulse)
            m_pauseAt = now;
        m_mutePulse = muted;
        m_pausePulse = paused;
        for (uint8_t i = 0; i < 2; ++i)
            if (m_transportFlash[i] && (!transport || elapsed(now, m_transportAt[i]) >= static_cast<int32_t>(FlashMs)))
                m_transportFlash[i] = false;
        if (m_choiceFlash && (state.sleeping || elapsed(now, m_choiceAt) >= static_cast<int32_t>(FlashMs)))
            m_choiceFlash = false;

        const auto set = [&out](uint8_t key, uint32_t color, uint8_t level)
        {
            out.key[key] = color;
            out.level[key] = level;
        };
        if (state.sleeping)
        {
            set(0, Red, LevelStandby);
            return out;
        }
        set(0, Green, LevelOn);
        if (state.locked || state.screen == Screen::Settings)
            return out;
        if (muted)
            out.knob[0] = static_cast<uint32_t>(pulse(now - m_muteAt)) << 16;
        if (state.screen == Screen::Radio && state.presets)
            out.knob[1] = PresetsKnob;
        else if (state.screen == Screen::Sd && state.folder)
            out.knob[1] = FolderKnob;

        if (state.sleepDialog)
        {
            // T2 führt ins Hauptmenü und bleibt dunkel, T3 bis T7 sind die Zeiten, T8 bricht ab oder stoppt.
            for (uint8_t key = FirstPreset; key < LastKey; ++key)
                set(key, White, LevelDim);
            set(LastKey, state.sleepRunning ? DeepOrange : White, LevelOn);
        }
        else if (state.screen == Screen::Sd)
        {
            set(1, WarmYellow, LevelOn);
            if (state.folder)
            {
                set(6, WarmYellow, LevelOn);
                set(7, Red, LevelOn);
            }
            else if (!state.modal)
                set(6, White, LevelDim);
            if (!state.modal)
            {
                for (uint8_t key = 2; key <= 5; ++key)
                    set(key, White, LevelDim);
                switch (state.playback)
                {
                case Playback::Starting:
                    set(3, WarmYellow, LevelDim);
                    break;
                case Playback::Playing:
                    set(3, WarmYellow, LevelOn);
                    break;
                case Playback::Paused:
                    set(3, White, pulse(now - m_pauseAt));
                    break;
                default:
                    set(4, Red, LevelOn);
                    break;
                }
                if (m_transportFlash[0])
                    set(2, White, LevelFlash);
                if (m_transportFlash[1])
                    set(5, White, LevelFlash);
            }
        }
        else
        {
            const bool radio = state.screen == Screen::Radio;
            set(1, radio ? White : Red, LevelOn);
            if (!radio || !state.modal || state.presets)
            {
                for (uint8_t key = FirstPreset; key < Keys; ++key)
                    set(key, White, LevelDim);
                if (radio && state.preset >= 1 && state.preset <= Keys - FirstPreset)
                    out.level[state.preset + FirstPreset - 1] = LevelOn;
            }
        }
        if (m_choiceFlash)
            set(m_choiceKey, m_choiceColor, LevelFlash);
        return out;
    }
}
