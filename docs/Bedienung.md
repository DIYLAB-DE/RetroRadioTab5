# RetroRadioTab5 bedienen

[RetroRadioTab5](../README.md) > [Dokumentation](../README.md#dokumentation) > RetroRadioTab5 bedienen

Nach der [Erstinstallation](RetroRadioTab5-Ersteinrichtung.md) zeigt das Hauptmenü links eine große runde Uhr mit Datum. Im Zifferblatt stehen WLAN-Name, IP-Adresse und Empfangsbalken sowie die Marken **NTP** (Zeit über das Netz abgeglichen) und **DST** (Sommerzeit). Oben rechts öffnen drei Symbole von links nach rechts das Radio, den SD-Player und die Einstellungen. Ohne WLAN-Verbindung ist das Radiosymbol gesperrt.

[![Hauptmenü](bilder/bedienung/hauptmenue-klein.png)](bilder/bedienung/hauptmenue.png)

Das Haus unten rechts führt aus jeder Anwendung zurück ins Hauptmenü. In Radio und SD-Player beendet ein kurzer Tipp dabei sofort die Wiedergabe. Hältst Du das Haus dort mindestens 0,8 Sekunden gedrückt, öffnet sich stattdessen der Sleep-Timer.

Ein kurzer Tipp wählt eine Taste oder ein Feld. Listen lassen sich mit dem Finger verschieben. Ein längerer Druck oder Wischen hat nur an den jeweils beschriebenen Stellen eine Zusatzfunktion. Eingabedialoge besitzen eigene Bestätigungs- und Abbruchmöglichkeiten.

## Radio, SD-Player und Weboberfläche

- [Radio und Musik](Radio-und-Musik.md): Sender, Favoriten, Klang, alle acht Visualisierungen, vier magische Augen, Sleep-Timer, Dateiauswahl, Cover, Kassetten und Wiederholung.
- [Weboberfläche](Weboberfläche.md): Bedienung und Verwaltung im Browser, einschließlich Senderpflege, Sortieren der 70 Senderplätze, Farben, SD-Dateien und FTP.
- [Bluetooth-Sender](Bluetooth-Sender.md): Kopfhörer und Lautsprecher koppeln, optischer Ausgang und UKW-Modulator.

## Einstellungen

Das rechte Symbol mit den Schiebereglern öffnet die Einstellungen. Links wählst Du die Seite, rechts bearbeitest Du ihre Felder. Die Seiten sind in die Abschnitte **Verbindung** und **System** gegliedert. Längere Texte gibst Du über eine Bildschirmtastatur mit deutscher und englischer Belegung ein, Zahlen über die angezeigten Zahlentasten oder mit Minus und Plus.

Änderungen gelten erst mit **speichern** unten in der Fußzeile. Verlässt Du die Einstellungen mit offenen Änderungen über das Haus, fragt der Dialog **Ungespeicherte Änderungen** nach, ob Du speichern oder verwerfen möchtest. Persönliche Netzwerkangaben sind in den Beispielbildern absichtlich unscharf.

| Seite | Bedienung | Beispiel |
| --- | --- | --- |
| WLAN | Drei Profile einzeln aktivieren, Netze **scannen**, **passwort** eingeben, Verbindung **test**en, Profil **löschen** und den Netzwerknamen des Tab5 ändern. | [![WLAN](bilder/bedienung/einstellungen-wlan-klein.png)](bilder/bedienung/einstellungen-wlan.png) |
| Bluetooth | Kopfhörer und Lautsprecher über den optionalen [Bluetooth-Sender](Bluetooth-Sender.md#koppeln) **suchen**, verbinden, **test**en und **vergessen**. | [![Bluetooth](bilder/bedienung/einstellungen-bluetooth-klein.png)](bilder/bedienung/einstellungen-bluetooth.png) |
| UKW/AM | Den optionalen [UKW-Modulator](Bluetooth-Sender.md#ukw-modulator) und den [AM-Sender](Bluetooth-Sender.md#am-sender-für-mittelwelle) einer Erweiterungsplatine ein- und ausschalten, Frequenzen und Leistung wählen, einen festen RDS-Namen festlegen. | [![UKW/AM](bilder/bedienung/einstellungen-ukw-klein.png)](bilder/bedienung/einstellungen-ukw.png) |
| Zeit & Zeitserver | Zeitzone, Zeitserver und Sync-Intervall einstellen, bei Bedarf die Uhrzeit von Hand setzen. | [![Zeit](bilder/bedienung/einstellungen-zeit-klein.png)](bilder/bedienung/einstellungen-zeit.png) |
| Zeitfenster | Betriebszeiten für jeden Wochentag und jede volle Stunde festlegen. | [![Zeitfenster](bilder/bedienung/einstellungen-zeitfenster-klein.png)](bilder/bedienung/einstellungen-zeitfenster.png) |
| Allgemein | Deutsch oder Englisch auswählen und die serielle Protokollausgabe über USB ein- oder ausschalten. | [![Allgemein](bilder/bedienung/einstellungen-allgemein-klein.png)](bilder/bedienung/einstellungen-allgemein.png) |
| Sicherheit | PIN-Sperre für Radio und Weboberfläche ein- oder ausschalten und den vierstelligen Code ändern. | [![Sicherheit](bilder/bedienung/einstellungen-sicherheit-klein.png)](bilder/bedienung/einstellungen-sicherheit.png) |
| Klang | Eckfrequenzen von Tiefen, Mitten und Höhen, Basisbreite, Loudness und Lautsprecher einstellen. | [![Klang](bilder/bedienung/einstellungen-klang-klein.png)](bilder/bedienung/einstellungen-klang.png) |
| Anzeige | Bauform des magischen Auges sowie Zeigerträgheit und Bezugspegel der analogen VU-Meter wählen. | [![Anzeige](bilder/bedienung/einstellungen-anzeige-klein.png)](bilder/bedienung/einstellungen-anzeige.png) |
| Thema | Zwischen Retro, E-Paper und Individuell wählen, jede Zeile zeigt eine kleine Vorschau. | [![Thema](bilder/bedienung/einstellungen-thema-klein.png)](bilder/bedienung/einstellungen-thema.png) |
| Bildschirm | Helligkeit, automatische Drehung und feste Ausrichtung einstellen. | [![Bildschirm](bilder/bedienung/einstellungen-bildschirm-klein.png)](bilder/bedienung/einstellungen-bildschirm.png) |
| Info & Neustart | Netzwerk- und Geräteinformationen lesen, Neustart oder Zurücksetzen gezielt auslösen. | [![Informationen](bilder/bedienung/einstellungen-info-klein.png)](bilder/bedienung/einstellungen-info.png) |

### WLAN

Wähle ein Profil, tippe auf **scannen** und wähle Dein Netz in der Liste. Über **passwort** gibst Du das Passwort ein, **test** prüft die Verbindung und zeigt bei Erfolg IP-Adresse und Signalstärke. Aktiviere das Profil mit seinem Schalter und tippe auf **speichern**. Der anschließende Dialog bietet **neustart** an. Beim Start verbindet das Tab5 die aktivierten Profile der Reihe nach, bis eines erreichbar ist. Unterstützt werden Netze im 2,4-GHz-Band.

Unter **Netzwerkname** änderst Du den Namen, mit dem sich das Tab5 im Netzwerk meldet. Erlaubt sind 1 bis 32 Buchstaben, Ziffern und Bindestriche.

### Zeit und Zeitfenster

Auf der Seite **Zeit & Zeitserver** wählst Du Zeitzone, Zeitserver und das Sync-Intervall. Nach jeder neuen WLAN-Verbindung gleicht das Tab5 die Uhrzeit mit dem Zeitserver ab und schreibt sie in seine eingebaute Uhr. Ohne Netz läuft die Uhr dort weiter. **zeit setzen** stellt die Uhr von Hand, der nächste Abgleich mit dem Zeitserver kann sie wieder ändern. In der Zeile **Sekundenzeiger** wählst Du, wie der rote Zeiger der Uhr im Hauptmenü läuft: schleichend in einer gleichmäßigen Bewegung oder in Sekundenschritten. Ein Tipp auf die Zeile schaltet sofort um.

Die Seite **Zeitfenster** zeigt eine Wochenübersicht mit einem Kästchen je Wochentag und voller Stunde. Angehakt bleibt das Gerät in dieser Stunde aktiv. In einer leeren Stunde stoppt die Wiedergabe, das Tab5 wechselt ins Hauptmenü, sperrt sich bei eingeschalteter PIN-Sperre und schaltet die Beleuchtung aus. Eine Berührung weckt es bis zur nächsten vollen Stunde. Die Zeitfenster wirken nur bei gültiger Uhrzeit.

### Allgemein

Unter **Sprache** wählst Du Deutsch oder English. Die neue Sprache gilt nach dem Speichern und einem Neustart, den der Dialog **Sprache ändern** anbietet.

Unter **Serielle Logs** schaltet **Ausgabe über USB** die Diagnosemeldungen für den seriellen Monitor ein oder aus. Die Änderung wirkt sofort, wird automatisch gespeichert und bleibt nach einem Neustart erhalten. Ab Werk und nach dem Zurücksetzen auf Werkseinstellungen ist die Ausgabe ausgeschaltet.

### Klang

Die Seite **Klang** legt fest, wie die Regler in Radio und SD-Player wirken. **Tiefen**, **Mitten** und **Höhen** wählen die Eckfrequenzen der drei Klangregler. **Basisbreite** verbreitert oder verengt das Stereobild, **Loudness** hebt bei geringer Lautstärke Tiefen und Höhen an. Die Werte wirken sofort als Vorschau, **speichern** übernimmt sie, beim Verwerfen gilt wieder der gespeicherte Stand. Lautstärke, Balance und die Pegel der drei Klangregler selbst stellst Du direkt im [Radio](Radio-und-Musik.md#internetradio) ein.

Der eingebaute Lautsprecher ist mono, die Basisbreite ist deshalb nur über die Kopfhörerbuchse zu hören. Steckt ein Kopfhörer, schweigt der Lautsprecher. **Lautsprecher** **Aus** schaltet nur den eingebauten Lautsprecher ab. Die Kopfhörerbuchse und der Bluetooth-Sender mit Bluetooth-Gerät, optischem Ausgang und UKW-Modulator spielen weiter, und zwar in Stereo. Optischer Ausgang und UKW-Modulator bekommen immer den vollen Pegel, auch wenn der Lautsprecher mitspielt: Der Lautstärkeknopf regelt nur Lautsprecher, Kopfhörerbuchse und Bluetooth-Gerät, laut und leise stellst Du sonst am Empfänger oder am Radio ein. Eine Übersicht aller Fälle steht in der Anleitung zum Bluetooth-Sender unter [Welcher Ausgang wie laut spielt](Bluetooth-Sender.md#welcher-ausgang-wie-laut-spielt). Allen Ton schaltet ein Tipp in die Mitte des Lautstärkeknopfs stumm.

### Anzeige, Thema und Bildschirm

Auf der Seite **Anzeige** wählst Du die Bauform des magischen Auges: **EM11**, **EM34**, **EM80** oder **EM84**. Ein langer Druck auf das Auge in der Radioskala schaltet ebenfalls um. Für die analogen VU-Meter stellst Du die **Zeigerträgheit** und den **Bezugspegel** ein, bei dem der Zeiger 0 VU erreicht.

Die Seite **Thema** bietet **Retro**, **E-Paper** und **Individuell**. Jede Zeile zeigt eine kleine Vorschau aus den Farben ihres Themas, **aktiv** markiert das laufende. Nach dem Speichern fragt der Dialog **Thema ändern** nach einem Neustart, denn das neue Thema gilt erst danach. Die Farben von **Individuell** stellst Du in der [Weboberfläche](Weboberfläche.md#thema-und-farben) ein.

| Thema | Hauptmenü | Radio | SD-Player |
| --- | --- | --- | --- |
| Retro | [![Retro, Hauptmenü](bilder/bedienung/hauptmenue-klein.png)](bilder/bedienung/hauptmenue.png) | [![Retro, Radio](bilder/bedienung/radio-uebersicht-klein.png)](bilder/bedienung/radio-uebersicht.png) | [![Retro, SD-Player](bilder/bedienung/sdplayer-uebersicht-klein.png)](bilder/bedienung/sdplayer-uebersicht.png) |
| E-Paper | [![E-Paper, Hauptmenü](bilder/bedienung/hauptmenue-epaper-klein.png)](bilder/bedienung/hauptmenue-epaper.png) | [![E-Paper, Radio](bilder/bedienung/radio-uebersicht-epaper-klein.png)](bilder/bedienung/radio-uebersicht-epaper.png) | [![E-Paper, SD-Player](bilder/bedienung/sdplayer-uebersicht-epaper-klein.png)](bilder/bedienung/sdplayer-uebersicht-epaper.png) |
| Individuell | [![Individuell, Hauptmenü](bilder/bedienung/hauptmenue-individuell-klein.png)](bilder/bedienung/hauptmenue-individuell.png) | [![Individuell, Radio](bilder/bedienung/radio-uebersicht-individuell-klein.png)](bilder/bedienung/radio-uebersicht-individuell.png) | [![Individuell, SD-Player](bilder/bedienung/sdplayer-uebersicht-individuell-klein.png)](bilder/bedienung/sdplayer-uebersicht-individuell.png) |

| Themenwahl in E-Paper | Themenwahl in Individuell |
| --- | --- |
| [![Seite Thema in E-Paper](bilder/bedienung/einstellungen-thema-epaper-klein.png)](bilder/bedienung/einstellungen-thema-epaper.png) | [![Seite Thema in Individuell](bilder/bedienung/einstellungen-thema-individuell-klein.png)](bilder/bedienung/einstellungen-thema-individuell.png) |

Auf der Seite **Bildschirm** stellst Du das **Hintergrundlicht** in Zehnerschritten von 10 bis 100 Prozent ein. Ab Werk sind es 40 Prozent. Unter **Ausrichtung** dreht **Automatik** **ein** Bild und Bedienung nach der Lage des Tab5. Eine feste Wahl, **normal** oder **180° gedreht**, schaltet die Automatik aus. Beides wirkt sofort als Vorschau, **speichern** behält die Werte.

### Info & Neustart

Die Seite **Info & Neustart** zeigt unter **Netzwerk** WLAN-Name, Netzwerkname, IP-Adresse, Gateway, Signal, MAC-Adresse, Kanal, Zeitserver und den letzten Abgleich. Unter **System** stehen Prozessor, Speicher, Firmwaregröße, freier Arbeitsspeicher und die Chiptemperatur. Die **Version** ist die Nummer des installierten Release. Ganz unten nennt **I2C** in zwei Zeilen die erkannten Bausteine: oben die eingebauten des Tab5, darunter die Geräte an **Port A**.

**neustart** startet das Tab5 nach einer Rückfrage neu. **zurücksetzen** stellt nach einer Rückfrage die Werkseinstellungen her: Alle WLAN-Profile, die PIN und die Einstellungen gehen dabei verloren, ebenso die gesicherten Radiowerte (Lautstärke, Klangregler, Senderwahl und Visualisierung), die eigenen Farben des Themas Individuell und das FTP-Passwort. Die Senderliste bleibt erhalten. Es ist kein normaler Schritt bei einem Firmware-Update.

## Bedieneinheiten an Port A

Am roten Grove-Anschluss **Port A** bedienst Du Radio und SD-Player auch mit Knöpfen und Buttons: mit dem **M5Stack 8Encoder** (zwei seiner Drehknöpfe) und dem **M5Stack ByteButton** (acht Buttons mit LEDs). Beide hängen am selben Anschluss, über einen Grove-Hub oder hintereinander gesteckt, und jede Einheit arbeitet auch allein. Einzustellen ist nichts: Das Tab5 erkennt die Einheiten beim Start und auch dann, wenn Du sie später ansteckst. Auf der Seite **Info & Neustart** stehen sie unter **I2C** hinter „Port A“ mit den Adressen 0x41 und 0x47. Ohne Einheit verhält sich das Tab5 wie bisher, der Touch bleibt immer bedienbar.

[![Tab5 mit ByteButton und 8Encoder an Port A](bilder/gerät/tab5-bedieneinheiten-klein.jpg)](bilder/gerät/tab5-bedieneinheiten.jpg)

| Element | Im Radio | Im SD-Player |
| --- | --- | --- |
| Knopf 1 drehen | Lautstärke | Lautstärke |
| Knopf 1 drücken | Stumm an und aus | Stumm an und aus |
| Knopf 2 drehen | Sender vor und zurück, im Favoritendialog die Markierung | Markierung in der Playlist, im Dateidialog durch die Zeilen |
| Knopf 2 drücken | Favoriten öffnen, den markierten Favoriten wählen | markierten Titel starten, im Dateidialog Ordner öffnen oder Datei wählen |
| T1 kurz | Schlaf | Schlaf |
| T1 halten | Sleep-Timer öffnen | Sleep-Timer öffnen |
| T2 kurz | zum SD-Player | zum Radio |
| T2 halten | Hauptmenü | Hauptmenü |
| T3 bis T8 | Favorit 1 bis 6 | voriger Titel, Start und Pause, Stopp, nächster Titel, Dateidialog öffnen oder Auswahl übernehmen, Dateidialog schließen |

- **Dateidialog:** Ein kurzer Druck auf Knopf 2 öffnet einen Ordner oder wählt eine Datei an und ab. Hältst Du den Knopf knapp eine Sekunde, wählst Du auch einen ganzen Ordner. **T7** übernimmt die Auswahl in die Playlist, **T8** schließt den Dialog ohne Übernahme.
- **Sleep-Timer:** Im offenen Sleep-Timer sind **T3** bis **T7** die Zeiten 5, 15, 25, 45 und 60 Minuten, **T2** ist das Haus, **T8** bricht ab und stoppt einen laufenden Countdown.
- **Hauptmenü:** **T2** öffnet das Radio, **T3** bis **T8** öffnen es gleich mit dem Favoriten. Die Drehknöpfe wirken nur in Radio und SD-Player.
- **Einstellungen und PIN-Sperre:** Dort wirkt nur **T1**, bedient wird mit dem Finger.
- **Schlaf:** **T1** schaltet Ton und Beleuchtung ab, das Tab5 läuft dabei weiter. Ein weiterer Druck auf **T1** oder eine Berührung weckt es, danach siehst Du das Hauptmenü. Im Schlaf leuchtet **T1** rot, sonst grün. Nach Ablauf des Sleep-Timers und bei leerem Akku schaltet sich das Tab5 ganz aus, dann sind auch die Einheiten dunkel und nur die Ein-/Aus-Taste schaltet wieder ein.

Die LEDs zeigen, was gerade geht: Im Radio leuchtet der gewählte Favorit heller, im SD-Player zeigen **T4** und **T5** Wiedergabe, Pause und Stopp. Bei Stummschaltung pulst Knopf 1 rot.

## Ein- und Ausschalten

Die Ein-/Aus-Taste an der Seite des Tab5 hat drei Funktionen:

| Drücken | Wirkung |
|---|---|
| einmal kurz | Das ausgeschaltete Tab5 schaltet ein. |
| zweimal kurz hintereinander | Das laufende Tab5 schaltet aus. |
| gedrückt halten, bis die grüne LED blinkt | Das Tab5 wechselt in den Download-Modus und wartet auf eine neue Firmware. Ausgeschaltet ist es damit nicht. |

Im Download-Modus bleibt das Display dunkel, das Tab5 sieht ausgeschaltet aus. Es läuft aber weiter und verbraucht Strom, bis ein angeschlossener Akku leer ist. Zurück geht es, indem Du das Tab5 aus- und wieder einschaltest.

Nach Ablauf des [Sleep-Timers](Radio-und-Musik.md#favoriten-und-sleep-timer) und bei leerem [Akku](#akkuanzeige) schaltet sich das Tab5 selbst aus, wie nach zweimal Drücken. In einer leeren Stunde der [Zeitfenster](#zeit-und-zeitfenster) ist es dagegen nicht aus: Es schaltet nur Ton und Beleuchtung ab und wartet auf eine Berührung. Im Akkubetrieb verbraucht es dabei weiter Strom. Brauchst Du das Tab5 länger nicht, schalte es mit der Taste aus.

## Akkuanzeige

Ist am Tab5 ein Akku angeschlossen, zeigt jede Ansicht ein Akkusymbol mit fünf Segmenten, jedes steht für rund 20 % Ladung. Ab drei Segmenten leuchten sie grün, bei zwei gelb, bei einem rot. Unter 10 % blinkt das rote Segment. Ein Blitz im Symbol bedeutet, dass das Tab5 Strom über USB bekommt. Im Hauptmenü und auf dem Sperrbildschirm steht neben dem Symbol die Prozentzahl, in den Einstellungen darüber. Ohne Akku erscheint kein Symbol.

Ist der Akku leer, schaltet sich das Tab5 selbst aus, damit es ihn nicht weiter entlädt. Vorher blinkt eine Weile das rote Segment. Stecke dann das USB-Netzteil an und schalte das Tab5 mit der [Ein-/Aus-Taste](#ein--und-ausschalten) wieder ein. Ohne Netzteil schaltet es sich nach knapp einer Minute erneut aus.

Das Tab5 hat keinen Baustein, der den Füllstand des Akkus misst. Es kennt nur Spannung und Strom. Im Akkubetrieb schätzt es den Füllstand aus der Spannung. Beim Laden zählt es mit, wie viel Strom in den Akku fließt. Die Zahl steigt dabei nur so schnell, wie der Akku wirklich lädt, und zeigt höchstens 95 %. Die 100 % erscheinen erst, wenn der Akku voll ist.

Damit diese Rechnung stimmt, muss das Tab5 wissen, wie groß Dein Akku ist. Ab Werk rechnet es mit 2000 mAh. Die wirkliche Größe lernt es von selbst bei einer vollen Ladung. Bis dahin kann die Zahl am Ende der Ladung noch einen Sprung auf 100 % machen oder länger bei 95 % stehen.

**Anzeige genau machen (einmalig, etwa drei Stunden)**

1. Lass das Tab5 im Akkubetrieb laufen, bis das rote Segment blinkt.
2. Stecke das USB-Netzteil an und lass das Tab5 eingeschaltet. Ausgeschaltet kann es nicht mitzählen.
3. Lade in einem Zug, bis die Anzeige 100 % zeigt.

Danach steht unter Einstellungen -> **Info & Neustart** in der Zeile **Akku** die gemessene Größe mit dem Zusatz **gelernt** statt **Vorgabe**. Ab jetzt darfst Du laden, wann und wie lange Du willst. Wiederholen musst Du die drei Schritte nur mit einem anderen Akku oder wenn die Zahl nach langer Zeit nicht mehr passt.

## Sperren und Entsperren

Ab Werk ist die **PIN-Sperre** eingeschaltet, die Start-PIN lautet **`0000`**. Ist sie eingeschaltet, sperrt sich das Tab5 nach jedem Start, beim Aufwecken aus einem Zeitfenster und mit einer Geste im Hauptmenü: Wische an einer der beiden linken Ecken diagonal in die Ecke hinein oder aus ihr heraus. Auf dem Sperrbildschirm blendet ein Tipp das Tastenfeld ein. Gib die vier Ziffern ein und bestätige mit **ok**, **c** löscht die Eingabe.

| Gesperrt | Code eingeben |
| --- | --- |
| [![Sperrbildschirm](bilder/bedienung/geraet-sperrbildschirm-klein.png)](bilder/bedienung/geraet-sperrbildschirm.png) | [![Sperrcode](bilder/bedienung/geraet-sperrcode-klein.png)](bilder/bedienung/geraet-sperrcode.png) |

Unter **Einstellungen -> Sicherheit** kannst Du die PIN ändern oder die Sperre ausschalten:

- **PIN ändern:** Tippe vier Ziffern für die neue PIN, wiederhole sie und bestätige mit **speichern**. Der Dialog **PIN geändert** meldet den Erfolg.
- **Sperre ausschalten:** Tippe auf den Schalter **PIN-Sperre** und gib einmal Deine aktuelle PIN ein. Eine falsche PIN lässt die Sperre an. Ohne Sperre öffnen Start und Aufwecken direkt das Hauptmenü, die Ecken-Geste sperrt nicht, und die Weboberfläche öffnet sich ohne PIN.
- **Sperre einschalten:** Ein Tipp auf den Schalter genügt, es gilt wieder Deine bisherige PIN.

Der Schalter wirkt sofort ohne **speichern** und gilt gemeinsam für das Display und die [Weboberfläche](Weboberfläche.md). Wie Du die Weboberfläche im Netzwerk schützt, steht unter [Netzwerkzugriff](Weboberfläche.md#netzwerkzugriff).

Bei unerwartetem Verhalten hilft die [Fehlerhilfe](Fehlerhilfe.md). Installation und Updates stehen in der [Erstinstallation](RetroRadioTab5-Ersteinrichtung.md).

[RetroRadioTab5](../README.md) > [Dokumentation](../README.md#dokumentation) > RetroRadioTab5 bedienen
