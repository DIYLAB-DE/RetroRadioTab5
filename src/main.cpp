#include <Arduino.h>
#include <M5Unified.h>
#include <WiFi.h>
#include <algorithm>
#include <ctime>
#include <cmath>
#include <esp_random.h>
#include <esp_arduino_version.h>
#include <esp_system.h>
#include <esp_heap_caps.h>
#include <mbedtls/platform_util.h>
#include "Tab5Board.h"
#include "Tab5Render.h"
#include "AudioManager.h"
#include "StationManager.h"
#include "RetroRadio.h"
#include "MainScreen.h"
#include "Settings.h"
#include "Tab5Access.h"
#include "Tab5Battery.h"
#include "Tab5Orientation.h"
#include "SDPlayer.h"
#include "AppServices.h"
#include "Tab5Config.h"
#include "Thema.h"
#include "StringUtils.h"
#include "Logger.h"
#include "WebPortal.h"
#include "FtpService.h"
#include "AmSender.h"
#include "BtSender.h"
#include "Tab5Units.h"
#include "HostedMemory.h"
#include <esp_ota_ops.h>
#include <driver/temperature_sensor.h>
// Die Firmware-Kennung kommt wie in RetroRadio über das Build-Flag FW_VERSION (scripts/fw_version.py).
#ifndef FW_VERSION
#define FW_VERSION "1.0"
#endif
// Befehlseingang über die USB-Konsole für die Entwicklungsskripte unter scripts/: Ansichten, Kontakte, Diagnose, WLAN-Profil, Bluetooth und Screenshot. Der Standardbuild liest nichts von USB, Entwicklungsbuilds setzen ihn in der unversionierten platformio_lokal.ini mit build_src_flags = -DTAB5_USB_FERNSTEUERUNG=1.
#ifndef TAB5_USB_FERNSTEUERUNG
#define TAB5_USB_FERNSTEUERUNG 0
#endif
#if TAB5_USB_FERNSTEUERUNG
#include "ScreenshotUsb.h"
#endif

namespace
{
    constexpr uint8_t DisplayRotation = 3; ///< Querformat beim Start
    constexpr size_t PsramTestBytes = 1024 * 1024; ///< Größe des PSRAM-Prüfpuffers beim Start
    constexpr uint32_t AudioStartupTimeoutMs = 1000; ///< Wartezeit auf den Start des Audioworkers
    constexpr uint32_t AudioOutputSettlingMs = 100; ///< So lange muss frisches PCM anliegen, bevor der Ausgang freigegeben wird
    constexpr uint32_t UnitLedsMs = 40; ///< Abstand, in dem das Bild der LEDs der Bedieneinheiten neu gerechnet wird, fein genug für ihren weichen Puls
    constexpr uint32_t KnobGlideStepMs = 25; ///< Abstand der Anzeigestufen, wenn der Drehknopf einer Meldung des Kopfhörers oder dem Drehgeber einer Bedieneinheit folgt: ein Tastendruck am Kopfhörer (6 bis 7 Stufen) gleitet in rund 0,15 s
    constexpr size_t InternalMallocLimit = 1024; ///< malloc/new bis zu dieser Größe zuerst intern, darüber zuerst im PSRAM (Arduino-Vorgabe 4096). Die WLAN-Paketkopien von esp_hosted (rund 1,5 KB, von lwIP bis zum Lesen gehalten) zersplittern sonst den internen DMA-Speicher, den I2S, Kartentreiber und der Rückfallweg der esp_hosted-Transportpuffer (HostedMemory) am Stück brauchen
    uint32_t s_stationsRevision = 1; ///< Zähler der Senderliste für die Weboberfläche
    /** @brief Aktive Ansicht. */
    enum class Screen
    {
        Home,
        Radio,
        Settings,
        Sd
    };
    /** @brief Quelle der laufenden Wiedergabe. */
    enum class Source
    {
        None,
        Radio,
        Sd
    };
    StationManager s_stations;
    VisualizerView s_visualizer;
    RetroRadio s_radio;
    MainScreen s_home;
    Settings s_settings;
    Tab5Access s_access;
    Tab5Orientation s_orientation; ///< BMI270 für die automatische Drehung
    bool s_autoRotate = false;     ///< Gilt die Lage des Sensors (Einstellung ein und Sensor bereit)
    Tab5CornerGesture s_corner;
    Tab5TimeWindow s_timeWindow;
    Settings::Sound s_audioSettings;
    SdPlayer s_sd;
    AppServices s_services;
#if TAB5_USB_FERNSTEUERUNG
    ScreenshotUsb s_screenshot;
    bool s_captureRequested = false; ///< USB-Befehl c, die Aufnahme folgt nach dem nächsten Bild
#endif
    constexpr size_t ShotPixels = 1280 * 720; ///< Aufnahmeplatz des Web-Screenshots, mit USB-Fernsteuerung gemeinsam mit dem USB-Screenshot
    uint16_t *s_shotPixels = nullptr;
    WebPortal s_web;
    FtpService s_ftp;
    bool s_ftpReady = false; ///< FTP-Dienst angelegt, eingeschaltet wird er nur per Schalter
    BtSender s_btSender; ///< Steuerung und Leitungstest des Bluetooth-Senders, seine Leitungen sind ohne versorgten Pico Eingänge mit Pull-down
    AmSender s_amSender; ///< AM-Sender einer Adapterplatine, seine drei Leitungen bleiben unberührt, solange er nie eingeschaltet war
    bool s_busPower = false; ///< Bus-5-V nach dem letzten gelungenen Schalten an. Eine Adapterplatine gilt damit als versorgt
    Tab5Units s_units; ///< Bedieneinheiten an Port A, ein eigener Task sucht sie, fragt sie ab und stellt ihre LEDs
    UnitControls::Controller s_unitControls; ///< Bedienlogik der Einheiten, nur im UI-Task
    uint32_t s_unitLedsAt = 0; ///< millis() der letzten Übergabe des LED-Bilds an s_units
    constexpr const char *RdsDefaultName = "RetroRadio"; ///< RDS-Programmname ohne laufenden Sender und ohne festen Namen, der Pico kürzt ihn auf acht Zeichen
    uint32_t s_btVersion = 0; ///< Zuletzt an die Einstellungen gegebener Änderungszähler von s_btSender
    bool s_webReady = false, s_webRestart = false, s_webModernRestart = false;
    uint32_t s_webSettingsId = 0, s_webStationId = 0, s_webStationDeadline = 0, s_webModernId = 0; ///< s_webModernId: wartender Webauftrag für die Grundfarben von Modern, 0 ohne
    Settings::Request s_webTheme; ///< Speichern des Themas, das nach den Grundfarben desselben Webauftrags folgt. type None ohne
    int s_webStation = -1;
    uint32_t s_appAddress = 0, s_appCapacity = 0;
    Settings::Configuration s_config;
    char s_rdsName[Settings::RdsNameBytes] = {}; ///< Fester RDS-Name, den der Modulator sendet: gespeichert oder als Vorschau der UKW-Seite. Leer: der Name der Radiostation
    MainScreen::Status s_homeStatus;
    Settings::Status s_settingsStatus;
    Tab5Battery::Monitor s_battery;   ///< Auswertung der Akkumessung, einmal je Sekunde gefüttert
    BatteryIcon::State s_batteryState; ///< Anzeigezustand für alle Ansichten
    uint32_t s_batteryReadUs = 0;     ///< Dauer der letzten Akkumessung über I2C in Mikrosekunden
    uint32_t s_batteryReadAt = 0;     ///< millis() der letzten Akkumessung, der Monitor erwartet genau eine Messung je Sekunde
    Screen s_screen = Screen::Home;
    Source s_source = Source::None;
    bool s_ready = false, s_servicesReady = false, s_codecReady = false, s_listening = false, s_userMuted = false; ///< Start abgeschlossen, Dienste laufen, Codec vorbereitet, Ausgang freigegeben, vom Benutzer stumm
    bool s_audioAvailable = false; ///< Audioworker beim Start bereit, nur dann gibt ein bestätigter Power-down den Codec wieder frei
    Tab5Board::HeadphoneDebounce s_headphone; ///< Entprellte Kopfhörer-Erkennung E1.P7, nur im UI-Task
    bool s_btOutput = false; ///< Der Ton gehört dem Bluetooth-Kopfhörer (BtSender::headphone()): Lautsprecher und Buchse schweigen, der Codec bleibt heruntergefahren. Nur im UI-Task
    uint8_t s_codecLevel = Tab5Board::CodecSilent; ///< Dämpfung des DAC in halben dB, wie die Firmware sie zuletzt gestellt hat. Bei heruntergefahrenem Codec CodecSilent, weil sein nächster Start dort beginnt. Nur im UI-Task
    bool s_btVolumeKnown = false; ///< Der Kopfhörer hat seine Lautstärke gemeldet, erst dann regelt der Drehknopf ihn, nur im UI-Task
    uint8_t s_speakerVolume = AudioManager::DefaultVolume, s_speakerBeforeMute = 10; ///< Stellung und Rückkehrpegel des Drehknopfs für den Lautsprecher, gemerkt für die Dauer des Bluetooth-Tonwegs
    int16_t s_btLevel = -1; ///< Kopfhörerlautstärke 0..127 laut letztem Stand von s_btSender, -1 unbekannt
    uint32_t s_btReports = 0, s_btAppliedReports = 0; ///< Zähler der KOPFHOERER-Meldungen laut Stand und zuletzt vom Drehknopf übernommen
    uint8_t s_shownVolume = AudioManager::DefaultVolume; ///< Angezeigte Stellung des Drehknopfs in Radio und SD-Player. Gleich s_volume, außer sie gleitet nach einer Meldung des Kopfhörers oder einem Drehschritt einer Bedieneinheit stufenweise nach
    uint32_t s_shownAt = 0; ///< millis() der letzten Anzeigestufe
    bool s_radioFailed = false, s_sdFailed = false, s_restart = false;
    bool s_touchSuppressed = false; ///< Kontakt, der wegen eines Web-Screenshots bis zum Loslassen übergangen wird
    bool s_homeNavigationContact = false; ///< Nach Navigation auf Press den restlichen Kontakt verbrauchen.
    uint8_t s_volume = AudioManager::DefaultVolume;
    int8_t s_tone[3]{};
    int8_t s_balance = 0;
    uint8_t s_beforeMute = 10;
    int s_selectedStation = 0;
    uint32_t s_audioSequence = 0, s_audioToken = 0, s_radioAck = 0, s_radioStream = 0; ///< Zähler der Quellkennungen, Kennung der aktuellen Wiedergabe sowie die zuletzt vom Radio bestätigte Anforderung und der zugehörige Stream
    uint32_t s_audioReadyAt = 0;
    uint32_t s_sdPlayback = 0, s_sdTrack = 0, s_sdMedia = 0, s_sdAck = 0, s_sdControl = 0, s_sdStop = 0, s_sdRevision = 0;
    uint32_t s_lastStatus = 0;
    uint32_t s_firmwareBytes = 0, s_flashBytes = 0, s_psramBytes = 0; ///< Unveränderliche Geräteangaben, einmalig vor der UI-Schleife ermitteln.
    Settings::BusScan s_i2cInternal = Settings::BusScan::NotChecked, s_i2cPortA = Settings::BusScan::NotChecked; ///< Ergebnis der I2C-Suche (Adressen 0x08..0x77): intern einmal beim Start, Port A aus der letzten Suche von s_units
    char s_i2cInternalList[64] = {}, s_i2cPortAList[64] = {};
    temperature_sensor_handle_t s_chipTemp = nullptr; ///< Interner Temperatursensor des P4, ab dem Start dauerhaft aktiv
    uint32_t s_restartAt = 0, s_wifiWaitingAt = 0;
    bool s_powerOff = false;                   ///< Das Ausschalten ist angefordert und wartet auf Tonende und freie Karte
    bool s_powerOffEmpty = false;              ///< Grund der Anforderung ist der leere Akku statt des Sleep-Timers, dann hebt eine Berührung sie nicht auf
    bool s_emptyHandled = false;               ///< Der leere Akku hat das Ausschalten schon angefordert, erst Strom von außen gibt die nächste Anforderung frei
    uint32_t s_powerOffAt = 0;                 ///< millis() bei der Anforderung
    constexpr uint32_t PowerOffDelayMs = 1000; ///< Frist von der Anforderung bis zum Ausschalten. In ihr schreibt der Dienst-Task die zuletzt geänderten Radiowerte
    constexpr uint32_t ThemeRequestId = UINT32_MAX - 3; ///< Kennung des Speicherauftrags von \@thema, nach Erfolg folgt der Neustart
    constexpr uint32_t ModernRequestId = UINT32_MAX - 4; ///< Kennung des Auftrags von \@modernfarbe, nach Erfolg folgt der Neustart
    char s_sdPath[256]{};
    char s_title[256]{}, s_artist[128]{}, s_album[128]{};
    Settings::Request s_wifiWaiting;
    bool s_wifiPending = false;
    QueueHandle_t s_sdActions = nullptr;
    SdPlayerAction s_priorityAction;
    bool s_havePriority = false;

    /** @brief Liefert den Namen eines Resetgrunds für die Startzeile, nicht aufgeführte Werte heißen UNKNOWN. */
    const char *resetReasonName(esp_reset_reason_t reason)
    {
        switch (reason)
        {
        case ESP_RST_POWERON:
            return "POWERON";
        case ESP_RST_EXT:
            return "EXT";
        case ESP_RST_SW:
            return "SW";
        case ESP_RST_PANIC:
            return "PANIC";
        case ESP_RST_INT_WDT:
            return "INT_WDT";
        case ESP_RST_TASK_WDT:
            return "TASK_WDT";
        case ESP_RST_WDT:
            return "WDT";
        case ESP_RST_DEEPSLEEP:
            return "DEEPSLEEP";
        case ESP_RST_BROWNOUT:
            return "BROWNOUT";
        case ESP_RST_SDIO:
            return "SDIO";
        case ESP_RST_USB:
            return "USB";
        case ESP_RST_JTAG:
            return "JTAG";
        case ESP_RST_EFUSE:
            return "EFUSE";
        case ESP_RST_PWR_GLITCH:
            return "PWR_GLITCH";
        case ESP_RST_CPU_LOCKUP:
            return "CPU_LOCKUP";
        default:
            return "UNKNOWN";
        }
    }

    /** @brief Schaltet den Verstärker aus, fährt den Codec vor einem möglichen I2S-Taktwechsel herunter und macht Bluetooth-Kopfhörer, optischen Ausgang und UKW-Modulator des Pico stumm. @return Hardware bestätigt. */
    bool muteAudio()
    {
        s_listening = false;
        s_audioReadyAt = 0;
        g_audioManager.setMuted(true);
        // Die PCM läuft bei Hardware-Stumm weiter. An Kopfhörer, optischem Ausgang und UKW-Modulator blendet deshalb der Pico aus.
        s_btSender.setMuted(true);
        const bool muted = Tab5Board::powerDownRadioCodec();
        s_codecLevel = Tab5Board::CodecSilent;
        // Ein bestätigter Power-down hebt einen früheren Codecfehler auf, sonst bliebe Audio bis zum Neustart gesperrt.
        s_codecReady = s_audioAvailable && muted;
        if (!muted)
        {
            LOG_ERROR("ES8388 Power-down nicht bestätigt, Quelle gestoppt.");
            g_audioManager.requestStop();
        }
        return muted;
    }

    /** @brief Stummt den Ausgang, entwertet die Quellkennung vor dem asynchronen Stopp und löscht Titeltexte und Signalanzeige. */
    void stopAudio()
    {
        muteAudio();
        s_audioToken = 0;
        s_source = Source::None;
        s_radio.cancelPendingStart();
        g_audioManager.requestStop();
        s_title[0] = s_artist[0] = s_album[0] = 0;
        g_audioManager.consumeAudioData();
        s_visualizer.resetSignal();
    }

    /** @brief Erkennt das tatsächliche Ende eines angeforderten Audiostopps. */
    bool audioStopped()
    {
        const auto state = g_audioManager.getStatus().state;
        return state == AudioManager::State::Idle || state == AudioManager::State::Unavailable || state == AudioManager::State::Error || state == AudioManager::State::Ended;
    }

    /** @brief Vergibt quellenübergreifende Identitäten, damit verspätete Metadaten nicht zum nächsten Titel gehören. */
    uint32_t nextAudioToken()
    {
        if (++s_audioSequence == 0)
            ++s_audioSequence;
        return s_audioSequence;
    }

    /** @brief Entscheidet, ob der eingebaute Lautsprecher spielt: nur mit der Einstellung „Lautsprecher Ein“ und ohne Stecker in der Buchse. Buchse, Bluetooth-Kopfhörer, optischer Ausgang und UKW-Modulator bekommen den Ton unabhängig davon. @return true, wenn der Verstärker bei freigegebener Ausgabe an sein soll. */
    bool speakerWanted()
    {
        return s_audioSettings.speakers && !s_headphone.inserted();
    }

    /** @brief Entscheidet, ob am Tab5 selbst niemand zuhört: Mit „Lautsprecher Aus“, ohne Stecker in der Buchse und ohne Bluetooth-Kopfhörer spielen nur optischer Ausgang und UKW-Modulator des Pico. Die Knopfstellung ist dann nicht zu hören. @return true, wenn der Ton nur nach außen geht. */
    bool onlyOutside()
    {
        return !s_btOutput && !s_audioSettings.speakers && !s_headphone.inserted();
    }

    /** @brief Bezugspegel der Loudness: die Knopfstellung, solange Lautsprecher, Buchse oder Bluetooth-Kopfhörer sie hörbar machen. Geht der Ton nur nach außen, rechnet die Loudness wie bei vollem Pegel und färbt optischen Ausgang und UKW-Modulator nicht nach einem Knopf, den niemand hört. @return Pegel 0..MaxVolume für AudioManager::setLoudnessVolume. */
    uint8_t loudnessLevel()
    {
        return onlyOutside() ? AudioManager::MaxVolume : s_volume;
    }

    /** @brief Führt die Dämpfung des DAC der Knopfstellung und der Klangregelung nach, solange Lautsprecher oder Buchse freigegeben sind. Der Tonstrom hat immer vollen Pegel, laut und leise macht für Lautsprecher und Buchse allein der DAC. Scheitert der Zugriff, fährt der Codec wie bei jedem Ausgabefehler herunter und enableAudio startet ihn mit der passenden Dämpfung neu. Mit Bluetooth-Kopfhörer bleibt der Codec heruntergefahren. */
    void applyCodecLevel()
    {
        if (!s_listening || s_btOutput)
            return;
        const uint8_t level = Tab5Board::codecAttenuation(s_volume, g_audioManager.toneBoost());
        if (level == s_codecLevel)
            return;
        if (Tab5Board::setRadioVolume(level))
            s_codecLevel = level;
        else
            muteAudio();
    }

    /** @brief Übernimmt einen Pegel aus jedem Bedienweg, jeder Pegel über 0 wird zugleich Rückkehrpegel für das Entstummen aus 0. Der Softwarepegel bleibt voll: Lautsprecher und Buchse regelt der DAC (applyCodecLevel), mit Bluetooth-Kopfhörer geht der Pegel als Kopfhörerlautstärke an den Pico. Optischer Ausgang und UKW-Modulator bekommen den Ton unabhängig vom Pegel. @param volume Pegel 0..MaxVolume. */
    void setVolume(uint8_t volume)
    {
        s_volume = s_shownVolume = volume;
        s_beforeMute = RadioPreferences::returnVolume(volume, s_beforeMute);
        g_audioManager.setLoudnessVolume(loudnessLevel());
        if (s_btOutput && s_btVolumeKnown)
            s_btSender.setVolume(s_volume);
        applyCodecLevel();
    }

    /** @brief Führt Lautsprecherverstärker, Kanalwahl im DAC und Bezugspegel der Loudness nach, wenn sich der Stecker oder die Einstellung „Lautsprecher“ ändert. Der Lautsprecher bekommt die Monomischung, die Buchse Stereo, der Tonstrom zum Pico bleibt Stereo. Scheitert das Umschalten, fährt der Codec wie bei jedem Ausgabefehler herunter und enableAudio startet ihn passend neu. Stumm, Start und Ausgabe aus regelt weiter der Lautsprecherschutz. Gehört der Ton dem Bluetooth-Kopfhörer, bleibt der Codec heruntergefahren. */
    void applySpeaker()
    {
        g_audioManager.setLoudnessVolume(loudnessLevel());
        if (s_listening && !s_btOutput && !Tab5Board::setSpeaker(speakerWanted()))
            muteAudio();
    }

    /** @brief Initialisiert den Codec nach der I2S-Taktumstellung und öffnet den Ausgang für frisches PCM der aktuellen Quelle. Der DAC bekommt dabei die Dämpfung der Knopfstellung, bevor er hörbar wird. Mit Bluetooth-Kopfhörer bleibt der Codec heruntergefahren und nur der Pico blendet ein. Benutzer-Stumm bleibt erhalten. */
    void enableAudio()
    {
        if (s_listening)
            return;
        const auto status = g_audioManager.getStatus();
        if (!s_codecReady || s_userMuted || !AudioManager::canOutput(status, s_audioToken))
        {
            s_audioReadyAt = 0;
            return;
        }
        const uint32_t now = millis();
        if (!s_audioReadyAt)
        {
            s_audioReadyAt = now;
            return;
        }
        const uint32_t settledMs = now - s_audioReadyAt;
        if (settledMs < AudioOutputSettlingMs)
            return;
        // Der PCM-Abgriff liegt vor dem ersten I2S-Schreiben. Ohne Blockieren erst Daten und Takte anlaufen lassen, dann den DAC neu starten.
        if (s_btOutput)
            s_listening = true;
        else
        {
            const uint8_t level = Tab5Board::codecAttenuation(s_volume, g_audioManager.toneBoost());
            s_listening = Tab5Board::prepareRadioCodec() && Tab5Board::unmuteRadio(speakerWanted(), level);
            if (s_listening)
                s_codecLevel = level;
        }
        if (s_listening)
        {
            // Der BtSender-Task sendet die Rate vor STUMM AUS. Der Pico blendet Kopfhörer, optischen Ausgang und UKW-Modulator ein. Der Pico bekommt den Ton immer, wenn er versorgt ist.
            s_btSender.setRate(status.sampleRate);
            s_btSender.setMuted(false);
        }
        g_audioManager.setMuted(!s_listening);
        // Der Power-down in stopAudio entscheidet, ob der Codec für den nächsten Start bereit bleibt.
        if (!s_listening)
            stopAudio();
        LOG_INFO_F("AUDIO_AUSGANG Aktiv=%u Pegel=%u/100 PCM-Wartezeit=%lu ms Bluetooth=%u DAC=-%u.%u dB Mono=%u", s_listening, s_volume, static_cast<unsigned long>(settledMs), s_btOutput, s_codecLevel / 2, (s_codecLevel & 1) * 5, s_listening && !s_btOutput && speakerWanted());
    }

    /** @brief Fragt die Kopfhörer-Erkennung zyklisch ab. Bei gestecktem Stecker bleibt der Lautsprecherverstärker aus und die Buchse bekommt Stereo (applySpeaker). Gehört der Ton dem Bluetooth-Kopfhörer, bleibt der Codec unabhängig vom Stecker heruntergefahren. @param now millis(). */
    void updateHeadphone(uint32_t now)
    {
        if (!s_headphone.due(now))
            return;
        bool inserted = false;
        const bool read = Tab5Board::readHeadphone(inserted);
        if (!s_headphone.update(now, read, inserted))
            return;
        applySpeaker();
        LOG_INFO_F("KOPFHOERER Stecker=%u Ausgabe=%u", s_headphone.inserted(), s_listening);
    }

    /** @brief Übernimmt den Stummwunsch unabhängig von vorübergehenden Quellwechseln und Pausen. */
    bool setUserMuted(bool muted)
    {
        s_userMuted = muted;
        if (muted)
            return muteAudio();
        enableAudio();
        return s_codecReady;
    }

    /** @brief Führt die angezeigte Knopfstellung alle KnobGlideStepMs um eine Stufe an den Pegel heran. Sie weicht nur nach einer Meldung des Kopfhörers und nach einem Drehschritt einer Bedieneinheit ab. @param now millis(). */
    void glideKnob(uint32_t now)
    {
        if (s_shownVolume == s_volume || now - s_shownAt < KnobGlideStepMs)
            return;
        s_shownAt = now;
        s_shownVolume = s_shownVolume < s_volume ? s_shownVolume + 1 : s_shownVolume - 1;
    }

    /** @brief Übernimmt den Tonweg des Bluetooth-Senders: Ist der Kopfhörer verbunden (BtSender::headphone()), gehört ihm der Ton in Stereo mit vollem Softwarepegel, enableAudio gibt ihn dort frei, und der Drehknopf zeigt und regelt die Kopfhörerlautstärke, sobald der Kopfhörer sie gemeldet hat. Seine Tasten bewegen den Knopf mit. Endet die Verbindung, gewollt oder nicht, schaltet das Tab5 stumm wie mit dem Stumm-Button und stellt den Knopf auf den Lautsprecherpegel von vorher zurück. „Ton an“ spielt danach über Lautsprecher bzw. Buchse. Optischer Ausgang und UKW-Modulator des Pico bekommen den Ton unabhängig davon, solange der Pico versorgt ist. */
    void updateBluetoothOutput()
    {
        const bool headphone = s_btSender.headphone();
        if (headphone != s_btOutput)
        {
            if (headphone)
            {
                muteAudio();
                s_speakerVolume = s_volume;
                s_speakerBeforeMute = s_beforeMute;
                s_btOutput = true;
                s_btVolumeKnown = false;
                setVolume(s_volume);
            }
            else
            {
                s_btOutput = s_btVolumeKnown = false;
                setUserMuted(true);
                s_beforeMute = s_speakerBeforeMute;
                setVolume(s_speakerVolume);
                s_lastStatus = 0;
            }
            LOG_INFO_F("BT AUSGABE %s Stumm=%u Pegel=%u", headphone ? "Kopfhoerer" : "Tab5", s_userMuted, s_volume);
        }
        // Jede neue Meldung des Kopfhörers stellt den Drehknopf. setVolume schickt sie nicht zurück, weil BtSender sie als gesendet führt.
        if (s_btOutput && s_btLevel >= 0 && s_btReports != s_btAppliedReports)
        {
            s_btAppliedReports = s_btReports;
            s_btVolumeKnown = true;
            // Die Anzeige gleitet in glideKnob() nach, statt um die Stufe des Kopfhörers zu springen.
            const uint8_t shown = s_shownVolume;
            setVolume(BtProtocol::fromHeadphone(static_cast<uint8_t>(s_btLevel)));
            s_shownVolume = shown;
            s_lastStatus = 0;
            LOG_INFO_F("BT KOPFHOERER Lautstaerke=%d Knopf=%u", s_btLevel, s_volume);
        }
    }

    /** @brief Gibt die UKW-Einstellungen (Schalter, Frequenz, Leistung) an den Bluetooth-Sender, der sie an den Modulator des Pico weiterreicht, sobald einer da ist, und die AM-Einstellungen (Zustand, Frequenz) an den AM-Sender, der sie im nächsten Durchlauf der Hauptschleife schreibt. Für die gespeicherte Konfiguration und die Vorschau der UKW-Seite. */
    void applyTransmitters(const Settings::Configuration &config)
    {
        s_btSender.setUkw(config.ukwEnabled, config.ukwKhz, config.ukwPower);
        stringutils::safeCopy(s_rdsName, config.rdsName);
        s_amSender.set(config.amMode, config.amKhz);
    }

    /** @brief Liefert den ersten Favoriten mit Adresse, 0 ohne Favoriten. Senderwahl eines Geräts ohne gesicherten Sender. */
    int firstPresetStation()
    {
        for (int i = 0; i < s_stations.getStationCount(); ++i)
        {
            Station station;
            if (s_stations.getStation(i, station) && station.preset && station.url[0])
                return i;
        }
        return 0;
    }

    /** @brief Setzt den Radiozustand der Bedienung auf den Stand eines Geräts ohne gesicherte Radiowerte: Vorgaben für Balance, Klang, Modus und Stile, leiser Startpegel, nicht stumm, erster Favorit. rememberRadioState() gibt ihn im selben Schleifendurchlauf an den Dienst, der ihn vor dem Neustart ins RTC-RAM schreibt. Mit Bluetooth-Kopfhörer gilt der Pegel dem Lautsprecher, die Kopfhörerlautstärke bleibt. Nur nach dem Zurücksetzen aller Einstellungen, dem ein Neustart folgt. Die Stummschaltung wird deshalb nur im Zustand aufgehoben, der Ton bleibt bis zum Neustart, wie er ist. */
    void resetRadioState()
    {
        const RadioPreferences defaults;
        const uint8_t quiet = std::min(defaults.volume, AudioManager::DefaultVolume);
        if (s_btOutput)
            s_speakerVolume = s_speakerBeforeMute = quiet;
        else
            setVolume(quiet);
        s_userMuted = false;
        s_balance = defaults.balance;
        memcpy(s_tone, defaults.tone, sizeof(s_tone));
        s_visualizer.applyPreferences(defaults);
        g_audioManager.setBalance(s_balance);
        g_audioManager.setTone(s_tone[0], s_tone[1], s_tone[2]);
        s_selectedStation = firstPresetStation();
        s_lastStatus = 0;
    }

    /** @brief Merkt den zentralen Radiozustand aus allen Bedienwegen ohne I/O, der Dienst fasst tatsächliche Änderungen zusammen. */
    void rememberRadioState()
    {
        if (!s_servicesReady)
            return;
        RadioPreferences value;
        s_visualizer.preferences(value);
        value.station = s_selectedStation;
        // Gespeichert bleibt der Lautsprecherpegel, die Kopfhörerlautstärke merkt sich der Pico.
        value.volume = s_btOutput ? s_speakerVolume : s_volume;
        value.balance = s_balance;
        value.muted = s_userMuted;
        value.beforeMute = s_btOutput ? s_speakerBeforeMute : s_beforeMute;
        memcpy(value.tone, s_tone, 3);
        s_services.saveRadioPreferences(value);
    }

    /** @brief Übernimmt den Klangentwurf ohne NVS-Zugriff. „Lautsprecher Aus“ schaltet nur den eingebauten Lautsprecher ab, Buchse und Pico spielen weiter in Stereo (applySpeaker). Die zentrale Stummschaltung bleibt unberührt. */
    bool applySound(const Settings::Sound &sound)
    {
        if (!g_audioManager.setTuning({sound.eqLow, sound.eqPeak, sound.eqHigh, sound.width, sound.loudness}))
            return false;
        s_audioSettings = sound;
        applySpeaker();
        return true;
    }

    bool applyScreen(uint8_t brightness, uint8_t rotation, bool autoRotate);

    /** @brief Aktiviert genau einen Bildschirm, Quellen werden beim Verlassen gestoppt. */
    void showScreen(Screen screen)
    {
        stopAudio();
        // Eine ungespeicherte Vorschau der Bildschirmseite und eine nur getestete WLAN-Verbindung enden mit dem Verlassen der Einstellungen.
        if (s_screen == Screen::Settings && screen != Screen::Settings)
        {
            applyScreen(s_config.brightness, s_config.rotation, s_config.autoRotate);
            applyTransmitters(s_config);
            s_services.restoreWifi();
        }
        s_home.hide();
        s_settings.hide();
        s_sd.hide();
        s_radio.hide();
        s_corner.reset();
        s_screen = screen;
        if (screen == Screen::Home)
            s_home.show();
        else if (screen == Screen::Radio)
            s_radio.show();
        else if (screen == Screen::Settings)
            s_settings.show(s_config.language);
        else
            s_sd.show(s_config.language);
        LOG_INFO_F("ANSICHT=%u", static_cast<unsigned>(screen));
    }

    /** @brief Rechnet die Helligkeit der Bildschirmseite (Prozent) in den Wert von setBrightness (0..255) um. */
    uint8_t backlight(uint8_t percent)
    {
        return static_cast<uint8_t>((std::min<unsigned>(percent, 100u) * 255u + 50u) / 100u);
    }

    void invalidateScreen();

    /** @brief Dreht das Querformat und zeichnet Sperre oder aktive Ansicht vollständig neu. @param rotation 3 oder 1. @param now Millisekunden. */
    void setDisplayRotation(uint8_t rotation, uint32_t now)
    {
        if (M5.Display.getRotation() == rotation)
            return;
        M5.Display.setRotation(rotation);
        if (s_access.active())
            s_access.activate(now);
        else
            invalidateScreen();
        LOG_INFO_F("DISPLAY Rotation=%u", rotation);
    }

    /** @brief Übernimmt Helligkeit und Ausrichtung der Bildschirmseite. @param brightness Prozent 10..100. @param rotation Feste Rotation 3 oder 1. @param autoRotate Lage des Sensors verwenden, ohne Sensor gilt die feste Rotation. @return false bei ungültigen Werten. */
    bool applyScreen(uint8_t brightness, uint8_t rotation, bool autoRotate)
    {
        if (brightness < Settings::BrightnessMin || brightness > Settings::BrightnessMax || (rotation != Settings::RotationNormal && rotation != Settings::RotationFlipped))
            return false;
        if (!s_timeWindow.sleeping())
            M5.Display.setBrightness(backlight(brightness));
        s_autoRotate = autoRotate && s_orientation.ready();
        // Mit Automatik gilt die erkannte Lage, liegend oder noch unklar bleibt die aktuelle Drehung.
        const uint8_t sensed = s_autoRotate ? s_orientation.update(millis()) : 0;
        setDisplayRotation(s_autoRotate ? (sensed ? sensed : static_cast<uint8_t>(M5.Display.getRotation())) : rotation, millis());
        return true;
    }

    /** @brief Setzt den Schlaf-/Aufweckübergang zentral für Display, Audio und PIN um. Ohne PIN-Sperre öffnet das Aufwecken wie im Original direkt den MainScreen. */
    void applyWindow(Tab5TimeWindow::Event event, uint32_t now, bool contactHeld = false)
    {
        if (event == Tab5TimeWindow::Event::None)
            return;
        showScreen(Screen::Home);
        if (s_config.pinLock)
            s_access.activate(now, contactHeld);
        else if (contactHeld)
            s_homeNavigationContact = true; // Der Aufweckkontakt darf keine Kachel öffnen.
        M5.Display.setBrightness(event == Tab5TimeWindow::Event::Sleep ? 0 : backlight(s_config.brightness));
        if (event == Tab5TimeWindow::Event::Sleep)
            LOG_INFO("ZEITFENSTER Schlaf");
        else
            LOG_INFO(s_config.pinLock ? "ZEITFENSTER Wach, PIN erforderlich" : "ZEITFENSTER Wach");
    }

    /** @brief Fordert das Ausschalten des Tab5 an: Der Ton stoppt, das Tab5 wechselt dunkel ins Hauptmenü, powerOffWhenReady() schaltet danach aus. @param emptyBattery true beim leeren Akku, false nach abgelaufenem Sleep-Timer. */
    void requestPowerOff(bool emptyBattery)
    {
        applyWindow(s_timeWindow.sleepNow(), millis());
        s_powerOff = true;
        s_powerOffEmpty = emptyBattery;
        s_powerOffAt = millis();
    }

    /** @brief Schaltet das Tab5 nach einer Anforderung aus, sobald der Ton steht, die Frist PowerOffDelayMs um ist und weder Webportal noch FTP die Karte halten. Danach schaltet nur die Ein-/Aus-Taste wieder ein. Weckt vorher eine Berührung das Tab5, entfällt das Ausschalten nach dem Sleep-Timer, beim leeren Akku bleibt es dabei. Läuft das Tab5 nach der Abschaltfolge weiter, bleibt es dunkel und wacht wie im Zeitfenster per Berührung auf. */
    void powerOffWhenReady()
    {
        if (!s_powerOff)
            return;
        if (!s_powerOffEmpty && !s_timeWindow.sleeping())
        {
            s_powerOff = false;
            return;
        }
        if (!audioStopped() || s_services.fileLeased() || millis() - s_powerOffAt <= PowerOffDelayMs)
            return;
        s_powerOff = false;
        const char *reason = s_powerOffEmpty ? "AKKU leer," : "SLEEP-TIMER";
        LOG_INFO_F("%s Tab5 schaltet aus", reason);
        const bool confirmed = Tab5Board::powerOff();
        LOG_ERROR_F("%s Tab5 läuft nach der Abschaltfolge weiter, I2C %s. Display bleibt dunkel", reason, confirmed ? "bestätigt" : "FEHLER");
    }

    /** @brief Stellt nach einem Modal nur den darunterliegenden Bildschirm wieder her. */
    void invalidateScreen()
    {
        if (s_screen == Screen::Home)
            s_home.invalidate();
        else if (s_screen == Screen::Radio)
            s_radio.invalidate();
        else if (s_screen == Screen::Settings)
            s_settings.invalidate();
        else
            s_sd.invalidate();
    }

    /** @brief Bestätigt Auswahl sofort, der Radiozeiger gibt den späteren Start frei. */
    void radioAction(const RetroRadio::Input &input)
    {
        using A = RetroRadio::Action;
        if (input.action == A::Select)
        {
            Station station;
            s_radioAck = input.requestId;
            s_radioFailed = input.stationsRevision != s_stationsRevision || !s_stations.getStation(input.station, station) || !station.url[0];
            // cancelPendingStart würde die gerade vom Radio angelegte Auswahl entwerten.
            muteAudio();
            g_audioManager.requestStop();
            s_source = Source::None;
            s_audioToken = 0;
            s_title[0] = 0;
            g_audioManager.consumeAudioData();
            s_visualizer.resetSignal();
            if (!s_radioFailed)
                s_selectedStation = input.station;
        }
        else if (input.action == A::Start)
        {
            Station station;
            s_radioStream = input.requestId;
            muteAudio();
            const uint32_t token = nextAudioToken();
            s_radioFailed = !s_codecReady || s_services.wifiBusy() || s_wifiPending || WiFi.status() != WL_CONNECTED || input.station != s_selectedStation || !s_stations.getStation(input.station, station) || !g_audioManager.requestStart(station.url, input.station, token);
            if (!s_radioFailed)
            {
                s_source = Source::Radio;
                s_audioToken = token;
            }
        }
        else if (input.action == A::Mute)
        {
            const bool unmute = s_userMuted || s_volume == 0;
            if (unmute && s_volume == 0)
                setVolume(RadioPreferences::unmuteVolume(s_beforeMute, AudioManager::DefaultVolume));
            setUserMuted(!unmute);
            s_lastStatus = 0;
        }
        else if (input.action == A::Home)
            showScreen(Screen::Home);
        else if (input.action == A::Volume)
        {
            setVolume(constrain(input.value, 0, AudioManager::MaxVolume));
            s_lastStatus = 0;
        }
        else if (input.action == A::Tone && input.control >= 0 && input.control < 3)
        {
            s_tone[input.control] = constrain(input.value, -12, 12);
            g_audioManager.setTone(s_tone[0], s_tone[1], s_tone[2]);
            s_lastStatus = 0;
        }
        else if (input.action == A::Balance)
        {
            s_balance = constrain(input.value, -16, 16);
            g_audioManager.setBalance(s_balance);
            s_lastStatus = 0;
        }
        else if (input.action == A::EyeChanged)
        {
            Settings::Request request;
            request.type = Settings::RequestType::Save;
            request.id = UINT32_MAX - 2;
            request.baselineRevision = s_services.configuration(request.configuration);
            request.configuration.eyeStyle = input.value;
            if (!s_services.request(request))
            {
                s_radio.setEyeStyle(s_config.eyeStyle);
                LOG_ERROR("RADIO Röhrenstil nicht gespeichert: Dienst belegt");
            }
        }
        else if (input.action == A::Reset)
        {
            // Dieselben Vorgaben wie auf einem Gerät ohne gespeicherte Radiowerte: Pegel, Balance, Klang, Modus und Stile.
            const RadioPreferences defaults;
            setVolume(defaults.volume);
            s_balance = defaults.balance;
            s_visualizer.applyPreferences(defaults);
            memcpy(s_tone, defaults.tone, sizeof(s_tone));
            g_audioManager.setBalance(defaults.balance);
            g_audioManager.setTone(defaults.tone[0], defaults.tone[1], defaults.tone[2]);
            s_lastStatus = 0;
        }
        else if (input.action == A::Sleep)
            requestPowerOff(false);
    }

    /** @brief Führt externe Senderwahl ebenfalls durch die native Zeigerbewegung. @param steps Zahl der Sender mit Adresse vor (positiv) oder zurück, am Ende der Liste geht es am anderen Ende weiter. Gewählt wird einmal, das Ziel. */
    void nextStation(int steps)
    {
        if (s_screen != Screen::Radio)
            showScreen(Screen::Radio);
        const int count = s_stations.getStationCount(), direction = steps < 0 ? -1 : 1;
        int target = -1, from = s_selectedStation;
        for (int left = abs(steps); left > 0; --left)
        {
            int found = -1;
            for (int i = 1; i <= count && found < 0; ++i)
            {
                const int index = ((from + direction * i) % count + count) % count;
                Station station;
                if (s_stations.getStation(index, station) && station.url[0])
                    found = index;
            }
            if (found < 0)
                break;
            target = from = found;
        }
        if (target >= 0)
            radioAction(s_radio.selectStation(target, millis()));
    }

    /** @brief Sucht den Favoriten mit der Nummer aus dem Favoritendialog: die Sender mit Favoritenmerker in der Reihenfolge der Senderliste. @param number Ab 1. @return Senderindex, -1 ohne solchen Favoriten oder ohne Adresse. */
    int presetStation(int number)
    {
        const int count = s_stations.getStationCount();
        for (int i = 0, found = 0; i < count; ++i)
        {
            Station station;
            if (s_stations.getStation(i, station) && station.preset && ++found == number)
                return station.url[0] ? i : -1;
        }
        return -1;
    }

    /** @brief Nummer des gewählten Senders unter den Favoriten, 0 ohne. Gesucht wird nur nach einem Wechsel des Senders oder der Senderliste. */
    uint8_t activePreset()
    {
        static int station = -2;
        static uint32_t revision = 0;
        static uint8_t number = 0;
        if (station == s_selectedStation && revision == s_stationsRevision)
            return number;
        station = s_selectedStation;
        revision = s_stationsRevision;
        number = 0;
        for (int i = 0, found = 0; i <= station; ++i)
        {
            Station entry;
            if (!s_stations.getStation(i, entry) || !entry.preset)
                continue;
            ++found;
            if (i == station && entry.url[0] && found <= UINT8_MAX)
                number = static_cast<uint8_t>(found);
        }
        return number;
    }

    /** @brief Abbild der Zentrale für die Bedienlogik der Einheiten. Nur im UI-Task. */
    UnitControls::State unitState()
    {
        UnitControls::State state;
        state.screen = s_screen == Screen::Home ? UnitControls::Screen::Home : s_screen == Screen::Radio ? UnitControls::Screen::Radio
                                                                           : s_screen == Screen::Sd      ? UnitControls::Screen::Sd
                                                                                                         : UnitControls::Screen::Settings;
        state.sleeping = s_timeWindow.sleeping();
        state.locked = s_access.active();
        state.muted = s_userMuted;
        state.volume = s_volume;
        state.maxVolume = AudioManager::MaxVolume;
        if (s_screen == Screen::Radio)
        {
            state.modal = s_radio.modal();
            state.presets = s_radio.presetsOpen();
            state.sleepDialog = s_radio.sleepDialogOpen();
            state.sleepRunning = s_radio.sleepTimerRunning();
            state.preset = activePreset();
        }
        else if (s_screen == Screen::Sd)
        {
            using Source = SdPlaybackStatus::State;
            using Target = UnitControls::Playback;
            const Source playback = s_sd.playbackState();
            state.modal = s_sd.modalActive();
            state.folder = s_sd.folderOpen();
            state.sleepDialog = s_sd.sleepDialogOpen();
            state.sleepRunning = s_sd.sleepTimerRunning();
            state.playback = playback == Source::Starting ? Target::Starting : playback == Source::Playing ? Target::Playing
                                                                           : playback == Source::Paused    ? Target::Paused
                                                                           : playback == Source::Stopped   ? Target::Stopped
                                                                           : playback == Source::Ended     ? Target::Ended
                                                                           : playback == Source::Error     ? Target::Error
                                                                                                           : Target::Idle;
        }
        return state;
    }

    /** @brief Führt die Befehle der Bedieneinheiten über dieselben Wege aus wie Touch und USB. Nur im UI-Task. */
    class UnitActions final : public UnitControls::Actions
    {
    public:
        void changeVolume(uint8_t volume) override
        {
            // Der Pegel gilt sofort, die Anzeige gleitet in glideKnob() nach, statt um die Rastung des Drehgebers zu springen.
            const uint8_t shown = s_shownVolume;
            RetroRadio::Input input;
            input.action = RetroRadio::Action::Volume;
            input.value = volume;
            radioAction(input);
            s_shownVolume = shown;
        }

        void toggleMute() override
        {
            RetroRadio::Input input;
            input.action = RetroRadio::Action::Mute;
            radioAction(input);
        }

        void stepStation(int steps) override
        {
            nextStation(steps);
        }

        void togglePresets() override
        {
            s_radio.togglePresets(millis());
        }

        void selectPreset(uint8_t number) override
        {
            const int station = presetStation(number);
            if (station < 0)
                return;
            if (s_screen != Screen::Radio)
                showScreen(Screen::Radio);
            s_radio.closePresets();
            radioAction(s_radio.selectStation(station, millis()));
        }

        void moveCursor(int steps) override
        {
            if (s_screen == Screen::Radio)
                s_radio.moveCursor(steps);
            else if (s_screen == Screen::Sd)
                s_sd.moveCursor(steps);
        }

        void confirmCursor(bool held) override
        {
            if (s_screen == Screen::Radio)
                s_radio.confirmCursor();
            else if (s_screen == Screen::Sd)
                s_sd.confirmCursor(held);
        }

        void pressSdKey(UnitControls::SdKey key) override
        {
            using Source = UnitControls::SdKey;
            using Target = SdPlayer::Key;
            if (s_screen == Screen::Sd)
                s_sd.press(key == Source::Previous ? Target::Previous : key == Source::PlayPause ? Target::PlayPause
                                                                    : key == Source::Stop        ? Target::Stop
                                                                    : key == Source::Next        ? Target::Next
                                                                    : key == Source::Folder      ? Target::Folder
                                                                                                 : Target::FolderCancel,
                           millis());
        }

        void openSleepTimer() override
        {
            if (s_screen == Screen::Radio)
                s_radio.openSleepTimer(millis());
            else if (s_screen == Screen::Sd)
                s_sd.openSleepTimer(millis());
        }

        void chooseSleep(int choice) override
        {
            if (s_screen == Screen::Radio)
                s_radio.chooseSleep(choice);
            else if (s_screen == Screen::Sd)
                s_sd.chooseSleep(choice);
        }

        void switchTo(UnitControls::Screen screen) override
        {
            showScreen(screen == UnitControls::Screen::Home ? Screen::Home : screen == UnitControls::Screen::Radio ? Screen::Radio
                                                                         : screen == UnitControls::Screen::Sd      ? Screen::Sd
                                                                                                                   : Screen::Settings);
        }

        void standby() override
        {
            applyWindow(s_timeWindow.sleepNow(), millis());
        }

        void wake() override
        {
            applyWindow(s_timeWindow.wakeNow(), millis());
        }
    };

    /** @brief Hängt eine Adresse an die kommagetrennte Liste an. Eine zu lange Liste endet mit ", ...". @return false, wenn die Liste voll ist. */
    bool appendI2cAddress(char *list, size_t size, uint8_t address)
    {
        char item[8];
        snprintf(item, sizeof(item), "%s0x%02X", list[0] ? ", " : "", address);
        if (strlen(list) + strlen(item) + 6 > size)
        {
            stringutils::safeAppend(list, size, ", ...");
            return false;
        }
        stringutils::safeAppend(list, size, item);
        return true;
    }

    /** @brief Übernimmt ein neues Suchergebnis von Port A, führt die Ereignisse der Bedieneinheiten aus und übergibt das Bild ihrer LEDs. Wartet nie am Bus, den bedient der Task von s_units. Ohne Einheit bleibt es bei zwei Abfragen ohne Wirkung. @param now millis() des Durchlaufs. @param blocked Ein Web-Screenshot überträgt, die Bedienung ruht wie beim Touch. */
    void updateUnits(uint32_t now, bool blocked)
    {
        Tab5Units::Scan scan;
        if (s_units.takeScan(scan))
        {
            s_i2cPortA = scan.blocked ? Settings::BusScan::Blocked : Settings::BusScan::Done;
            s_i2cPortAList[0] = 0;
            for (uint8_t address = 0x08; address < 0x78; ++address)
                if ((scan.found[address >> 3] & (1U << (address & 7))) && !appendI2cAddress(s_i2cPortAList, sizeof(s_i2cPortAList), address))
                    break;
            LOG_INFO_F("I2C Port A (%d): %s", static_cast<int>(s_i2cPortA), s_i2cPortAList);
            s_lastStatus = 0;
        }
        UnitActions actions;
        UnitControls::Event event;
        while (s_units.poll(event))
        {
            // Während der Sperre verfallen Ereignisse. Die Logik vergisst dabei gehaltene Buttons, damit ein verpasstes Loslassen später nichts auslöst.
            if (blocked)
                s_unitControls.reset();
            else
                s_unitControls.handle(event, unitState(), actions);
        }
        if (blocked || !s_units.active())
            return;
        s_unitControls.update(now, unitState(), actions);
        if (now - s_unitLedsAt >= UnitLedsMs)
        {
            s_unitLedsAt = now;
            s_units.setLeds(s_unitControls.leds(now, unitState()));
        }
    }

    /** @brief Kopiert SD-Aktionen ohne reentrante Statusantwort, Stopp/Stumm/Home haben Vorrang. */
    bool queueSdAction(void *, const SdPlayerAction &action)
    {
        using A = SdPlayerAction::Type;
        if (action.type == A::Stop || action.type == A::Mute || action.type == A::Home)
        {
            s_priorityAction = action;
            s_havePriority = true;
            return true;
        }
        return !s_services.fileLeased() && s_sdActions && xQueueSend(s_sdActions, &action, 0) == pdPASS;
    }

    /** @brief Kopiert SD-Dateiaufträge zum einzigen Dateidienst. */
    bool queueFiles(void *, const SdFileRequest &request)
    {
        return s_servicesReady && s_services.requestFiles(request);
    }

    /** @brief Fordert das Cover des laufenden SD-Titels an. @param event Von audio-lite gemeldete Lage des eingebetteten Bilds, beim Titelstart leer: Der Dienst sucht dann nur das Ordnerbild. */
    void requestSdCover(const AudioManager::CoverEvent &event)
    {
        AppServices::CoverRequest request;
        request.mediaGeneration = s_sdMedia;
        request.playbackId = s_sdPlayback;
        request.trackId = s_sdTrack;
        request.event = event;
        stringutils::safeCopy(request.path, s_sdPath);
        if (!s_services.requestCover(request))
            LOG_ERROR("SD Coverauftrag nicht angenommen");
    }

    /** @brief Verarbeitet höchstens einen angenommenen SD-Auftrag pro Loop. */
    void processSdAction()
    {
        SdPlayerAction action;
        if (s_havePriority)
        {
            action = s_priorityAction;
            s_havePriority = false;
            SdPlayerAction discarded;
            if (action.type != SdPlayerAction::Type::Mute)
                while (xQueueReceive(s_sdActions, &discarded, 0) == pdPASS)
                {
                }
        }
        else if (xQueueReceive(s_sdActions, &action, 0) != pdPASS)
            return;
        using A = SdPlayerAction::Type;
        s_sdFailed = false;
        if (action.type == A::Stop || action.type == A::Home)
        {
            stopAudio();
            s_sdStop = action.requestId;
            if (action.type == A::Home)
                showScreen(Screen::Home);
        }
        else if (action.type == A::Mute || action.type == A::Volume || action.type == A::Balance || action.type == A::Tone || action.type == A::Reset || action.type == A::VisualizerChanged || action.type == A::Sleep)
        {
            RetroRadio::Input input;
            input.value = action.value;
            input.control = action.control;
            input.action = action.type == A::Mute ? RetroRadio::Action::Mute : action.type == A::Volume ? RetroRadio::Action::Volume
                                                                           : action.type == A::Balance  ? RetroRadio::Action::Balance
                                                                           : action.type == A::Tone     ? RetroRadio::Action::Tone
                                                                           : action.type == A::Reset    ? RetroRadio::Action::Reset
                                                                           : action.type == A::Sleep    ? RetroRadio::Action::Sleep
                                                                                                        : RetroRadio::Action::VisualizerChanged;
            radioAction(input);
            s_sdAck = action.requestId;
        }
        else if (action.type == A::RetryMedia)
        {
            s_services.retryMedia();
            s_sdAck = action.requestId;
        }
        else if (action.type == A::PlayFile)
        {
            stopAudio();
            stringutils::safeCopy(s_sdPath, action.path);
            s_sdPlayback = action.playbackId;
            s_sdTrack = action.trackId;
            s_sdMedia = action.mediaGeneration;
            char path[320];
            const int length = snprintf(path, sizeof(path), "/sdcard%s", action.path);
            const auto media = s_services.mediaStatus();
            const uint32_t token = nextAudioToken();
            s_sdFailed = s_services.fileLeased() || !s_codecReady || s_screen != Screen::Sd || media.media != SdServiceStatus::Media::Ready || action.mediaGeneration != media.mediaGeneration || !FileExplorer::validPath(action.path) || !FileExplorer::supportedFile(action.path) || length < 0 || static_cast<size_t>(length) >= sizeof(path) || !g_audioManager.requestFile(path, token);
            s_source = Source::Sd;
            if (!s_sdFailed)
            {
                s_audioToken = token;
                s_sdControl = action.requestId;
                requestSdCover({});
            }
            else
                s_sdAck = action.requestId;
        }
        else
        {
            const bool current = s_source == Source::Sd && action.playbackId == s_sdPlayback && action.trackId == s_sdTrack && action.mediaGeneration == s_sdMedia;
            if (action.type == A::Pause)
                muteAudio();
            const bool accepted = current && (action.type == A::Seek ? g_audioManager.requestSeek(action.positionSeconds, action.requestId) : g_audioManager.requestPause(action.type == A::Pause, action.requestId));
            if (accepted)
                s_sdControl = action.requestId;
            else
            {
                s_sdFailed = true;
                s_sdAck = action.requestId;
            }
        }
    }

    /** @brief Meldet einen echten oder abgewiesenen zentralen Konfigurationsabschluss. */
    void completeSettings(const Settings::Request &request, bool success, Settings::Error error = Settings::Error::Service)
    {
        Settings::Completion c;
        c.type = request.type;
        c.id = request.id;
        c.outcome = success ? Settings::Outcome::Success : Settings::Outcome::Failed;
        c.error = success ? Settings::Error::None : error;
        s_settings.complete(c);
    }

    /** @brief Reicht den Stand des Bluetooth-Senders an die Einstellungen weiter, nur bei geändertem Änderungszähler. */
    void forwardBluetooth()
    {
        if (s_btSender.version() == s_btVersion)
            return;
        static BtSender::Status bt; // rund 1 KiB, deshalb nicht auf dem Stack des Loop-Tasks
        s_btSender.status(bt);
        s_btVersion = bt.version;
        s_btLevel = bt.link.headphoneLevel;
        s_btReports = bt.link.levelReports;
        s_settings.setBluetooth(bt.present, bt.stand, bt.link, bt.version);
    }

    /** @brief Stoppt Audio vor WLAN-Zugriff, die Zugangsdaten bleiben bis zur Übergabe im begrenzten RAM-Puffer. */
    bool deferWifi(const Settings::Request &request)
    {
        if (!s_servicesReady || s_wifiPending || s_services.wifiBusy())
            return false;
        stopAudio();
        s_wifiWaiting = request;
        s_wifiPending = true;
        s_wifiWaitingAt = millis();
        return true;
    }

    /** @brief Bearbeitet UI-Aufträge und liefert ausschließlich bestätigte Dienstergebnisse zurück. */
    void processSettings()
    {
        Settings::Request request;
        while (s_settings.takeRequest(request))
        {
            using T = Settings::RequestType;
            if (request.type == T::Mute)
                completeSettings(request, setUserMuted(true));
            else if (request.type == T::PreviewSound)
            {
                completeSettings(request, applySound(request.sound), Settings::Error::Invalid);
            }
            else if (request.type == T::PreviewScreen)
            {
                completeSettings(request, applyScreen(request.configuration.brightness, request.configuration.rotation, request.configuration.autoRotate), Settings::Error::Invalid);
            }
            else if (request.type == T::PreviewUkw)
            {
                applyTransmitters(request.configuration);
                completeSettings(request, true);
            }
            else if (request.type == T::SetVolume)
            {
                setVolume(std::min(request.sound.volume, AudioManager::MaxVolume));
                s_lastStatus = 0;
                completeSettings(request, true);
            }
            else if (request.type == T::PreviewPlayback)
            {
                bool ok = true;
                if (!request.sound.playing)
                    stopAudio();
                else
                {
                    Station station;
                    const uint32_t token = nextAudioToken();
                    muteAudio();
                    ok = s_codecReady && !s_services.wifiBusy() && !s_wifiPending && s_services.networkStatus().connected && s_stations.getStation(s_selectedStation, station) && g_audioManager.requestStart(station.url, s_selectedStation, token);
                    if (ok)
                    {
                        s_source = Source::Radio;
                        s_audioToken = token;
                    }
                }
                s_lastStatus = 0;
                completeSettings(request, ok, Settings::Error::NoNetwork);
            }
            else if (request.type == T::Home)
            {
                completeSettings(request, true);
                showScreen(Screen::Home);
            }
            else if (request.type == T::Restart)
            {
                stopAudio();
                s_restart = true;
                s_restartAt = millis();
                completeSettings(request, true);
            }
            else if (request.type == T::Scan || request.type == T::TestProfile)
            {
                if (!deferWifi(request))
                {
                    if (request.type == T::Scan)
                        s_settings.completeScan(request.id, Settings::Outcome::Failed, nullptr, 0, false, Settings::Error::Busy);
                    else
                        completeSettings(request, false, Settings::Error::Busy);
                }
            }
            else if (request.type >= T::BtSearch && request.type <= T::BtTone)
            {
                // Der Sender nimmt Befehle ohne Warten an, Antworten des Pico erreichen die Seite über forwardBluetooth().
                static constexpr BtSender::Command Commands[] = {BtSender::Command::Search, BtSender::Command::Connect, BtSender::Command::Disconnect, BtSender::Command::Forget, BtSender::Command::Tone};
                static_assert(sizeof(Commands) / sizeof(Commands[0]) == static_cast<size_t>(T::BtTone) - static_cast<size_t>(T::BtSearch) + 1, "Ein Befehl je Bluetooth-Auftrag in der Reihenfolge von RequestType");
                const auto answer = s_btSender.request(Commands[static_cast<size_t>(request.type) - static_cast<size_t>(T::BtSearch)], request.btAddress);
                if (answer != BtSender::Request::Accepted)
                    completeSettings(request, false, answer == BtSender::Request::Busy ? Settings::Error::Busy : answer == BtSender::Request::Invalid ? Settings::Error::Invalid
                                                                                                                                                      : Settings::Error::Unavailable);
            }
            else if ((request.type == T::CancelScan || request.type == T::CancelTest) && s_wifiPending && request.targetId == s_wifiWaiting.id)
            {
                s_wifiPending = false;
                mbedtls_platform_zeroize(&s_wifiWaiting, sizeof(s_wifiWaiting));
            }
            else if (!s_servicesReady || !s_services.request(request))
            {
                if (request.type == T::Save || request.type == T::ResetDefaults)
                    s_settings.completeSave(request.id, false, s_config, 0, Settings::Error::Busy);
                else
                    completeSettings(request, false, Settings::Error::Busy);
            }
            mbedtls_platform_zeroize(&request, sizeof(request));
        }
        if (s_wifiPending && (audioStopped() || millis() - s_wifiWaitingAt > 15000))
        {
            const bool submitted = audioStopped() && s_services.request(s_wifiWaiting);
            if (!submitted)
            {
                if (s_wifiWaiting.type == Settings::RequestType::Scan)
                    s_settings.completeScan(s_wifiWaiting.id, Settings::Outcome::Failed, nullptr, 0, false, Settings::Error::Busy);
                else
                    completeSettings(s_wifiWaiting, false, Settings::Error::Busy);
                LOG_PLAIN_F("WIFI_PROFILE ERROR_START");
            }
            s_wifiPending = false;
            mbedtls_platform_zeroize(&s_wifiWaiting, sizeof(s_wifiWaiting));
        }
        static AppServices::Result result;
        while (s_services.takeResult(result))
        {
            using T = Settings::RequestType;
            if (result.type == T::Save || result.type == T::ResetDefaults)
            {
                s_settings.completeSave(result.id, result.outcome == Settings::Outcome::Success, result.config, result.revision, result.error);
                // Der Log-Schalter schaltet wie im Original nur die Logausgabe, alle anderen Werte bleiben unverändert und werden nicht neu angewendet.
                if (result.outcome == Settings::Outcome::Success && result.changedFields == Settings::SerialLogs)
                {
                    s_config = result.config;
                    Logger::getInstance().setEnabled(s_config.serialLogs);
                }
                // Die PIN-Sperre wirkt wie im Original sofort: Ausgeschaltet gibt sie einen offenen Sperrbildschirm frei, eingeschaltet meldet sie alle Websitzungen ab, die Browser sperren dann.
                else if (result.outcome == Settings::Outcome::Success && result.changedFields == Settings::PinLock)
                {
                    s_config = result.config;
                    if (s_config.pinLock)
                        s_web.invalidateSessions();
                    else
                    {
                        s_corner.reset();
                        if (s_access.active())
                        {
                            s_access.deactivate();
                            s_home.invalidate();
                        }
                    }
                    LOG_INFO_F("PINSPERRE Schalter=%u", s_config.pinLock);
                }
                // Der Sekundenzeiger wirkt sofort und ohne Neustart, alle anderen Werte und die Websitzungen bleiben unverändert.
                else if (result.outcome == Settings::Outcome::Success && result.changedFields == Settings::SecondHand)
                {
                    s_config = result.config;
                    s_home.setSecondSweep(s_config.secondSweep);
                    LOG_INFO_F("SEKUNDENZEIGER Schleichend=%u", s_config.secondSweep);
                }
                else if (result.outcome == Settings::Outcome::Success)
                {
                    // Der Dienst hat die gesicherten Radiowerte schon gelöscht. Ohne diesen Schritt schriebe rememberRadioState() den bisherigen Stand vor dem Neustart zurück.
                    if (result.type == T::ResetDefaults)
                        resetRadioState();
                    s_config = result.config;
                    s_web.invalidateSessions();
                    s_settings.setConfiguration(s_config, result.revision);
                    s_visualizer.setLanguage(s_config.language);
                    s_sd.setLanguage(s_config.language);
                    s_visualizer.setVuSettings(s_config.vuBallistics, s_config.vuSensitivity);
                    s_radio.setEyeStyle(s_config.eyeStyle);
                    applySound(s_services.sound());
                    applyScreen(s_config.brightness, s_config.rotation, s_config.autoRotate);
                    applyTransmitters(s_config);
                    s_home.setSecondSweep(s_config.secondSweep);
                    Logger::getInstance().setEnabled(s_config.serialLogs);
                    if (s_screen == Screen::Settings)
                        s_settings.show(s_config.language);
                    s_lastStatus = 0;
                }
            }
            else if (result.type == T::Scan)
                s_settings.completeScan(result.id, result.outcome, result.networks, result.count, result.more, result.error);
            else
            {
                Settings::Completion c;
                c.type = result.type;
                c.id = result.id;
                c.outcome = result.outcome;
                c.error = result.error;
                memcpy(c.ipv4, result.ip, sizeof(c.ipv4));
                s_settings.complete(c);
            }
            if (result.id == s_webSettingsId)
            {
                const bool success = result.outcome == Settings::Outcome::Success;
                const int code = success ? 200 : result.error == Settings::Error::Conflict     ? 409
                                             : result.error == Settings::Error::Invalid        ? 400
                                             : result.error == Settings::Error::Authentication ? 403
                                                                                               : 500;
                s_web.complete(result.id, code);
                s_webSettingsId = 0;
                if (success)
                {
                    s_settings.setConfiguration(s_config, result.revision);
                    // Das Umschalten des Sekundenzeigers im Webportal meldet den Browser nicht ab.
                    if (result.changedFields != Settings::SecondHand)
                        s_web.invalidateSessions();
                    if (s_webRestart)
                    {
                        stopAudio();
                        s_restart = true;
                        s_restartAt = millis();
                    }
                }
                s_webRestart = false;
            }
            if (result.id == ThemeRequestId)
            {
                const bool success = result.outcome == Settings::Outcome::Success;
                LOG_PLAIN_F("THEMA_USB %s Revision=%llu", success ? "GESPEICHERT NEUSTART" : "FEHLER", static_cast<unsigned long long>(result.revision));
                if (success)
                {
                    stopAudio();
                    s_restart = true;
                    s_restartAt = millis();
                }
            }
            mbedtls_platform_zeroize(&result, sizeof(result));
        }
        AppServices::ModernResult modern;
        while (s_services.takeModernResult(modern))
            if (modern.id == ModernRequestId && modern.error != Settings::Error::None)
                LOG_PLAIN_F("MODERN_USB FEHLER Grund=%u", static_cast<unsigned>(modern.error));
            else if (modern.id == ModernRequestId)
            {
                LOG_PLAIN_F("MODERN_USB GESPEICHERT NEUSTART Eintrag=%u", modern.stored);
                stopAudio();
                s_restart = true;
                s_restartAt = millis();
            }
            else if (s_webModernId && modern.id == s_webModernId)
            {
                const bool success = modern.error == Settings::Error::None;
                const bool theme = s_webTheme.type == Settings::RequestType::Save;
                s_webModernId = 0;
                if (success)
                    LOG_PLAIN_F("MODERN_WEB GESPEICHERT Eintrag=%u Neustart=%u Thema=%u", modern.stored, s_webModernRestart, theme);
                else
                    LOG_PLAIN_F("MODERN_WEB FEHLER Grund=%u", static_cast<unsigned>(modern.error));
                // Mit Thema beantwortet erst dessen Speichern den Webauftrag und startet höchstens einmal neu.
                if (success && theme && s_services.request(s_webTheme))
                {
                    s_webSettingsId = modern.id;
                    s_webRestart = s_webModernRestart;
                }
                else if (!success)
                    s_web.complete(modern.id, modern.error == Settings::Error::Invalid ? 400 : 500);
                else if (theme)
                    s_web.complete(modern.id, 503);
                else
                {
                    s_web.complete(modern.id, 200);
                    if (s_webModernRestart)
                    {
                        stopAudio();
                        s_restart = true;
                        s_restartAt = millis();
                    }
                }
                s_webModernRestart = false;
                mbedtls_platform_zeroize(&s_webTheme, sizeof(s_webTheme));
                s_webTheme.type = Settings::RequestType::None;
            }
        if (s_restart && audioStopped() && millis() - s_restartAt > 1000)
            ESP.restart();
    }

    /** @brief Meldet laufende oder wartende SD-Wiedergabe, solange vergibt der Koordinator keine Kartensperre. */
    bool sdBusy()
    {
        return s_source == Source::Sd || uxQueueMessagesWaiting(s_sdActions);
    }

    /** @brief Beantwortet eine wartende Anforderung der Kartensperre durch den FTP-Dienst: keine Sperre bei laufender oder wartender SD-Wiedergabe und keine, solange das Webportal sie hält. */
    void processFtp()
    {
        if (!s_ftpReady)
            return;
        auto &requests = s_ftp.leaseRequests();
        const uint32_t id = requests.pending();
        if (!id)
            return;
        const auto answer = s_services.grantFileLease(FileLease::Owner::Ftp, sdBusy());
        if (requests.answer(id, answer))
            s_services.releaseFileLease(FileLease::Owner::Ftp);
    }

    /** @brief Liefert den Platz, auf dem der Sender von Platz old nach dem Umsortieren steht. @param order Bisheriger Platz je neuem Platz, MAX_STATIONS Einträge. @return Neuer Platz, old unverändert, wenn er außerhalb der Liste liegt (etwa -1 ohne Auswahl). */
    int movedStation(const uint8_t *order, int old)
    {
        for (int i = 0; i < MAX_STATIONS; ++i)
            if (order[i] == old)
                return i;
        return old;
    }

    /** @brief Meldet eine laufende USB-Bildübertragung, die den gemeinsamen Aufnahmeplatz belegt. Ohne USB-Fernsteuerung gibt es keine. */
    bool usbShotActive()
    {
#if TAB5_USB_FERNSTEUERUNG
        return s_screenshot.active();
#else
        return false;
#endif
    }

    /** @brief Führt begrenzte Webaufträge im einzigen UI-/Audiokoordinator aus. */
    void processWeb()
    {
        if (!s_webReady)
            return;
        uint32_t completedId = 0;
        int completedCode = 200;
        static WebPortal::Command command;
        if (s_web.take(command))
        {
            using A = WebPortal::Action;
            int code = 200;
            bool deferred = false;
            if (command.action == A::Settings)
            {
                if (s_webSettingsId || !s_services.request(command.settings))
                    code = 503;
                else
                {
                    s_webSettingsId = command.id;
                    s_webRestart = command.restart;
                    deferred = true;
                }
            }
            else if (command.action == A::Theme)
            {
                // Grundfarben zuerst. Ein Thema im selben Auftrag folgt nach deren Abschluss, ohne Farben geht es direkt an den Dienst.
                const bool colors = command.values[0] != 0;
                if (s_webSettingsId || s_webModernId || !(colors ? s_services.requestModern(command.modern) : s_services.request(command.settings)))
                    code = 503;
                else if (colors)
                {
                    s_webModernId = command.id;
                    s_webModernRestart = command.restart;
                    s_webTheme = command.settings;
                    deferred = true;
                }
                else
                {
                    s_webSettingsId = command.id;
                    s_webRestart = command.restart;
                    deferred = true;
                }
            }
            else if (command.action == A::Screenshot)
                code = usbShotActive() ? 409 : s_web.capture(M5.Display) ? 200
                                                                         : 503;
            else if (command.action == A::LeaseFiles)
                code = s_services.grantFileLease(FileLease::Owner::Web, sdBusy()) == FileLease::Answer::Granted ? 200 : 409;
            else if (command.action == A::ReleaseFiles)
                s_services.releaseFileLease(FileLease::Owner::Web);
            else if (command.action == A::Reboot)
            {
                stopAudio();
                s_restart = true;
                s_restartAt = millis();
            }
            else if (command.action == A::StationsChanged)
            {
                if (command.reorder)
                {
                    // Erst hier zuordnen, die lokale Senderwahl kann seit dem Eingang der Anfrage gewechselt haben. Der laufende Stream bleibt und gehört ab jetzt zum neuen Platz.
                    s_selectedStation = movedStation(command.order, s_selectedStation);
                    s_webStation = movedStation(command.order, s_webStation);
                }
                else if (s_source == Source::Radio && s_selectedStation >= 0 && s_selectedStation < MAX_STATIONS && (command.values[s_selectedStation / 24] & (1u << (s_selectedStation % 24))))
                    stopAudio();
                // Die Radioansicht verwirft beim Revisionswechsel einen Senderstart, der noch auf die Nadel wartet. Ein Webauftrag dafür bekäme kein PCM mehr.
                if (s_webStationId && s_source != Source::Radio)
                {
                    s_web.complete(s_webStationId, 409);
                    s_webStationId = 0;
                }
                ++s_stationsRevision;
                s_radio.invalidate();
            }
            else if (command.action == A::Station)
            {
                Station station;
                if (s_access.active() || s_timeWindow.sleeping() || s_screen != Screen::Radio || s_radio.modal() || s_webStationId)
                    code = 409;
                else if (!s_stations.getStation(command.values[0], station) || !station.url[0])
                    code = 400;
                else if (!s_services.networkStatus().connected)
                    code = 503;
                else if (s_source == Source::Radio && s_selectedStation == command.values[0] && g_audioManager.getStatus().state == AudioManager::State::Streaming)
                    code = 200;
                else
                {
                    radioAction(s_radio.selectStation(command.values[0], millis()));
                    if (s_radioFailed)
                        code = 503;
                    else
                    {
                        s_webStationId = command.id;
                        s_webStation = command.values[0];
                        s_webStationDeadline = command.expires;
                        deferred = true;
                    }
                }
            }
            else
            {
                if (command.action == A::Volume)
                    setVolume(command.values[0]);
                else if (command.action == A::Mute)
                    code = setUserMuted(command.values[0]) ? 200 : 503;
                else if (command.action == A::Balance)
                {
                    s_balance = command.values[0];
                    g_audioManager.setBalance(s_balance);
                }
                else if (command.action == A::Tone)
                {
                    for (int i = 0; i < 3; ++i)
                        s_tone[i] = command.values[i];
                    g_audioManager.setTone(s_tone[0], s_tone[1], s_tone[2]);
                }
                s_lastStatus = 0;
            }
            if (!deferred)
            {
                completedId = command.id;
                completedCode = code;
            }
            mbedtls_platform_zeroize(&command, sizeof(command));
        }
        if (s_webStationId)
        {
            const auto audio = g_audioManager.getStatus();
            int code = 0;
            if (s_screen != Screen::Radio || s_access.active() || s_selectedStation != s_webStation)
                code = 409;
            else if (s_radioFailed || (s_audioToken && audio.requestId == s_audioToken && audio.state == AudioManager::State::Error))
                code = 503;
            else if (s_source == Source::Radio && s_audioToken && audio.requestId == s_audioToken && audio.state == AudioManager::State::Streaming && audio.pcmAgeMs < 1000)
                code = 200;
            else if (static_cast<int32_t>(millis() - s_webStationDeadline) >= 0)
            {
                stopAudio();
                code = 504;
            }
            if (code)
            {
                s_web.complete(s_webStationId, code);
                s_webStationId = 0;
            }
        }
        WebPortal::State value;
        value.locked = s_access.active() || s_timeWindow.sleeping();
        value.sdBusy = sdBusy();
        value.radio = s_screen == Screen::Radio && !value.locked;
        value.muted = s_userMuted;
        value.volume = s_volume;
        value.balance = s_balance;
        memcpy(value.tone, s_tone, 3);
        value.station = s_selectedStation;
        value.eyeStyle = s_config.eyeStyle;
        value.stationsRevision = s_stationsRevision;
        value.firmwareBytes = s_firmwareBytes;
        value.appAddress = s_appAddress;
        value.appCapacity = s_appCapacity;
        stringutils::safeCopy(value.title, s_title);
        const auto audio = g_audioManager.getStatus();
        value.playing = s_audioToken && audio.requestId == s_audioToken && audio.state == AudioManager::State::Streaming;
        snprintf(value.bitrate, sizeof(value.bitrate), "%lu kbps", static_cast<unsigned long>(audio.bitRate / 1000));
        s_web.publish(value);
        if (completedId)
            s_web.complete(completedId, completedCode);
    }

    /** @brief Fragt die Adressen 0x08..0x77 ab (wie der Startscan von RetroRadio) und listet die antwortenden kommagetrennt. Eine zu lange Liste endet mit ", ...". @param bus Vorbereiteter Bus. @param frequency Takt in Hz. @param list Zielpuffer. @param size Größe des Zielpuffers. */
    void scanI2cBus(const m5::I2C_Class &bus, uint32_t frequency, char *list, size_t size)
    {
        list[0] = 0;
        for (uint8_t address = 0x08; address < 0x78; ++address)
            if (bus.scanID(address, frequency) && !appendI2cAddress(list, size, address))
                break;
    }

    /** @brief Einmaliger I2C-Startscan des internen Busses. Nur vor dem Start von Audio, Diensten und Touchschleife aufrufen, damit kein anderer Zugriff dazwischenkommt. Port A sucht der Task von s_units ab, sobald die Bus-5-V anliegen, das Ergebnis übernimmt updateUnits(). */
    void scanInternalI2c()
    {
        scanI2cBus(M5.In_I2C, Tab5Board::I2cFrequency, s_i2cInternalList, sizeof(s_i2cInternalList));
        s_i2cInternal = Settings::BusScan::Done;
        LOG_INFO_F("I2C Startscan intern: %s", s_i2cInternalList);
    }

    /** @brief Ergebnis von switchBusPower(). */
    enum class BusPowerResult : uint8_t
    {
        Done,    ///< EXT5V_EN steht wie gewünscht, bestätigt am Pegel des Pins
        Foreign, ///< Nicht eingeschaltet: Der Pico läuft schon ohne Bus-5-V, etwa am Programmieradapter
        Failed   ///< I2C-Fehler oder falscher Pegel an EXT5V_EN
    };

    /** @brief Schreibt die Register eines Expanders als „Richtung/Ausgang/Hochohmig/PullEin/PullAuswahl/Eingang“ in Hex, „-“ nach einem Lesefehler. */
    void formatExpander(bool read, const Tab5Board::ExpanderRegisters &registers, char (&text)[20])
    {
        if (!read)
            snprintf(text, sizeof(text), "-");
        else
            snprintf(text, sizeof(text), "%02x/%02x/%02x/%02x/%02x/%02x", registers.direction, registers.output, registers.highImpedance, registers.pullEnable, registers.pullSelect, registers.input);
    }

    /**
     * @brief Schaltet die 5 V an M5-Bus 28 für den Bluetooth-Sender und loggt E1 und E2 vor und nach dem Schalten.
     *
     * Schaltet nicht ein, solange sie aus ist und der Pico trotzdem läuft: Dann hängt er an einer fremden Versorgung, etwa dem Programmieradapter, und hätte zwei 3,3-V-Quellen gegeneinander. Nur aus dem UI-Task und erst nach BtSender::begin(), das G7 als Eingang mit Pull-down einstellt.
     * @param on true schaltet ein.
     * @param reason Anlass für die Logzeile.
     */
    BusPowerResult switchBusPower(bool on, const char *reason)
    {
        Tab5Board::ExpanderRegisters e1Before, e2Before, e1After, e2After;
        const bool e1BeforeRead = Tab5Board::readExpander(Tab5Board::ExpanderAddress, e1Before);
        const bool e2BeforeRead = Tab5Board::readExpander(Tab5Board::Expander2Address, e2Before);
        const bool wasOn = e1BeforeRead && (e1Before.input & Tab5Board::BusPowerMask);
        BusPowerResult result = BusPowerResult::Failed;
        if (on && !wasOn && s_btSender.picoAwake())
            result = BusPowerResult::Foreign;
        else if (Tab5Board::setBusPower(on))
        {
            result = BusPowerResult::Done;
            s_busPower = on;
        }
        const bool e1AfterRead = Tab5Board::readExpander(Tab5Board::ExpanderAddress, e1After);
        const bool e2AfterRead = Tab5Board::readExpander(Tab5Board::Expander2Address, e2After);
        char texts[4][20];
        formatExpander(e1BeforeRead, e1Before, texts[0]);
        formatExpander(e1AfterRead, e1After, texts[1]);
        formatExpander(e2BeforeRead, e2Before, texts[2]);
        formatExpander(e2AfterRead, e2After, texts[3]);
        const char *outcome = result == BusPowerResult::Done ? "ok" : result == BusPowerResult::Foreign ? "bleibt aus, Pico laeuft ohne Bus-5-V (Programmieradapter?)"
                                                                                                        : "FEHLER";
        LOG_INFO_F("BUS5V %s (%s): %s | E1 %s -> %s | E2 %s -> %s", on ? "an" : "aus", reason, outcome, texts[0], texts[1], texts[2], texts[3]);
        return result;
    }

    /** @brief Erstellt zusammengehörige lokale Zeit-/Netzabbilder höchstens einmal pro Sekunde. */
    void updateSystemStatus(uint32_t now)
    {
        if (s_lastStatus && now - s_lastStatus < 1000)
            return;
        s_lastStatus = now;
        const time_t current = time(nullptr);
        tm local{};
        localtime_r(&current, &local);
        const bool valid = local.tm_year >= 100 && local.tm_year < 200;
        {
            // Spannung und Strom der Akkuleitung aus dem INA226, Ladestatus aus E2: drei kurze I2C-Zugriffe je Sekunde im UI-Task. Der Takt ist eigen, weil Bedienwege wie der Lautstärkeknopf die Statusrunde vorzeitig auslösen. Mehrere Messungen je Sekunde füllen sonst das Messfenster mit gleichen Werten, und ein fehlender Akku gilt kurz als erkannt.
            if (!s_batteryReadAt || now - s_batteryReadAt >= 1000)
            {
                s_batteryReadAt = now;
                const uint32_t before = micros();
                Tab5Battery::Sample sample;
                sample.millivolts = static_cast<uint16_t>(std::max<int32_t>(0, M5.Power.getBatteryVoltage()));
                sample.milliamps = static_cast<int16_t>(std::max<int32_t>(INT16_MIN, std::min<int32_t>(INT16_MAX, M5.Power.getBatteryCurrent())));
                sample.charging = M5.Power.isCharging() == m5::Power_Class::is_charging;
                s_batteryReadUs = micros() - before;
                s_battery.feed(sample);
                // Eine vollständige Ladung hat die Akkugröße geliefert, der Dienst-Task schreibt sie in den Flash.
                Tab5Battery::Calibration learned;
                if (s_battery.takeCalibration(learned))
                    s_services.saveBattery(learned);
            }
            const auto &battery = s_battery.status();
            s_batteryState.present = battery.present;
            s_batteryState.external = battery.external;
            s_batteryState.percent = battery.percent;
            // Fast leer und ohne Strom von außen blinkt das Symbol im Takt des Doppelpunkts der Digitaluhren.
            s_batteryState.blinkOff = battery.present && !battery.external && battery.low && (local.tm_sec & 1);
            s_access.setBattery(s_batteryState);
        }
        auto &home = s_homeStatus;
        ++home.revision;
        home.battery = s_batteryState;
        home.language = s_config.language;
        home.timeZoneRevision = s_services.timeRevision();
        home.timeValid = valid && local.tm_year >= 124;
        home.year = local.tm_year + 1900;
        home.month = local.tm_mon + 1;
        home.day = local.tm_mday;
        home.weekday = local.tm_wday;
        home.hour = local.tm_hour;
        home.minute = local.tm_min;
        home.second = local.tm_sec;
        home.dstActive = local.tm_isdst > 0;
        home.ntpSynced = s_services.ntpSynced();
        const auto net = s_services.networkStatus();
        const bool connected = net.connected;
        home.wifi = connected ? MainScreen::WifiState::Connected : (s_wifiPending || s_services.wifiBusy() || s_services.wifiConnecting()) ? MainScreen::WifiState::Connecting
                                                                                                                                           : MainScreen::WifiState::Disconnected;
        home.signalValid = connected;
        home.signalPercent = std::max(0, std::min(100, 2 * (static_cast<int>(net.rssi) + 100)));
        home.ipv4Valid = connected && net.ip[0];
        memcpy(home.ipv4, net.ip, 4);
        stringutils::safeCopy(home.ssid, net.ssid);
        s_home.setStatus(home);
        auto &status = s_settingsStatus;
        ++status.revision;
        status.battery = s_batteryState;
        status.batteryCapacityMah = s_battery.status().calibration.capacityMah;
        status.batteryLearned = s_battery.status().calibration.learned;
        status.timeValid = valid;
        status.ntpConfirmed = home.ntpSynced;
        status.localTime = {home.year, home.month, home.day, home.hour, home.minute};
        status.wifiConnected = status.signalValid = connected;
        status.rssi = net.rssi;
        memcpy(status.ipv4, home.ipv4, 4);
        stringutils::safeCopy(status.connectedSsid, home.ssid);
        stringutils::safeCopy(status.mac, net.mac);
        memcpy(status.gateway, net.gateway, 4);
        status.channel = net.channel;
        status.second = local.tm_sec;
        status.heapFree = ESP.getFreeHeap();
        status.psramFree = ESP.getFreePsram();
        status.firmwareBytes = s_firmwareBytes;
        status.sound = s_audioSettings;
        status.sound.volume = s_volume;
        const auto audio = g_audioManager.getStatus();
        status.sound.playing = s_audioToken && (audio.requestId != s_audioToken || audio.state == AudioManager::State::Starting || audio.state == AudioManager::State::Streaming);
        status.rmsValid = s_audioToken && audio.requestId == s_audioToken && audio.state == AudioManager::State::Streaming && audio.pcmAgeMs < 1000;
        const float rms = std::max(g_audioManager.getRMSLeft(), g_audioManager.getRMSRight());
        status.rmsDb = status.rmsValid ? 20.0f * log10f(std::max(0.001f, rms)) : -60.0f;
        status.pinKnown = status.pinSet = s_servicesReady;
        status.uptimeSeconds = now / 1000;
        status.flashBytes = s_flashBytes;
        status.psramBytes = s_psramBytes;
        status.i2cInternal = s_i2cInternal;
        status.i2cPortA = s_i2cPortA;
        stringutils::safeCopy(status.i2cInternalList, s_i2cInternalList);
        stringutils::safeCopy(status.i2cPortAList, s_i2cPortAList);
        float chipTemp = 0.0f;
        status.chipTempValid = s_chipTemp && temperature_sensor_get_celsius(s_chipTemp, &chipTemp) == ESP_OK;
        status.chipTempC10 = status.chipTempValid ? static_cast<int16_t>(lroundf(chipTemp * 10.0f)) : 0;
        stringutils::safeCopy(status.device, "M5Stack Tab5 · ESP32-P4");
        stringutils::safeCopy(status.firmware, FW_VERSION);
        s_settings.setStatus(status);
        applyWindow(s_timeWindow.evaluate(home.timeValid, local, s_config.timeWindows), now);
        // Ein leerer Akku fordert das Ausschalten einmal an, auch im dunklen Zustand des Zeitfensters. Strom von außen nimmt die Meldung zurück.
        if (!s_battery.status().empty)
            s_emptyHandled = false;
        else if (!s_emptyHandled && !s_powerOff)
        {
            s_emptyHandled = true;
            requestPowerOff(true);
        }
    }

    /** @brief Verarbeitet nur Metadaten der aktuellen, quellenübergreifend eindeutigen Wiedergabe. */
    void updatePlayback(uint32_t now)
    {
        const auto audio = g_audioManager.getStatus();
        const bool current = s_audioToken && audio.requestId == s_audioToken;
        // audio-lite gibt mit der Quellrate aus. Der Pico rechnet sie für Kopfhörer und optischen Ausgang um, stellt den UKW-Modulator darauf ein und erfährt auch einen Wechsel mitten im Strom.
        if (current)
            s_btSender.setRate(audio.sampleRate);
        if (s_listening && (s_userMuted || !current || audio.state != AudioManager::State::Streaming || audio.pcmAgeMs > 1000))
            muteAudio();
        if (!s_listening && !s_userMuted && s_codecReady)
            enableAudio();
        AudioManagerEventType type;
        char event[AudioManager::MAX_EVENT_STRING_LENGTH];
        uint32_t token;
        for (int i = 0; i < 12 && g_audioManager.dequeueEvent(type, event, sizeof(event), &token); ++i)
        {
            if (!s_audioToken || token != s_audioToken)
                continue;
            if (type == AudioManagerEventType::STREAM_TITLE || type == AudioManagerEventType::ID3_TITLE)
                stringutils::safeCopyUtf8(s_title, event);
            else if (type == AudioManagerEventType::ID3_ARTIST)
                stringutils::safeCopyUtf8(s_artist, event);
            else if (type == AudioManagerEventType::ID3_ALBUM)
                stringutils::safeCopyUtf8(s_album, event);
        }
        RetroRadio::State radio;
        radio.language = s_config.language;
        radio.stationsRevision = s_stationsRevision;
        radio.acknowledgedRequestId = s_radioAck;
        radio.selectedStation = s_selectedStation;
        radio.streamRequestId = s_radioStream;
        // Jeder Senderwechsel stoppt den Stream zuerst, ein laufender gehört also stets zu s_selectedStation. Der Wert folgt auch einem Umsortieren im Webportal.
        radio.streamStation = current && s_source == Source::Radio ? s_selectedStation : -1;
        radio.streamState = s_source == Source::Radio ? (current ? audio.state : AudioManager::State::Starting) : AudioManager::State::Idle;
        radio.requestFailed = s_radioFailed;
        radio.wifiConnected = WiFi.status() == WL_CONNECTED;
        radio.wifiSignalPercent = s_homeStatus.signalValid ? s_homeStatus.signalPercent : 0;
        radio.muted = s_userMuted;
        radio.timeValid = s_homeStatus.timeValid;
        radio.hour = s_homeStatus.hour;
        radio.minute = s_homeStatus.minute;
        radio.second = s_homeStatus.second;
        radio.battery = s_batteryState;
        radio.volume = s_shownVolume;
        radio.balance = s_balance;
        memcpy(radio.tone, s_tone, sizeof(s_tone));
        if (current && s_source == Source::Radio)
        {
            radio.sampleRate = audio.sampleRate;
            radio.bitRate = audio.bitRate;
            radio.codec = audio.codec;
            stringutils::safeCopy(radio.title, s_title);
        }
        Station station;
        if (s_stations.getStation(s_selectedStation, station))
            stringutils::safeCopy(radio.stationName, station.name);
        s_radio.setState(radio);
        // RDS für den UKW-Modulator: Programmname fest aus der UKW-Seite oder aus dem Sender, Radiotext aus dem Titel, beim SD-Player mit Interpret. Der Pico kürzt auf 8 bzw. 64 Zeichen, BtSender sendet nur Änderungen.
        {
            char radioText[BtProtocol::RdsTextBytes];
            if (s_source == Source::None)
                radioText[0] = 0;
            else if (s_source == Source::Sd && s_artist[0] && s_title[0])
            {
                stringutils::safeCopyUtf8(radioText, s_artist);
                const size_t used = strlen(radioText);
                if (used + 4 < sizeof(radioText))
                {
                    memcpy(radioText + used, " - ", 4);
                    stringutils::safeCopyUtf8(radioText + used + 3, sizeof(radioText) - used - 3, s_title);
                }
            }
            else
                stringutils::safeCopyUtf8(radioText, s_title);
            const char *programName = RdsDefaultName;
            if (s_rdsName[0])
                programName = s_rdsName;
            else if (s_source == Source::Radio && radio.stationName[0])
                programName = radio.stationName;
            s_btSender.setRds(programName, radioText);
        }
        if (s_sdStop && audioStopped())
        {
            s_sdAck = s_sdStop;
            s_sdStop = 0;
        }
        if (s_sdControl && current && (audio.controlRequestId == s_sdControl || s_sdControl == s_sdPlayback))
        {
            s_sdAck = s_sdControl;
            s_sdFailed = audio.commandFailed;
            s_sdControl = 0;
        }
        SdPlaybackStatus sd;
        sd.revision = ++s_sdRevision;
        sd.mediaGeneration = s_sdMedia;
        sd.playbackId = s_sdPlayback;
        sd.trackId = s_sdTrack;
        sd.acknowledgedRequest = s_sdAck;
        sd.muted = s_userMuted;
        sd.commandFailed = s_sdFailed;
        sd.source = s_source == Source::Sd ? SdPlaybackStatus::Source::Sd : s_source == Source::Radio ? SdPlaybackStatus::Source::Radio
                                                                                                      : SdPlaybackStatus::Source::None;
        using State = SdPlaybackStatus::State;
        if (s_source != Source::Sd)
            sd.state = State::Stopped;
        else if (s_sdFailed)
            sd.state = State::Error;
        else if (!current)
            sd.state = State::Starting;
        else
        {
            sd.state = audio.state == AudioManager::State::Error ? State::Error : audio.state == AudioManager::State::Ended                          ? State::Ended
                                                                              : audio.state == AudioManager::State::Paused                           ? State::Paused
                                                                              : audio.state == AudioManager::State::Streaming && audio.fileConfirmed ? State::Playing
                                                                              : audio.state == AudioManager::State::Idle                             ? State::Stopped
                                                                                                                                                     : State::Starting;
            sd.fileConfirmed = audio.fileConfirmed;
            sd.positionSeconds = audio.positionSeconds;
            sd.durationSeconds = audio.durationSeconds;
            sd.bitRate = audio.bitRate;
            sd.durationKnown = audio.durationSeconds > 0;
            sd.seekable = audio.fileConfirmed && sd.durationKnown && audio.state == AudioManager::State::Streaming;
            stringutils::safeCopyUtf8(sd.title, s_title);
            stringutils::safeCopyUtf8(sd.artist, s_artist);
            stringutils::safeCopyUtf8(sd.album, s_album);
        }
        sd.timeValid = s_homeStatus.timeValid;
        sd.hour = s_homeStatus.hour;
        sd.minute = s_homeStatus.minute;
        sd.second = s_homeStatus.second;
        sd.battery = s_batteryState;
        sd.volume = s_shownVolume;
        sd.balance = s_balance;
        memcpy(sd.tone, s_tone, 3);
        s_sd.setServices(s_services.mediaStatus());
        s_sd.setPlayback(sd);
        AudioManager::CoverEvent coverEvent;
        if (g_audioManager.takeCover(coverEvent) && s_source == Source::Sd && coverEvent.requestId == s_audioToken)
            requestSdCover(coverEvent);
        SdCoverFrame cover;
        if (s_services.takeCover(cover))
        {
            s_sd.setCover(cover);
            s_services.releaseCover();
        }
        SdFileResult files;
        if (s_services.takeFiles(files))
        {
            s_sd.acceptFiles(files);
            s_services.releaseFiles();
        }
    }

    /** @brief Verteilt einen Kontakt ausschließlich an das oberste sichtbare Modul. */
    void handleTouch(SettingsUi::TouchPhase phase, int16_t x, int16_t y, uint32_t now)
    {
        const auto accessPhase = static_cast<Tab5Access::TouchPhase>(phase);
        const bool contactHeld = phase == SettingsUi::TouchPhase::Press || phase == SettingsUi::TouchPhase::Move;
        const auto wake = s_timeWindow.observeTouch(contactHeld);
        if (wake != Tab5TimeWindow::Event::None)
        {
            applyWindow(wake, now, contactHeld);
            return;
        }
        if (s_timeWindow.sleeping())
            return;
        if (s_access.active())
        {
            if (s_access.touch(accessPhase, x, y, now))
                s_home.invalidate();
            return;
        }
        // Die Eckengeste sperrt wie im Original nur bei eingeschalteter PIN-Sperre.
        if (s_screen == Screen::Home && s_config.pinLock)
        {
            const bool wasTracking = s_corner.tracking();
            if (s_corner.touch(accessPhase, x, y))
            {
                showScreen(Screen::Home);
                s_access.activate(now, contactHeld);
                return;
            }
            if (wasTracking || s_corner.tracking())
                return;
        }
        if (s_homeNavigationContact)
        {
            if (phase == SettingsUi::TouchPhase::Release || phase == SettingsUi::TouchPhase::Cancel)
                s_homeNavigationContact = false;
            return;
        }
        if (s_screen == Screen::Home)
        {
            const auto action = s_home.touch(static_cast<MainScreen::TouchPhase>(phase), x, y);
            s_homeNavigationContact = action != MainScreen::Action::None;
            if (action == MainScreen::Action::Radio)
                showScreen(Screen::Radio);
            else if (action == MainScreen::Action::SdPlayer)
                showScreen(Screen::Sd);
            else if (action == MainScreen::Action::Settings)
                showScreen(Screen::Settings);
        }
        else if (s_screen == Screen::Radio)
            radioAction(s_radio.touch(static_cast<RetroRadio::TouchPhase>(phase), x, y, now));
        else if (s_screen == Screen::Settings)
            s_settings.touch(phase, x, y);
        else
            s_sd.touch({static_cast<SdTouchPhase>(phase), x, y, now});
    }

#if TAB5_USB_FERNSTEUERUNG
    /** @brief Decodiert begrenzte USB-Hexfelder ohne Ausgabe von Zugangsdaten. */
    bool decodeWifiField(const char *source, char *out, size_t capacity)
    {
        const size_t length = strlen(source);
        if (length % 2 || length / 2 >= capacity)
            return false;
        for (size_t i = 0; i < length; i += 2)
        {
            unsigned byte;
            if (!isxdigit(static_cast<unsigned char>(source[i])) || !isxdigit(static_cast<unsigned char>(source[i + 1])) || sscanf(source + i, "%2x", &byte) != 1 || byte == 0)
                return false;
            out[i / 2] = static_cast<char>(byte);
        }
        out[length / 2] = 0;
        return true;
    }

    /** @brief Nimmt ein WLAN-Profil per USB (Zeile \@wifi:<SSID hex>:<Passwort hex>) entgegen und leitet es nur als temporären Verbindungstest weiter, es wird niemals gespeichert. */
    void receiveWifiProfile(char *line)
    {
        Settings::Request request;
        request.type = Settings::RequestType::TestProfile;
        request.id = UINT32_MAX;
        char *password = strncmp(line, "@wifi:", 6) == 0 ? strchr(line + 6, ':') : nullptr;
        bool valid = false;
        if (password)
        {
            *password++ = 0;
            valid = decodeWifiField(line + 6, request.profile.ssid, sizeof(request.profile.ssid)) && request.profile.ssid[0] && decodeWifiField(password, request.profile.password, sizeof(request.profile.password));
        }
        LOG_PLAIN_F("%s", !valid ? "WIFI_PROFILE INVALID" : deferWifi(request) ? "WIFI_PROFILE ACCEPTED_RAM_ONLY"
                                                                               : "WIFI_PROFILE BUSY_OR_INVALID");
        mbedtls_platform_zeroize(&request, sizeof(request));
    }

    /** @brief Speichert den Themenindex aus einer USB-Zeile \@thema:<N> als vollständige Kopie der Konfiguration mit neuer Revision, der Neustart folgt nach dem bestätigten Speichern. Ein ungültiger Index ergibt nur eine Logzeile. */
    void receiveTheme(const char *line)
    {
        int index = -1, end = 0;
        if (sscanf(line, "@thema:%d%n", &index, &end) != 1 || line[end] || index < 0 || index >= ThemenAnzahl)
        {
            LOG_PLAIN_F("THEMA_USB INVALID");
            return;
        }
        Settings::Request request;
        request.type = Settings::RequestType::Save;
        request.id = ThemeRequestId;
        request.baselineRevision = s_services.configuration(request.configuration);
        request.configuration.theme = static_cast<uint8_t>(index);
        const bool accepted = s_servicesReady && s_services.request(request);
        LOG_PLAIN_F("THEMA_USB Index=%d %s", index, accepted ? "SPEICHERN" : "BUSY");
        // Die Kopie enthält auch die WLAN-Passwörter.
        mbedtls_platform_zeroize(&request, sizeof(request));
    }
#endif

    /** @brief Schreibt die von der Vorgabe abweichenden bearbeitbaren Grundfarben von Modern als „Name=RRGGBB,...“. @param text Puffer, 400 Byte reichen für alle 18. @return text oder „keine“. */
    const char *modernDifferences(const ModernFarben &colors, char *text, size_t size)
    {
        size_t used = 0;
        for (size_t i = ModernErsteBearbeitbare; i < ModernFarbenAnzahl; ++i)
            if (colors.rgb[i] != ModernVorgabe.rgb[i] && used < size)
                used += snprintf(text + used, size - used, "%s%s=%06lX", used ? "," : "", ModernGrundfarben[i].name, static_cast<unsigned long>(colors.rgb[i]));
        return used ? text : "keine";
    }

#if TAB5_USB_FERNSTEUERUNG
    /** @brief Speichert aus einer USB-Zeile \@modernfarbe:<Name>:<RRGGBB> eine bearbeitbare Grundfarbe von Modern zusammen mit den übrigen gespeicherten oder stellt mit \@modernfarbe:vorgabe die Vorgaben wieder her, der Neustart folgt nach dem bestätigten Speichern. Jede andere Zeile ergibt nur eine Logzeile. */
    void receiveModern(const char *line)
    {
        AppServices::ModernRequest request;
        request.id = ModernRequestId;
        const char *argument = line + strlen("@modernfarbe:");
        const char *separator = strchr(argument, ':');
        char name[16]{};
        size_t index = ModernFarbenAnzahl;
        uint32_t value = 0;
        if (separator && static_cast<size_t>(separator - argument) < sizeof(name))
        {
            memcpy(name, argument, separator - argument);
            index = modernFarbeNachName(name);
        }
        if (strcmp(argument, "vorgabe") == 0)
            request.reset = true;
        else if (index < ModernErsteBearbeitbare || index >= ModernFarbenAnzahl || !rgbAusHex(separator + 1, value))
        {
            LOG_PLAIN_F("MODERN_USB INVALID");
            return;
        }
        else
        {
            s_services.modernColors(request.colors);
            request.colors.rgb[index] = value;
        }
        const bool accepted = s_servicesReady && s_services.requestModern(request);
        if (request.reset)
            LOG_PLAIN_F("MODERN_USB VORGABE %s", accepted ? "SPEICHERN" : "BUSY");
        else
            LOG_PLAIN_F("MODERN_USB %s=%06lX %s", name, static_cast<unsigned long>(value), accepted ? "SPEICHERN" : "BUSY");
    }

    /** @brief Verarbeitet die USB-Zeilen \@ftp:an und \@ftp:aus (Schalter nur im RAM), \@ftp:neu (neues Passwort) und \@ftp:passwort:<32 Hex>. Das Passwort verlässt das Gerät dabei nur mit dem vom Host gewählten Einmalschlüssel per XOR verknüpft, nie im Klartext. Jede andere Zeile ergibt FTP_USB INVALID. */
    void receiveFtp(const char *line)
    {
        const char *argument = line + strlen("@ftp:");
        if (!s_ftpReady)
            LOG_PLAIN_F("FTP_USB NICHT_BEREIT");
        else if (!strcmp(argument, "an") || !strcmp(argument, "aus"))
        {
            s_ftp.setEnabled(argument[1] == 'n');
            LOG_PLAIN_F("FTP_USB %s", argument[1] == 'n' ? "AN" : "AUS");
        }
        else if (!strcmp(argument, "neu"))
            LOG_PLAIN_F("FTP_USB NEU %s", s_ftp.renewPassword() ? "ANGEFORDERT" : "FEHLER");
        else if (!strncmp(argument, "passwort:", 9) && strlen(argument + 9) == 2 * FtpProtocol::PasswordCapacity && strspn(argument + 9, "0123456789abcdefABCDEF") == 2 * FtpProtocol::PasswordCapacity)
        {
            uint8_t key[FtpProtocol::PasswordCapacity];
            for (size_t i = 0; i < sizeof(key); ++i)
            {
                unsigned byte = 0;
                sscanf(argument + 9 + 2 * i, "%2x", &byte);
                key[i] = static_cast<uint8_t>(byte);
            }
            char password[FtpProtocol::PasswordCapacity]{}, hex[2 * FtpProtocol::PasswordCapacity + 1]{};
            if (s_ftp.password(password))
            {
                for (size_t i = 0; i < sizeof(key); ++i)
                    snprintf(hex + 2 * i, 3, "%02X", static_cast<uint8_t>(password[i]) ^ key[i]);
                LOG_PLAIN_F("FTP_USB PASSWORT %s", hex);
            }
            else
                LOG_PLAIN_F("FTP_USB PASSWORT FEHLT");
            mbedtls_platform_zeroize(key, sizeof(key));
            mbedtls_platform_zeroize(password, sizeof(password));
            mbedtls_platform_zeroize(hex, sizeof(hex));
        }
        else
            LOG_PLAIN_F("FTP_USB INVALID");
    }

    /** @brief Verarbeitet eine USB-Zeile \@unit...: Ohne Zusatz meldet sie Zustand und Zähler von s_units. \@unit:t:<Knopf>:<Zählschritte>, \@unit:k:<Knopf>:<0|1> und \@unit:b:<Maske hex> speisen ein Ereignis in die Bedienlogik ein, als käme es von der Einheit. Gehaltene Buttons erkennt die Logik nur mit angeschlossener Einheit, weil updateUnits() sie sonst nicht antreibt. */
    void receiveUnit(const char *line)
    {
        if (strcmp(line, "@unit") == 0)
        {
            const auto stats = s_units.stats();
            LOG_PLAIN_F("UNITS 8Encoder=%u ByteButton=%u Runden=%lu Fehler=%lu Aufgeschoben=%lu Letzte=%lu us Längste=%lu us", stats.encoder, stats.keys, static_cast<unsigned long>(stats.cycles), static_cast<unsigned long>(stats.errors), static_cast<unsigned long>(stats.dropped), static_cast<unsigned long>(stats.lastUs), static_cast<unsigned long>(stats.maxUs));
            return;
        }
        int index = 0, value = 0, end = 0;
        unsigned mask = 0;
        UnitControls::Event event;
        event.at = millis();
        if (sscanf(line, "@unit:t:%d:%d%n", &index, &value, &end) == 2 && !line[end] && index >= 0 && index < UnitControls::Knobs)
            event.type = UnitControls::Event::Type::Turn;
        else if (sscanf(line, "@unit:k:%d:%d%n", &index, &value, &end) == 2 && !line[end] && index >= 0 && index < UnitControls::Knobs && (value == 0 || value == 1))
            event.type = UnitControls::Event::Type::Knob;
        else if (sscanf(line, "@unit:b:%x%n", &mask, &end) == 1 && !line[end] && mask <= 0xFF)
        {
            event.type = UnitControls::Event::Type::Keys;
            index = 0;
            value = static_cast<int>(mask);
        }
        else
        {
            LOG_PLAIN_F("UNITS Befehl ungültig: %s", line);
            return;
        }
        event.index = static_cast<uint8_t>(index);
        event.value = value;
        UnitActions actions;
        s_unitControls.handle(event, unitState(), actions);
        LOG_PLAIN_F("UNITS eingespeist: %s", line);
    }

    /** @brief Verarbeitet eine USB-Zeile \@bt:...: test stößt den Leitungstest an (Ergebnis als Zeilen „BT TEST ...“), 5v:an und 5v:aus schalten die Bus-5-V bis zum nächsten Neustart, suche, verbinde:<Adresse>, trenne, vergiss, status und testton gehen als Befehl an den Pico (Antworten als Zeilen „BT PICO ...“). Jede andere Zeile ergibt BT_USB INVALID. */
    void receiveBt(const char *line)
    {
        const bool powerOn = strcmp(line, "@bt:5v:an") == 0;
        if (powerOn || strcmp(line, "@bt:5v:aus") == 0)
        {
            const BusPowerResult result = switchBusPower(powerOn, "USB");
            const char *state = result == BusPowerResult::Foreign ? "FREMDVERSORGT" : "FEHLER";
            if (result == BusPowerResult::Done)
                state = powerOn ? "AN" : "AUS";
            LOG_PLAIN_F("BT_USB 5V %s", state);
            return;
        }
        if (strcmp(line, "@bt:test") == 0)
        {
            const BtSender::Start start = s_btSender.startTest();
            const char *state = "NICHT_BEREIT";
            if (start == BtSender::Start::Started)
                state = "GESTARTET";
            else if (start == BtSender::Start::Busy)
                state = "LAEUFT";
            LOG_PLAIN_F("BT_USB TEST %s", state);
            return;
        }

        struct Entry
        {
            const char *line;         ///< USB-Zeile
            BtSender::Command command; ///< Befehl an den Pico
            const char *word;         ///< Wort in der Antwort
        };

        static constexpr Entry Entries[] = {{"@bt:suche", BtSender::Command::Search, "SUCHE"}, {"@bt:trenne", BtSender::Command::Disconnect, "TRENNE"}, {"@bt:vergiss", BtSender::Command::Forget, "VERGISS"}, {"@bt:status", BtSender::Command::Status, "STATUS"}, {"@bt:testton", BtSender::Command::Tone, "TESTTON"}, {"@bt:ukw", BtSender::Command::Ukw, "UKW"}};
        BtSender::Request request = BtSender::Request::Invalid;
        const char *word = nullptr;
        if (strncmp(line, "@bt:verbinde:", 13) == 0)
        {
            word = "VERBINDE";
            request = s_btSender.request(BtSender::Command::Connect, line + 13);
        }
        for (const Entry &entry : Entries)
            if (strcmp(line, entry.line) == 0)
            {
                word = entry.word;
                request = s_btSender.request(entry.command);
            }
        if (!word)
        {
            LOG_PLAIN_F("BT_USB INVALID");
            return;
        }
        const char *state = "UNGUELTIG";
        if (request == BtSender::Request::Accepted)
            state = "ANGENOMMEN";
        else if (request == BtSender::Request::NoPico)
            state = "KEIN_PICO";
        else if (request == BtSender::Request::Busy)
            state = "BELEGT";
        else if (request == BtSender::Request::NotReady)
            state = "NICHT_BEREIT";
        LOG_PLAIN_F("BT_USB %s %s", word, state);
    }

    /** @brief Protokolliert alle ES8388-Register 0x00..0x34 (Zeilen CODEC) und die sechs E1-Register (Zeile E1), nur lesend. Zum Vergleich eines stummen mit einem hörbaren Zustand. */
    void logCodecRegisters()
    {
        constexpr uint8_t LastRegister = 0x34;
        for (uint8_t base = 0; base <= LastRegister; base += 16)
        {
            char line[64];
            int at = 0;
            for (uint8_t reg = base; reg < base + 16 && reg <= LastRegister && at < static_cast<int>(sizeof(line)) - 4; ++reg)
            {
                uint8_t value = 0;
                if (Tab5Board::readCodecRegister(reg, value))
                    at += snprintf(line + at, sizeof(line) - at, " %02x", value);
                else
                    at += snprintf(line + at, sizeof(line) - at, " --");
            }
            LOG_PLAIN_F("CODEC %02x:%s", base, line);
        }
        Tab5Board::ExpanderRegisters e1;
        if (Tab5Board::readExpander(Tab5Board::ExpanderAddress, e1))
            LOG_PLAIN_F("E1 Richtung=%02x Ausgang=%02x HochZ=%02x PullEin=%02x PullAuswahl=%02x Eingang=%02x", e1.direction, e1.output, e1.highImpedance, e1.pullEnable, e1.pullSelect, e1.input);
        else
            LOG_PLAIN_F("E1 nicht lesbar");
    }

    /** @brief Verarbeitet \@akku:<0..100> (Akkubetrieb), \@akku:<0..100>:netz (Strom von außen), \@akku:demo (Vorführung aller Zustände), \@akku:echt (zurück zur Messung) und \@akku:leer (fordert das Ausschalten an, als hätte die Messung den Akku leer gemeldet, das Tab5 schaltet sich aus). Die Simulation ersetzt nur die Anzeige, gilt bis zum Neustart und lässt die Messung weiterlaufen. @param argument Text hinter \@akku:. */
    void receiveBattery(const char *argument)
    {
        int percent = -1, end = 0;
        if (strcmp(argument, "leer") == 0)
        {
            LOG_PLAIN_F("AKKU_USB Leer=1");
            requestPowerOff(true);
            return;
        }
        if (strcmp(argument, "demo") == 0)
            s_battery.demo();
        else if (strcmp(argument, "echt") == 0)
            s_battery.simulate(-1, false);
        else if (sscanf(argument, "%d%n", &percent, &end) == 1 && percent >= 0 && percent <= 100 && (!argument[end] || strcmp(argument + end, ":netz") == 0))
            s_battery.simulate(percent, argument[end] != 0);
        else
        {
            LOG_PLAIN_F("AKKU_USB INVALID");
            return;
        }
        // Die Ansichten übernehmen den neuen Stand mit dem nächsten Durchlauf statt erst zur vollen Sekunde.
        s_lastStatus = 0;
        const auto &battery = s_battery.status();
        LOG_PLAIN_F("AKKU_USB Simulation=%u Erkannt=%u Prozent=%u Netz=%u", battery.simulated, battery.present, battery.percent, battery.external);
    }

    /** @brief Verarbeitet eine USB-Zeile: \@touch:<p|m|r>:<x>:<y> speist einen Kontakt über denselben zentralen Eingabeweg wie den GT911 ein, \@thema:<N> speichert das Thema und startet neu, \@modernfarbe:... speichert Grundfarben von Modern und startet neu, \@ftp:... steuert den FTP-Dienst, \@bt:... steuert den Bluetooth-Sender, \@unit... meldet die Bedieneinheiten an Port A und speist deren Ereignisse ein, \@codec protokolliert die ES8388- und E1-Register, \@codec:<reg>:<wert> (hex) schreibt zur Diagnose ein ES8388-Register, \@akku:... simuliert die Akkuanzeige oder fordert das Ausschalten an, jede andere Zeile gilt als WLAN-Profil. */
    void receiveDiagnosticLine(char *line)
    {
        if (strncmp(line, "@unit", 5) == 0)
        {
            receiveUnit(line);
            return;
        }
        if (strcmp(line, "@codec") == 0)
        {
            logCodecRegisters();
            return;
        }
        if (strncmp(line, "@codec:", 7) == 0)
        {
            unsigned reg = 0, value = 0;
            int end = 0;
            if (sscanf(line, "@codec:%x:%x%n", &reg, &value, &end) == 2 && !line[end] && reg <= 0x34 && value <= 0xff)
                LOG_PLAIN_F("CODEC Register %02x = %02x: %s", reg, value, Tab5Board::writeCodecRegister(static_cast<uint8_t>(reg), static_cast<uint8_t>(value)) ? "bestätigt" : "FEHLER");
            else
                LOG_PLAIN_F("CODEC Befehl ungültig: %s", line);
            return;
        }
        if (strncmp(line, "@ftp:", 5) == 0)
        {
            receiveFtp(line);
            return;
        }
        if (strncmp(line, "@akku:", 6) == 0)
        {
            receiveBattery(line + 6);
            return;
        }
        if (strncmp(line, "@bt:", 4) == 0)
        {
            receiveBt(line);
            return;
        }
        if (strncmp(line, "@thema:", 7) == 0)
        {
            receiveTheme(line);
            return;
        }
        if (strncmp(line, "@modernfarbe:", 13) == 0)
        {
            receiveModern(line);
            return;
        }
        if (strncmp(line, "@touch:", 7) != 0)
        {
            receiveWifiProfile(line);
            return;
        }
        char phase = 0;
        int x = -1, y = -1, end = 0;
        if (sscanf(line, "@touch:%c:%d:%d%n", &phase, &x, &y, &end) != 3 || line[end] || x < 0 || x >= 1280 || y < 0 || y >= 720 || (phase != 'p' && phase != 'r' && phase != 'm'))
            return;
        handleTouch(phase == 'p' ? SettingsUi::TouchPhase::Press : phase == 'r' ? SettingsUi::TouchPhase::Release
                                                                                : SettingsUi::TouchPhase::Move,
                    x, y, millis());
    }

    /** @brief Liest die USB-Diagnosebefehle (Einzelbuchstaben und mit \@ beginnende Zeilen). m schaltet den Audioausgang stumm, s stoppt, ? meldet den Status. */
    void handleUsb()
    {
        Logger::AnswerScope answer; // Antworten auf USB-Befehle kommen auch bei ausgeschalteten Logs
        static char line[204]{};
        static size_t used = 0;
        static bool receiving = false, overflow = false;
        static uint32_t receivedAt = 0;
        if (receiving && millis() - receivedAt > 5000)
        {
            LOG_PLAIN_F("WIFI_PROFILE INCOMPLETE");
            mbedtls_platform_zeroize(line, sizeof(line));
            receiving = overflow = false;
            used = 0;
        }
        for (int i = 0; i < 256 && Serial.available(); ++i)
        {
            const char command = Serial.read();
            if (!receiving && command == '@')
            {
                receiving = true;
                receivedAt = millis();
            }
            if (receiving)
            {
                if (command == '\n')
                {
                    if (!overflow)
                    {
                        line[used] = 0;
                        receiveDiagnosticLine(line);
                    }
                    else
                        LOG_PLAIN_F("WIFI_PROFILE INVALID");
                    mbedtls_platform_zeroize(line, sizeof(line));
                    receiving = overflow = false;
                    used = 0;
                }
                else if (used < sizeof(line) - 1)
                    line[used++] = command;
                else
                    overflow = true;
                continue;
            }
            if (command == 'm')
                setUserMuted(true);
            else if (command == 's')
                stopAudio();
            else if ((s_access.active() || s_timeWindow.sleeping()) && strchr("np hakdrv", command))
                continue;
            else if (command == 'n')
                nextStation(1);
            else if (command == 'p')
                nextStation(-1);
            else if (command == 'h')
                showScreen(Screen::Home);
            else if (command == 'a')
                showScreen(Screen::Radio);
            else if (command == 'k')
                showScreen(Screen::Settings);
            else if (command == 'd')
                showScreen(Screen::Sd);
            else if (command == 'r')
            {
                if (s_screen != Screen::Radio)
                    showScreen(Screen::Radio);
                radioAction(s_radio.selectStation(s_selectedStation, millis()));
            }
            else if (command == 'v')
                s_visualizer.nextMode(1);
            else if (command == 'c')
                s_captureRequested = true;
            else if (command == 'x')
            {
                s_captureRequested = false;
                s_screenshot.cancel();
            }
            else if (command == '?')
            {
                const auto ppa = Tab5Render::ppaCounters();
                LOG_PLAIN_F("UI Ansicht=%u Sperre=%u Schlaf=%u PINSperre=%u Rotation=%u Helligkeit=%u PPA=%u PPAAuftraege=%lu PPAZeitgrenze=%lu PPAVerspaetet=%lu PPAAbgesichert=%lu Bilder=%lu", static_cast<unsigned>(s_screen), s_access.active(), s_timeWindow.sleeping(), s_config.pinLock, M5.Display.getRotation(), M5.Display.getBrightness(), ppa.ready, static_cast<unsigned long>(ppa.jobs), static_cast<unsigned long>(ppa.timeouts), static_cast<unsigned long>(ppa.late), static_cast<unsigned long>(ppa.guarded), static_cast<unsigned long>(Tab5Render::frames()));
                {
                    int16_t x, y, z;
                    s_orientation.raw(x, y, z);
                    LOG_PLAIN_F("LAGE Sensor=%u Automatik=%u Erkannt=%u Roh=%d,%d,%d", s_orientation.ready(), s_autoRotate, s_orientation.update(millis()), x, y, z);
                }
                LOG_PLAIN_F("SD Titel=%u Wiedergabe=%lu Datei=%u Bestaetigt=%u Zeit=%lu/%lu Auftrag=%lu", static_cast<unsigned>(s_sd.trackCount()), static_cast<unsigned long>(s_sd.playbackId()), g_audioManager.getStatus().file, g_audioManager.getStatus().fileConfirmed, static_cast<unsigned long>(g_audioManager.getStatus().positionSeconds), static_cast<unsigned long>(g_audioManager.getStatus().durationSeconds), static_cast<unsigned long>(g_audioManager.getStatus().requestId));
                const auto status = g_audioManager.getStatus();
                RadioPreferences preferences;
                s_visualizer.preferences(preferences);
                LOG_PLAIN_F("RADIO Stile=%u%u%u%u%u%u%u%u Balance=%d Klang=%d,%d,%d Auge=%u", preferences.styles[0], preferences.styles[1], preferences.styles[2], preferences.styles[3], preferences.styles[4], preferences.styles[5], preferences.styles[6], preferences.styles[7], s_balance, s_tone[0], s_tone[1], s_tone[2], s_config.eyeStyle);
                const auto rtc = s_services.rtcStatus();
                LOG_PLAIN_F("RTC Verfuegbar=%u Gueltig=%u Boot=%u Flags=0x%02x RAM-Schreiben=%lu Zeit-Schreiben=%lu Radio-NVS=%lu UTC=%lld System=%lld NTP=%u Wunschpegel=%u Stumm=%u Rueckkehr=%u", rtc.available, rtc.timeValid, rtc.restored, rtc.flags, static_cast<unsigned long>(rtc.ramWrites), static_cast<unsigned long>(rtc.timeWrites), static_cast<unsigned long>(s_services.radioFlashWrites()), static_cast<long long>(rtc.utc), static_cast<long long>(time(nullptr)), s_services.ntpSynced(), s_volume, s_userMuted, s_beforeMute);
                LOG_PLAIN_F("STATUS Radio=%u Sender=%d Auswahl=%d Ausgabe=%u Pegel=%u PCM=%lu PCMAlter=%lu ms Heap=%u PSRAMfrei=%u", static_cast<unsigned>(status.state), status.stationIndex, s_selectedStation, s_listening, status.volume, static_cast<unsigned long>(status.pcmFrames), static_cast<unsigned long>(status.pcmAgeMs), ESP.getFreeHeap(), ESP.getFreePsram());
                {
                    const auto &battery = s_battery.status();
                    LOG_PLAIN_F("AKKU Erkannt=%u Prozent=%u Netz=%u Simulation=%u Messung=%u mV=%u Glatt=%u mA=%d Laden=%u Wechsel=%u Schwankung=%u LesenUs=%lu", battery.present, battery.percent, battery.external, battery.simulated, battery.measured, battery.millivolts, battery.smoothed, battery.milliamps, battery.charging, battery.toggles, battery.spread, static_cast<unsigned long>(s_batteryReadUs));
                    LOG_PLAIN_F("AKKUSTAND Zaehler=%u.%u Voll=%u Kapazitaet=%u Gelernt=%u Ri=%u Geladen=%u Lernlauf=%u Leer=%u", battery.level10 / 10, battery.level10 % 10, battery.full, battery.calibration.capacityMah, battery.calibration.learned, battery.calibration.resistanceMohm, battery.chargedMah, battery.learning, battery.empty);
                }
                LOG_PLAIN_F("AUDIO Rate=%lu Bitrate=%lu Codec=%u Puffer=%lu Luecken=%lu LueckenMs=%lu", static_cast<unsigned long>(status.sampleRate), static_cast<unsigned long>(status.bitRate), static_cast<unsigned>(status.codec), static_cast<unsigned long>(status.inputBytes), static_cast<unsigned long>(status.pcmGaps), static_cast<unsigned long>(status.pcmGapMs));
                {
                    bool inserted = false, speaker = false;
                    const bool insertedRead = Tab5Board::readHeadphone(inserted), speakerRead = Tab5Board::readSpeaker(speaker);
                    LOG_PLAIN_F("KOPFHOERER Stecker=%u Gelesen=%d Verstaerker=%d", s_headphone.inserted(), insertedRead ? inserted : -1, speakerRead ? speaker : -1);
                }
                {
                    Settings::Configuration config;
                    const uint64_t revision = s_services.configuration(config);
                    LOG_PLAIN_F("KONFIG Revision=%llu Thema=%u Logs=%u Schleichend=%u", static_cast<unsigned long long>(revision), config.theme, config.serialLogs, config.secondSweep);
                    // Die Kopie enthält auch die WLAN-Passwörter.
                    mbedtls_platform_zeroize(&config, sizeof(config));
                    ModernFarben colors;
                    const bool stored = s_services.modernColors(colors);
                    char differences[400];
                    LOG_PLAIN_F("MODERN Eintrag=%u Abweichend=%s", stored, modernDifferences(colors, differences, sizeof(differences)));
                }
                {
                    const auto ftp = s_ftp.status();
                    const auto owner = s_services.fileLease();
                    const char *lease = owner == FileLease::Owner::Web ? "Web" : "frei";
                    if (owner == FileLease::Owner::Ftp)
                        lease = "FTP";
                    char client[16] = "keiner";
                    if (ftp.client)
                        snprintf(client, sizeof(client), "%u.%u.%u.%u", ftp.clientIp[0], ftp.clientIp[1], ftp.clientIp[2], ftp.clientIp[3]);
                    LOG_PLAIN_F("FTP Schalter=%u Lauscht=%u Adresse=%u.%u.%u.%u:%u Benutzer=%s Passwort=%s Client=%s Angemeldet=%u Transfer=%s Bytes=%llu Sitzungen=%lu Abgewiesen=%lu Fehlanmeldungen=%lu Uebertragungen=%lu Sperre=%s Stack=%lu", ftp.enabled, ftp.listening, ftp.ip[0], ftp.ip[1], ftp.ip[2], ftp.ip[3], ftp.port, FtpProtocol::User, ftp.password ? "gesetzt" : "fehlt", client, ftp.loggedIn, FtpService::transferName(ftp.transfer), static_cast<unsigned long long>(ftp.bytes), static_cast<unsigned long>(ftp.sessions), static_cast<unsigned long>(ftp.rejected), static_cast<unsigned long>(ftp.failedLogins), static_cast<unsigned long>(ftp.transfers), lease, static_cast<unsigned long>(ftp.stackFree));
                }
                {
                    BtSender::Status bt;
                    s_btSender.status(bt);
                    Tab5Board::ExpanderRegisters e1;
                    const bool e1Read = Tab5Board::readExpander(Tab5Board::ExpanderAddress, e1);
                    const int busPower = e1Read ? Tab5Board::busPowerSelected(e1) : -1, busLevel = e1Read ? (e1.input & Tab5Board::BusPowerMask) != 0 : -1;
                    LOG_PLAIN_F("BT Pico=%u Stand=%s Zustand=%s Adresse=%s Treffer=%u Suche=%s Fehler=%s Version=%lu Ton=%u Ausgabe=%u PicoStumm=%u Rate=%lu Bus5V=%d EN=%d UKW=%s/%lu/%u/%lu/%s Wunsch=%u/%lu/%u Name=%s", bt.present, bt.stand[0] ? bt.stand : "-", BtProtocol::name(bt.link.state), bt.link.device.address[0] ? bt.link.device.address : "-", bt.link.hitCount, bt.link.searchDone ? "beendet" : "-", bt.link.error[0] ? bt.link.error : "-", static_cast<unsigned long>(bt.version), s_btSender.routed(), s_btOutput, bt.link.muted, static_cast<unsigned long>(bt.link.rate), busPower, busLevel, BtProtocol::name(bt.link.ukw.state), static_cast<unsigned long>(bt.link.ukw.khz), bt.link.ukw.power, static_cast<unsigned long>(bt.link.ukw.rate), bt.link.ukw.chip[0] ? bt.link.ukw.chip : "-", s_config.ukwEnabled, static_cast<unsigned long>(s_config.ukwKhz), s_config.ukwPower, bt.link.device.name);
                }
                const AmSender::Status am = s_amSender.status();
                LOG_PLAIN_F("AM Modus=%u kHz=%lu Versorgt=%u Leitungen=%s Traeger=%u Wort=0x%07lx Schreibvorgaenge=%lu Leitungsfehler=%lu", am.mode, static_cast<unsigned long>(am.khz), am.powered, am.driven ? "getrieben" : "frei", am.carrier, static_cast<unsigned long>(am.word), static_cast<unsigned long>(am.writes), static_cast<unsigned long>(am.faults));
                const auto hosted = HostedMemory::stats();
                LOG_PLAIN_F("HOSTED PSRAM=%lu PSRAMBytes=%lu Intern=%lu InternBytes=%lu Groesste=%lu", static_cast<unsigned long>(hosted.psramCount), static_cast<unsigned long>(hosted.psramBytes), static_cast<unsigned long>(hosted.internalCount), static_cast<unsigned long>(hosted.internalBytes), static_cast<unsigned long>(hosted.largest));
                LOG_PLAIN_F("HEAP DMAfrei=%u DMABlock=%u DMAminimum=%u InternBlock=%u", static_cast<unsigned>(heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA)), static_cast<unsigned>(heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA)), static_cast<unsigned>(heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA)), static_cast<unsigned>(heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT)));
            }
        }
    }
#endif
}

/** @brief Initialisiert die bestätigte Hardware und die Module vor Wiedergabe. */
void setup()
{
    // Als Erstes, vor jeder Wartezeit: Nach einem Software-Neustart treiben G6 und G16 bis G19 sonst weiter und speisen den stromlosen Pico (BtSender::releaseAfterReset).
    const uint8_t releasedLines = BtSender::releaseAfterReset();
    const uint8_t releasedAmLines = AmSender::releaseAfterReset();
    Serial.setTxBufferSize(4096);
    Serial.begin(115200);
    delay(500);
    // Bis die gespeicherte Freigabe gelesen ist, bleibt die Ausgabe aus. Das Lesen selbst schreibt keine Logzeile.
    Logger::init(false, false, 512);
    Logger::getInstance().setEnabled(Tab5Config::loadSerialLogs());
    heap_caps_malloc_extmem_enable(InternalMallocLimit);
    HostedMemory::install();
    LOG_PLAIN_F("\nRetroRadioTab5 native Integration | Arduino %s | IDF %s", ESP_ARDUINO_VERSION_STR, esp_get_idf_version());
    // Meldungen unmittelbar vor einem Neustart (Brownout, Watchdog-Vorwarnung) erreichen die Logwarteschlange nicht mehr. Der Grund bleibt hier lesbar.
    const esp_reset_reason_t resetReason = esp_reset_reason();
    LOG_PLAIN_F("RESET Grund=%s (%d)", resetReasonName(resetReason), static_cast<int>(resetReason));
    if (releasedLines)
    {
        char lines[32] = {};
        for (size_t i = 0; i < BtProtocol::OwnedCount; ++i)
            if (releasedLines & (1u << i))
                snprintf(lines + strlen(lines), sizeof(lines) - strlen(lines), " G%u", BtProtocol::OwnedPins[i]);
        LOG_PLAIN_F("BT LEITUNG nach Neustart freigegeben:%s", lines);
    }
    if (releasedAmLines)
        LOG_PLAIN_F("AM LEITUNG nach Neustart freigegeben:%s%s%s", releasedAmLines & 1u ? " FSYNC" : "", releasedAmLines & 2u ? " SCLK" : "", releasedAmLines & 4u ? " SDATA" : "");
    if (!Tab5Board::silenceBeforeDisplay())
    {
        LOG_ERROR("Codec vor Displaystart nicht sicher stumm.");
        return;
    }
    const bool psramPassed = Tab5Board::testPsram(PsramTestBytes);
    LOG_INFO_F("SPEICHER Flash=%u PSRAM=%u Test=%s", ESP.getFlashChipSize(), ESP.getPsramSize(), psramPassed ? "OK" : "FEHLER");
    auto config = M5.config();
    config.internal_imu = config.internal_rtc = config.external_imu = config.external_rtc = false;
    // AppServices aktiviert die RTC später kontrolliert, damit M5.begin keine als verloren markierte Zeit übernehmen kann.
    config.internal_mic = config.internal_spk = false;
    config.external_speaker_value = config.external_display_value = 0;
    // output_power = true schaltet auch USB-A (E2.P3) ein, die Bus-5-V für den Bluetooth-Sender schaltet switchBusPower() allein.
    config.output_power = config.pmic_button = false;
    M5.begin(config);
    if (!psramPassed || !Tab5Board::muteRadio() || M5.Display.getBoard() != m5gfx::board_t::board_M5Tab5 || !M5.getDisplayCount())
    {
        LOG_ERROR("Speicher, Stummschaltung oder Tab5-Display nicht bestätigt.");
        return;
    }
    M5.Display.setRotation(DisplayRotation);
    M5.Display.setBrightness(backlight(Settings::BrightnessDefault));
    if (M5.Display.width() != 1280 || M5.Display.height() != 720)
    {
        LOG_ERROR("Unerwartete Displayabmessungen.");
        return;
    }
    LOG_INFO_F("Beschleunigte DSI-Übertragung: %s", Tab5Render::begin(M5.Display) ? "vorbereitet" : "M5GFX-Fallback");
    scanInternalI2c();
    LOG_INFO_F("LAGESENSOR BMI270=%s", s_orientation.begin() ? "bereit" : "FEHLT");
    // Messbereich 20..100 °C: der Chip wird im Betrieb wärmer als der vom Arduino-Helfer genutzte Bereich 10..50 °C.
    const temperature_sensor_config_t chipTempConfig = TEMPERATURE_SENSOR_CONFIG_DEFAULT(20, 100);
    if (temperature_sensor_install(&chipTempConfig, &s_chipTemp) != ESP_OK)
        s_chipTemp = nullptr;
    else if (temperature_sensor_enable(s_chipTemp) != ESP_OK)
    {
        temperature_sensor_uninstall(s_chipTemp);
        s_chipTemp = nullptr;
    }
    LOG_INFO_F("CHIPTEMPERATUR Sensor=%s", s_chipTemp ? "bereit" : "FEHLER");
    s_stations.loadStations();
    s_selectedStation = firstPresetStation();
    // Vor jedem begin(), das Farben in Sprites oder Symbolcaches einbrennt. Ein Wechsel wirkt nach dem Neustart.
    Tab5Battery::Calibration batteryCalibration;
    if (Tab5Config::loadBattery(batteryCalibration))
        s_battery.setCalibration(batteryCalibration);
    ModernFarben modern;
    const bool modernStored = Tab5Config::loadModern(modern);
    setzeModernFarben(modern);
    const uint8_t theme = Tab5Config::loadTheme();
    setzeThema(theme);
    LOG_INFO_F("THEMA Index=%u Aktiv=%s", theme, themaAktiv().name);
    {
        char differences[400];
        LOG_INFO_F("MODERN Eintrag=%u Abweichend=%s", modernStored, modernDifferences(modern, differences, sizeof(differences)));
    }
    s_sdActions = xQueueCreate(4, sizeof(SdPlayerAction));
    if (!s_sdActions || !s_visualizer.begin(M5.Display) || !s_home.begin(M5.Display) || !s_settings.begin(M5.Display) || !s_access.begin(M5.Display) || !s_radio.begin(M5.Display, s_stations, s_visualizer) || !s_sd.begin(M5.Display, s_visualizer, {nullptr, queueSdAction, queueFiles, esp_random}))
    {
        LOG_ERROR("Native Module: Puffer oder Schriften fehlen.");
        return;
    }
    // Ein Aufnahmeplatz für den Web- und, mit USB-Fernsteuerung, den USB-Screenshot. Eine laufende Übertragung weist die andere Aufnahme ab.
    s_shotPixels = static_cast<uint16_t *>(heap_caps_malloc(ShotPixels * sizeof(uint16_t), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
#if TAB5_USB_FERNSTEUERUNG
    s_screenshot.begin(s_shotPixels);
#endif
    if (!s_shotPixels)
        LOG_ERROR("Screenshot: kein Aufnahmeplatz im PSRAM.");
    // Bei laufenden Boottakten definiert herunterfahren. Der DAC bleibt aus, während der Decoder später I2S auf die Quellrate umstellt.
    const bool audioStarted = g_audioManager.begin();
    const uint32_t audioStartedAt = millis();
    while (audioStarted && g_audioManager.getStatus().state == AudioManager::State::Unavailable && millis() - audioStartedAt < AudioStartupTimeoutMs)
        delay(1);
    s_audioAvailable = audioStarted && g_audioManager.getStatus().state == AudioManager::State::Idle;
    s_codecReady = s_audioAvailable && Tab5Board::powerDownRadioCodec();
    LOG_INFO_F("ES8388 vor Quellenstart: %s", s_codecReady ? "Power-down bestätigt" : "FEHLER");
    s_servicesReady = s_services.begin(s_selectedStation);
    const uint64_t revision = s_services.configuration(s_config);
    s_settings.setConfiguration(s_config, revision);
    s_home.setSecondSweep(s_config.secondSweep);
    applyScreen(s_config.brightness, s_config.rotation, s_config.autoRotate);
    applyTransmitters(s_config);
    s_audioSettings = s_services.sound();
    // Der Tonstrom geht immer mit vollem Softwarepegel an Codec und Pico. Laut und leise macht für Lautsprecher und Buchse der DAC (applyCodecLevel).
    g_audioManager.setVolume(AudioManager::MaxVolume);
    setVolume(s_audioSettings.volume);
    applySound(s_audioSettings);
    s_access.setPinValidator([](const char *pin)
    {
        return s_servicesReady && s_services.validatePin(pin);
    });
    Settings::Capabilities caps;
    caps.save = caps.wifiProfiles = caps.wifiScan = caps.wifiTest = caps.time = caps.manualTime = caps.language = s_servicesReady;
    caps.timeWindows = caps.pinChange = caps.appearance = caps.screen = caps.theme = caps.ukw = s_servicesReady;
    caps.sound = caps.mute = s_codecReady;
    caps.maxVolume = AudioManager::MaxVolume;
    caps.restart = true;
    s_settings.setCapabilities(caps);
    s_visualizer.setLanguage(s_config.language);
    s_visualizer.setVuSettings(s_config.vuBallistics, s_config.vuSensitivity);
    s_radio.setEyeStyle(s_config.eyeStyle);
    const auto radioPreferences = s_services.radioPreferences();
    s_visualizer.applyPreferences(radioPreferences);
    s_balance = radioPreferences.balance;
    s_userMuted = radioPreferences.muted;
    s_beforeMute = radioPreferences.beforeMute;
    setVolume(radioPreferences.volume);
    memcpy(s_tone, radioPreferences.tone, 3);
    g_audioManager.setTone(s_tone[0], s_tone[1], s_tone[2]);
    g_audioManager.setBalance(s_balance);
    Station restoredStation;
    if (s_stations.getStation(radioPreferences.station, restoredStation) && restoredStation.url[0])
        s_selectedStation = radioPreferences.station;
    s_firmwareBytes = ESP.getSketchSize();
    s_flashBytes = ESP.getFlashChipSize();
    s_psramBytes = ESP.getPsramSize();
    const auto *app = esp_ota_get_running_partition();
    if (app)
    {
        s_appAddress = app->address;
        s_appCapacity = app->size;
    }
    s_ftpReady = s_servicesReady && s_ftp.begin(s_services);
    LOG_INFO_F("FTP Dienst=%u Schalter=aus", s_ftpReady);
    s_webReady = s_servicesReady && s_web.begin(s_services, s_stations, s_shotPixels, s_ftpReady ? &s_ftp : nullptr);
    LOG_INFO_F("WEB Server=%u App=0x%lx Kapazitaet=%lu Bytes", s_webReady, static_cast<unsigned long>(s_appAddress), static_cast<unsigned long>(s_appCapacity));
    LOG_INFO_F("BT Sender=%s", s_btSender.begin() ? "bereit" : "FEHLER");
    // Erst nach BtSender::begin(): G7 ist dann Eingang mit Pull-down, und ein Pico am Programmieradapter fällt auf, bevor die Bus-5-V gegen ihn arbeitet. Er startet so auch erst nach WLAN, Karte und Audio.
    switchBusPower(true, "Start");
    // Port A bekommt seine 5 V mit dem Bus. Die Bedieneinheiten sucht ein eigener Task erst danach, der Start wartet nicht auf sie.
    if (s_units.begin())
        s_units.start();
    else
        LOG_ERROR("UNITS Task nicht angelegt, Port A bleibt unbenutzt");
    s_home.show();
    if (s_config.pinLock)
        s_access.activate(millis());
    LOG_INFO_F("PINSPERRE Schalter=%u", s_config.pinLock);
    s_ready = true;
    LOG_INFO_F("DISPLAY Panel=%s Breite=%d Höhe=%d Touch=%s Rotation=%u", Tab5Render::panelName(M5.Display), M5.Display.width(), M5.Display.height(), M5.Display.touch() ? "vorhanden" : "FEHLT", M5.Display.getRotation());
    LOG_INFO("BEREIT: h=MainScreen, a=Radio, k=Konfiguration, d=SD, r=Sender starten, n/p=Sender, s=Stopp, m=stumm, v=Visualizer, c=Screenshot, x=Abbruch, ?=Status. Senderwahl startet die Wiedergabe.");
}

/** @brief Einziger Besitzer von Touch/Rendern, blockierende Dienste laufen getrennt. */
void loop()
{
    if (!s_ready)
    {
        delay(20);
        return;
    }
    const uint32_t now = millis();
    M5.update();
    // Eine Adapterplatine hängt an der Bus-5-V oder mit einem Pico am Programmieradapter an dessen Versorgung.
    s_amSender.service(now, s_busPower || s_btSender.routed());
    const auto touch = M5.Touch.getDetail();
    // Solange ein Web-Screenshot überträgt, ruhen Zeichnen und Bedienung, die Anzeige steht still (in RetroRadio per setBlockGFX). Audio, Dienste und Webaufträge laufen weiter. Ein Kontakt von vor der Sperre wird abgebrochen, jeder Kontakt während der Sperre bis zum Loslassen übergangen.
    const bool gfxBlocked = s_web.shotBusy();
    if (s_touchSuppressed)
    {
        if (!touch.isPressed())
            s_touchSuppressed = false;
    }
    else if (gfxBlocked)
    {
        if (touch.isPressed() || touch.wasReleased())
        {
            if (!touch.wasPressed())
                handleTouch(SettingsUi::TouchPhase::Cancel, touch.x, touch.y, now);
            s_touchSuppressed = touch.isPressed();
        }
    }
    else if (touch.wasPressed())
        handleTouch(SettingsUi::TouchPhase::Press, touch.x, touch.y, now);
    else if (touch.wasReleased())
        handleTouch(SettingsUi::TouchPhase::Release, touch.x, touch.y, now);
    else if (touch.isPressed())
        handleTouch(SettingsUi::TouchPhase::Move, touch.x, touch.y, now);
    if (!touch.isPressed())
        s_timeWindow.observeTouch(false);
    updateUnits(now, gfxBlocked);
    processSettings();
    powerOffWhenReady();
    forwardBluetooth();
    processSdAction();
#if TAB5_USB_FERNSTEUERUNG
    handleUsb();
#endif
    processWeb();
    processFtp();
    updateSystemStatus(now);
    // Automatische Drehung nur ohne liegenden Finger, außerhalb von Schlaf.
    const uint8_t sensed = s_orientation.update(now);
    if (s_autoRotate && sensed && sensed != M5.Display.getRotation() && !touch.isPressed() && !s_timeWindow.sleeping())
        setDisplayRotation(sensed, now);
    updateBluetoothOutput();
    glideKnob(now);
    updateHeadphone(now);
    applyCodecLevel();
    updatePlayback(now);
    M5.Display.startWrite();
    if (gfxBlocked)
        g_audioManager.consumeAudioData();
    else if (s_access.active() || s_timeWindow.sleeping())
    {
        if (!s_timeWindow.sleeping())
            s_access.update(now);
        g_audioManager.consumeAudioData();
    }
    else if (s_screen == Screen::Home)
    {
        s_home.update();
        g_audioManager.consumeAudioData();
    }
    else if (s_screen == Screen::Settings)
    {
        s_settings.update(now);
        g_audioManager.consumeAudioData();
    }
    else if (s_screen == Screen::Radio)
    {
        s_radio.update(now, g_audioManager);
        radioAction(s_radio.takeRequest());
    }
    else
        s_sd.update(now, g_audioManager);
    M5.Display.endWrite();
    rememberRadioState();
#if TAB5_USB_FERNSTEUERUNG
    if (s_captureRequested)
    {
        s_captureRequested = false;
        if (s_web.shotBusy())
            Serial.println("\nSS1 ERROR BUSY");
        else
        {
            M5.Display.waitDMA();
            s_screenshot.capture(M5.Display);
        }
    }
    const bool sendingShot = s_screenshot.active();
    s_screenshot.poll();
    if (sendingShot)
        Logger::usbOutputWritten();
#endif
    delay(2);
}
