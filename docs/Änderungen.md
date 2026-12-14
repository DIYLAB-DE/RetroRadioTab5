# Änderungen

[RetroRadioTab5](../README.md) > [Dokumentation](../README.md#dokumentation) > Änderungen

Hier steht, was sich von Version zu Version ändert, die neueste Version steht oben. Jede Version erscheint als [Release auf GitHub](https://github.com/DIYLAB-DE/RetroRadioTab5/releases) mit eigener Nummer. Die Nummer zeigt das Tab5 unter Einstellungen -> Info & Neustart und die Weboberfläche im Abschnitt System. Sie ändert sich nur mit einem neuen Release, auch wenn Du die Firmware selbst baust.

## v26.12.14 vom 14.12.2026

Das fünfte reguläre Release, [v26.12.14 auf GitHub](https://github.com/DIYLAB-DE/RetroRadioTab5/releases/tag/v26.12.14). Der Bluetooth-Sender (Pico) braucht kein Update, seine Firmware bleibt bei 5.9.

### Neu

- Neu: Sendernamen und Titel in kyrillischer Schrift, etwa von russischen und ukrainischen Sendern, erscheinen lesbar statt als Kästchen. Das gilt im Radio für Infozeile, Senderskala und Favoriten, im SD-Player für Dateiauswahl, Titelliste, Kassettenetikett, Coverfeld, das Feld unter dem Cover und die Infozeile. Enthalten ist das kyrillische Grundalphabet, wie es etwa Russisch, Ukrainisch, Weißrussisch, Bulgarisch und Serbisch verwenden.
- Neu: Die Seite **Einstellungen -> Bluetooth** zeigt rechts oben den Firmwarestand des angeschlossenen Bluetooth-Senders, etwa **Bluetooth-Sender v5.9**. So ist nach einem Update auf einen Blick zu sehen, ob der Pico schon neu geflasht ist. Ohne Sender bleibt die Stelle leer ([Bluetooth-Sender](Bluetooth-Sender.md)).
- Neu: Mit eingeschalteten seriellen Logs (**Einstellungen -> Allgemein -> Serielle Logs**) steht im Log, wenn ein Sender zu langsam liefert (`Radio Stream: slow stream`) oder die Verbindung abreißt und das Radio neu verbindet (`Radio Stream: Stream lost`). Das hilft bei der Fehlersuche, wenn ein Sender hängt. Alle anderen Meldungen der Audiobibliothek bleiben wie bisher ohne Ausgabe.
- Neu: Zeigt Chrome aus Flatpak unter Linux keinen Anschluss, nennt der Web-Flasher unter „Wenn etwas nicht klappt“ den Startbefehl mit dem fehlenden Leserecht. Die Erstinstallation beschreibt das in einem eigenen Abschnitt ([Chrome aus Flatpak zeigt keinen Anschluss](RetroRadioTab5-Ersteinrichtung.md#chrome-aus-flatpak-zeigt-keinen-anschluss)), die [Fehlerhilfe](Fehlerhilfe.md) verweist darauf.

### Geändert

- Geändert: Die mitgelieferte Senderliste ist aktualisiert. JazzRadio 106.8 und Flux 90s sind wieder erreichbar, auf dem Platz Flux BoomFM spielt jetzt BoomFM Classics. Flux 2000er und Indie Disco ersetzen Rasta Radio und Berlin Bohème, die es beim Sender nicht mehr gibt. Flux 2000er steht direkt hinter Flux 90s, die Kanäle von Flux Klubradio bis Yoga Sounds rücken um einen Platz nach hinten. Hast Du die Senderliste schon einmal geändert oder zurückgesetzt, bleibt sie beim Update unverändert. Die neue bekommst Du dann mit **Reset** bei der Senderliste in der Weboberfläche. Das überschreibt Deine eigene Liste, sichere sie vorher mit **Sichern**. Einzelne Adressen kannst Du dort auch über **Bearbeiten** von Hand eintragen. Sonst gilt die neue Liste sofort nach dem Update.
- Geändert: **zurücksetzen** unter **Einstellungen -> Info & Neustart** und **Werkseinstellungen** in der Weboberfläche löschen jetzt auch die gemerkten Radiowerte, also Lautstärke, Klangregler, Balance, Senderwahl und Visualisierung. Nach dem Neustart spielt das Radio leise mit Lautstärke 10 auf dem ersten Favoriten. Ebenso gelöscht werden die eigenen Farben des Themas Individuell und das FTP-Passwort, beim nächsten Einschalten von FTP entsteht ein neues. Die Senderliste und die gelernten Akkuwerte bleiben erhalten.
- Geändert: Das Formatkästchen **WAV** in der Wiedergabe des SD-Players und in der Codec-Anzeige des Radios ist jetzt korallenrot, ein helles Rot, statt orange. Das Orange war auf dem Display kaum von Gelb zu unterscheiden. Im Thema Individuell ist es rot, im Thema E-Paper bleibt es grau.
- Geändert: In der Dateiauswahl des SD-Players steht die Endung von WAV-Dateien in der Spalte **Typ** in derselben Farbe. MP3 und FLAC behalten ihre Farben, die übrigen Formate stehen weiter in der normalen Schriftfarbe. Groß- und Kleinschreibung der Endung spielen keine Rolle.
- Geändert: RetroRadioTab5 verwendet die Audio-Bibliothek [audio-lite](https://github.com/DIYLAB-DE/audio-lite) in Version 0.5.0 statt 0.4.1. PlatformIO lädt die neue Version beim nächsten Build von selbst.
- Geändert: Die Anleitung zum Bluetooth-Sender nennt jetzt, dass ein eigener DAC am Mastertakt auch den Bittakt von Kontakt 2 braucht. Das Tab5 sendet 32-Bit-Worte, ein DAC, der sich den Bittakt selbst aus dem Mastertakt bildet, klingt damit verzerrt. Der Mastertakt ist an einer Erweiterungsplatine mit einem CS4344 geprüft ([Verdrahtung](Bluetooth-Sender.md#verdrahtung)).
- Geändert: Vorleseprogramme sagen beim Fortschrittsbalken des Web-Flashers den Statustext an.

### Behoben

- Behoben: Der SD-Player spielt jetzt auch WAV-Dateien, die gängige Programme mit 24 Bit oder hoher Abtastrate schreiben, etwa mit 96 kHz und 24 Bit. Bisher spielten viele dieser Dateien nicht.
- Behoben: Im Goniometer liegen das gestrichelte Achsenkreuz, die Beschriftungen **M** und **0** und die Nullmarke unter der Anzeige jetzt genau in der Mitte, auf der Linie, die ein Monosignal zeichnet. Bisher lagen sie etwas links daneben.
- Behoben: Im SD-Player stehen die beiden Zeilen im Feld unter dem Cover (Album und Titelnummer, ohne Wiedergabe der freie Platz auf der Karte) jetzt mittig, bisher saßen sie zu tief. Die Schrift in den Kästchen für Format und Bitrate und in der Formatanzeige links in der Infozeile des Radios saß etwas zu hoch und steht jetzt ebenfalls mittig.
- Behoben: Hat ein Titel im SD-Player kein Cover, stehen oben links im Coverfeld die Anfangsbuchstaben seines Namens. Bei kyrillischen Namen stand dort ein rotes „?“, „Dvořák - Largo“ ergab „DKL“ und „Ärger im Paradies“ „RIP“. Jetzt entfallen die Anfangsbuchstaben bei Namen mit kyrillischen oder anderen nicht darstellbaren Anfangsbuchstaben, das Feld zeigt dann Note und Titel. Ä, Ö und Ü zählen als A, O und U, „Ärger im Paradies“ ergibt „AIP“, „Dvořák - Largo“ „DL“.
- Behoben: Nach **Neu starten**, **Speichern & neu starten** und dem Speichern eines Themas lädt die Weboberfläche erst neu, wenn das Tab5 wieder erreichbar ist, meist nach 10 bis 20 s. Bisher lud sie fest nach 3 s und zeigte oft eine Fehlerseite, weil das Tab5 noch startete. Das klappt auch mit eingeschalteter PIN-Sperre. Ist das Tab5 nach gut einer Minute noch nicht da, etwa nach einem geänderten Netzwerknamen, lädt die Seite trotzdem neu.
- Behoben: Der runde Button „nach oben“ unten rechts in der Weboberfläche verdeckt am Seitenende nicht mehr den Link in der Fußzeile.
- Behoben: Der Web-Flasher sperrt jetzt auch Android-Tablets, die sich als „nicht mobil“ melden. Wie auf Smartphones ist der Ablauf dort nicht geprüft, **Verbinden** bleibt gesperrt.

## v26.12.8 vom 08.12.2026

Das vierte reguläre Release, [v26.12.8 auf GitHub](https://github.com/DIYLAB-DE/RetroRadioTab5/releases/tag/v26.12.8). **Wer den Bluetooth-Sender nutzt, flasht den Pico mit der Firmware 5.9** ([Pico flashen](Bluetooth-Sender.md#pico-flashen)). Die Korrekturen am Bluetooth-Sender und am Radiotext stecken in seiner Firmware, Web-Flasher und Upload des Tab5 übertragen sie nicht.

### Neu

- Neu: Der SD-Player hat links neben dem Ordnersymbol einen Shuffle-Button. Ein Tipp spielt ohne vorherige Auswahl zufällige Titel von der ganzen Karte. Der Player würfelt sich dafür Ordner für Ordner bis zu einem Titel durch und hängt ihn an die Playlist, der nächste liegt schon bereit. Lässt sich ein Titel nicht abspielen, geht es mit dem nächsten weiter. Ein zweiter Tipp, **Stop**, der **Papierkorb** oder das Verlassen des Players beenden die Zufallswiedergabe ([Zufallswiedergabe](Radio-und-Musik.md#zufallswiedergabe)).
- Neu: Der SD-Player spielt jetzt WAV-Dateien, auch mit 96 kHz. Der Dateidialog zeigt sie, die Formatmarke WAV ist orange, und die Bitrate steht ungerundet daneben.
- Neu: Auf der Seite **Einstellungen -> UKW/AM** gibst Du nach einem Tipp auf das Feld mit dem Stift einen festen RDS-Namen mit bis zu acht Zeichen ein. Radios zeigen ihn statt des gekürzten Sendernamens, auch beim SD-Player. Bleibt das Feld leer, gilt wie bisher der Name der Radiostation ([UKW-Modulator](Bluetooth-Sender.md#ukw-modulator)).

### Geändert

- Geändert: Auf der Seite **Einstellungen -> UKW/AM** stehen Chip und RDS-Fähigkeit jetzt rechts neben **UKW-Sender**. Der Hinweis auf die gesetzlichen Bestimmungen steht nicht mehr auf der Seite, sondern in der Anleitung.
- Geändert: RetroRadioTab5 verwendet die Audio-Bibliothek [audio-lite](https://github.com/DIYLAB-DE/audio-lite) in Version 0.4.1 statt 0.2.0. PlatformIO lädt die neue Version beim nächsten Build von selbst. Die Tontakte kommen jetzt aus dem Audio-Takterzeuger (APLL) des Tab5 und werden ganzzahlig geteilt. Im SD-Player liest ein eigener Task die Datei in großen Blöcken, und das Beenden einer pausierten Wiedergabe schließt die Datei wieder.

### Behoben

- Behoben: Nach einem Senderwechsel bleiben am UKW-Radio keine Reste des alten Radiotexts mehr stehen. Sendet ein Sender keinen Titel, verschwindet der Titel des vorigen Senders. Dafür braucht es die Pico-Firmware 5.9.
- Behoben: Der UKW-Sender schaltet sich nach rund 25 Tagen Dauerbetrieb nicht mehr von selbst stumm (Pico-Firmware 5.9).
- Behoben: Der Bluetooth-Sender verbindet sich nur noch mit dem gewählten Gerät und nach dem Trennen nicht mehr verspätet (Pico-Firmware 5.9).
- Behoben: Die Uhrzeit im RDS fällt nach einer kurzen Störung nicht mehr für eine Minute aus (Pico-Firmware 5.9).
- Behoben: Bei ungewöhnlichen Abtastraten meldet der optische Ausgang dem Empfänger „nicht angegeben“ statt 88,2 kHz (Pico-Firmware 5.9).
- Behoben: Der Mastertakt an Kontakt 9 (G19) hat jetzt eine gleichmäßige Periode. Bisher sprang sie zwischen 75 und 100 ns, und ein DAC an diesem Takt klang verzerrt.

## v26.12.1 vom 01.12.2026

Das dritte reguläre Release, [v26.12.1 auf GitHub](https://github.com/DIYLAB-DE/RetroRadioTab5/releases/tag/v26.12.1). Der Bluetooth-Sender (Pico) braucht kein Update, seine Firmware bleibt bei 5.7.

### Neu

- Neu: Am roten Grove-Anschluss Port A bedienst Du Radio und SD-Player jetzt auch mit Knöpfen und Buttons, mit dem M5Stack 8Encoder und dem M5Stack ByteButton. Zwei Drehknöpfe stellen Lautstärke und Stumm, wechseln den Sender und bewegen eine Markierung durch Favoriten, Playlist und Dateidialog. Acht Buttons wählen die Favoriten, steuern die Wiedergabe im SD-Player, wechseln zwischen Radio, SD-Player und Hauptmenü, öffnen den Sleep-Timer und legen das Tab5 schlafen. Ihre LEDs zeigen den Zustand. Einzustellen ist nichts: Das Tab5 erkennt die Einheiten beim Start und auch nach dem Anstecken, jede arbeitet auch allein. Die Seite **Info & Neustart** nennt sie unter **I2C** in der Zeile für **Port A**. Ohne Einheit verhält sich das Tab5 wie bisher, der Touch bleibt immer bedienbar ([Bedieneinheiten an Port A](Bedienung.md#bedieneinheiten-an-port-a)).
- Neu: Für eigene Erweiterungsplatinen stellt das Tab5 jetzt auch einen AM-Sender für Mittelwelle ein, gedacht für alte Radios ohne UKW. Den Träger erzeugt auf der Platine ein DDS-Chip AD9838 mit 16 MHz Takt. Das Tab5 stellt ihn über drei Kontakte am M5-Bus ein: FSYNC an Kontakt 8 (G45), SCLK an Kontakt 10 (G52) und SDATA an Kontakt 22 (G48). Die Frequenz wählst Du von 531 bis 1602 kHz im 9-kHz-Raster oder gibst sie über die Ziffern ein. Der Chip antwortet nicht, das Tab5 erkennt ihn deshalb nicht: Ob er da ist, sagt allein der Schalter. Solange der AM-Sender nie eingeschaltet war, bleiben die drei Kontakte unberührt. An einem Chip ist der AM-Sender noch nicht geprüft ([AM-Sender für Mittelwelle](Bluetooth-Sender.md#am-sender-für-mittelwelle)).
- Neu: Für eigene Erweiterungsplatinen gibt das Tab5 am M5-Bus jetzt auch den Mastertakt des Tonstroms aus, an Kontakt 9 (G19) mit dem 256-Fachen der Abtastrate. Damit lässt sich dort ein DAC anschließen, der einen Mastertakt braucht. Der Takt liegt wie die drei I2S-Leitungen nur an, solange das Tab5 den Bluetooth-Sender erkannt hat. An einem DAC ist er noch nicht geprüft ([Verdrahtung](Bluetooth-Sender.md#verdrahtung)).

### Geändert

- Geändert: Ändert sich die Lautstärke, ohne dass ein Finger am Lautstärkeknopf liegt, etwa über einen Bluetooth-Kopfhörer, die Weboberfläche oder eine Bedieneinheit, läuft die Markierung des Knopfs in Radio und SD-Player jetzt weich zur neuen Stellung. Bisher sprang sie mit jeder Stufe um ein Zehntel des Kreises. Die Lautstärke selbst gilt weiter sofort, nach großen Sprüngen und beim Stummschalten steht die Markierung wie bisher gleich am Ziel.
- Geändert: Die Seite **Einstellungen -> UKW** heißt jetzt **UKW/AM** und zeigt beide Sender untereinander: oben den UKW-Sender mit Frequenz und Leistung, unten den AM-Sender mit Schalter und Frequenz. Der erkannte UKW-Chip steht als Zeile unter der Leistung. Die Hinweise zu Frequenz und Leistungsstufen sind entfallen.
- Geändert: Auf der Seite **Info & Neustart** steht **I2C** jetzt in zwei Zeilen: oben die eingebauten Bausteine des Tab5, darunter die Geräte an **Port A**. Mit mehreren Geräten an Port A reichte die eine Zeile nicht mehr. Dafür ist die Zeile **FTP** entfallen. Ob FTP eingeschaltet ist, zeigt weiter die Weboberfläche ([Info & Neustart](Bedienung.md#info--neustart)).
- Geändert: Die Buttons der Bildschirmtastatur sind größer beschriftet und damit am Tab5 leichter abzulesen. Größe und Anordnung der Buttons sind unverändert.

### Behoben

- Behoben: Auf der Bildschirmtastatur fehlten einige Zeichen, auf Deutsch das Anführungszeichen `"`, auf Englisch `/`, `?`, `#`, `|`, `<` und `>`. Ein WLAN-Passwort mit einem dieser Zeichen ließ sich am Gerät in der jeweiligen Sprache nicht eingeben. Jetzt erreichst Du in beiden Sprachen alle Zeichen: Das Anführungszeichen liegt auf Deutsch bei Umschalt und 2, `/` und `?` liegen auf Englisch am Ende der unteren Buchstabenzeile, die übrigen in der Zeichenebene.
- Behoben: Nach einer Übertragung, die länger als fünf Minuten dauerte, trennte das Tab5 die FTP-Verbindung sofort mit „421 Idle timeout“. Jetzt bleibt sie bestehen, die Frist von fünf Minuten zählt erst ab dem Ende der Übertragung.
- Behoben: Ein Ordner ließ sich über eine andere Groß- und Kleinschreibung in seinen eigenen Unterordner umbenennen, etwa `Music` nach `MUSIC/x`. Der Ordner samt Inhalt konnte danach unerreichbar sein. Das Tab5 lehnt das jetzt ab, per FTP und im Datei-Manager des Webportals. Bei Umlauten in anderer Groß- und Kleinschreibung greift die Sperre noch nicht.
- Behoben: Im Goniometer blieb nach Pause, Stopp oder Senderwechsel ein roter Rest im rechten äußeren Quadrat stehen, wenn es kurz davor aufgeleuchtet hatte. Jetzt sind danach alle vier Quadrate vollständig dunkel.
- Behoben: Wer das Ausschalten der PIN-Sperre begonnen und die Einstellungen dann verlassen hatte, fand beim Zurückkehren den Hinweis und die schon getippten Ziffern noch vor. Jetzt endet eine angefangene Eingabe mit dem Verlassen der Einstellungen.
- Behoben: Der Systemstatus im Webportal zeigte immer „ESP32-P4 Rev. 1.0 / 360 MHz“. Jetzt stehen dort die Revision und der Takt, die der Chip selbst meldet.
- Behoben: Nach dem Ausschalten der PIN-Sperre im Webportal scheiterten „Speichern & neu starten“ und „Werkseinstellungen“ mit einer Fehlermeldung, bis die Seite neu geladen wurde. Jetzt geht beides sofort.
- Behoben: „Zeit setzen“ im Webportal meldete „Ungültige Eingabe.“, wenn die gewählte Uhrzeit auf Sekunde 0 stand. Jetzt wird auch eine solche Uhrzeit angenommen.
- Behoben: „Vorheriger Sender“ und „Nächster Sender“ im Webportal springen jetzt über leere Plätze der Senderliste zum nächsten belegten Sender, statt mit „Ungültige Eingabe.“ zu enden.
- Behoben: Ein leerer Netzwerkname beim Speichern im Webportal zeigt jetzt den Hinweis, welche Zeichen erlaubt sind, statt „Ungültige Eingabe.“.

## Nachtrag vom 29.11.2026 zu v26.11.29

Ohne neue Firmware, die Version bleibt v26.11.29. Wer sie schon aufgespielt hat, muss nichts tun.

- **Verdrahtungsplan:** Der UKW-Modulator heißt im [Verdrahtungsplan](hardware/pläne/RetroRadioTab5-Verdrahtungsplan.pdf) jetzt „QN8006 oder QN8007“. Die Anschlüsse sind für alle vier Chips gleich.
- **Web-Flasher:** Am Tab5 ist er jetzt auch in Firefox geprüft. Bricht ein Upload mit PlatformIO ab, nachdem der Web-Flasher benutzt wurde, hilft es, den Tab mit dem Web-Flasher zu schließen ([Fehlerhilfe](Fehlerhilfe.md)).

## v26.11.29 vom 29.11.2026

Das zweite reguläre Release, [v26.11.29 auf GitHub](https://github.com/DIYLAB-DE/RetroRadioTab5/releases/tag/v26.11.29). Für die Neuerungen am UKW-Modulator braucht der Bluetooth-Sender (Pico) die Firmware 5.7 ([Pico flashen](Bluetooth-Sender.md#pico-flashen)).

### Neu

- Neu: Web-Flasher. Die fertige Firmware lässt sich unter [diylab-de.github.io/RetroRadioTab5](https://diylab-de.github.io/RetroRadioTab5/) direkt aus Chrome, Edge, Opera oder Firefox ab Version 160 aufspielen, zur Erstinstallation und für Updates, siehe [Schnellweg: der Web-Flasher](RetroRadioTab5-Ersteinrichtung.md#schnellweg-der-web-flasher). Bei der Erstinstallation sichert die Seite zuerst die Werksfirmware als Datei auf dem Rechner. Andere Browser, Smartphones und Tablets sperrt die Seite. Den Bluetooth-Sender überträgt sie nicht. Die Quelle der Seite liegt unter `webflasher/`.
- Neu: Das Tab5 sendet über den UKW-Modulator per RDS auch die Uhrzeit, samt Zeitzone und Sommerzeit. UKW-Radios mit Uhr stellen sie danach, oft erst nach ein paar Minuten. Gesendet wird nur, wenn die Uhr des Tab5 gestellt ist, über das Internet oder aus der eingebauten Uhr. Dafür muss der Bluetooth-Sender (Pico) neu geflasht werden ([UKW-Modulator](Bluetooth-Sender.md#ukw-modulator)).
- Neu: Der UKW-Sender arbeitet jetzt mit vier Modulator-Chips: QN8007 und QN8006 mit RDS, QN8007L und QN8006L ohne RDS. Der Bluetooth-Sender erkennt den Chip beim Start selbst, die Seite **UKW** zeigt im Feld **Modulator**, welcher Chip gefunden wurde und ob er RDS kann. Ein Chip ohne RDS sendet den Ton genauso, nur ohne Sendername, Titel und Uhrzeit. QN8006 und QN8006L sind nach Datenblatt eingebaut und noch an keinem Chip geprüft. Dafür muss der Bluetooth-Sender (Pico) neu geflasht werden ([Welche Chips gehen](Bluetooth-Sender.md#welche-chips-gehen)).
- Neu: Auf der Seite **Einstellungen -> UKW** läuft die Frequenz von selbst weiter, wenn Du **-** oder **+** festhältst: erst langsam, nach zwei Sekunden schnell. Ein kurzer Tipp bleibt ein einzelner Schritt von 0,1 MHz.
- Neu: Ist der Akku leer, schaltet sich das Tab5 jetzt selbst aus, damit es ihn nicht weiter entlädt. Das gilt in jeder Ansicht und auch, wenn das Display im Zeitfenster dunkel ist. Vorher blinkt wie bisher das rote Segment der Akkuanzeige. Eingeschaltet wird es danach mit einem kurzen Druck auf die Ein-/Aus-Taste, am besten mit angestecktem USB-Netzteil: Ohne Netzteil schaltet es sich nach knapp einer Minute wieder aus. Am USB-Netzteil und ohne Akku ändert sich nichts ([Akkuanzeige](Bedienung.md#akkuanzeige)).
- Neu: Die Bedienungsanleitung beschreibt jetzt das Ein- und Ausschalten mit der Ein-/Aus-Taste. Einmal kurz drücken schaltet ein, zweimal kurz hintereinander schaltet aus. Gedrückt halten, bis die grüne LED blinkt, schaltet nicht aus, sondern in den Download-Modus: Das Display ist dann dunkel, das Tab5 läuft aber weiter und leert einen angeschlossenen Akku. Auch im Zeitfenster schaltet das Tab5 nur Ton und Beleuchtung ab. Wer es im Akkubetrieb länger nicht braucht, schaltet es mit der Taste aus ([Ein- und Ausschalten](Bedienung.md#ein--und-ausschalten)).

### Geändert

- Geändert: Ist der Sleep-Timer in Radio oder SD-Player abgelaufen, schaltet sich das Tab5 jetzt ganz aus. Bisher gingen nur Ton und Beleuchtung aus, das Tab5 lief weiter und leerte einen angeschlossenen Akku. Eingeschaltet wird es danach mit einem kurzen Druck auf die Ein-/Aus-Taste, eine Berührung des Displays weckt es nicht mehr. Solange Webportal oder FTP gerade auf die SD-Karte zugreifen, wartet das Tab5 mit dem Ausschalten. Das Zeitfenster bleibt, wie es war: Es schaltet nur Ton und Beleuchtung ab und wacht von selbst oder per Berührung wieder auf ([Favoriten und Sleep-Timer](Radio-und-Musik.md#favoriten-und-sleep-timer)).
- Geändert: Läuft der Sleep-Timer, zeigt die Digitaluhr in Radio und SD-Player rechts daneben einen Balken und darunter die Restzeit in Minuten und Sekunden am Stück. Die Ziffern sind gut doppelt so groß wie bisher. Der Balken ist nach der Auswahl der Zeit voll und wird bis zum Ablauf kürzer. Bisher standen dort ein Ring sowie Minuten und Sekunden getrennt als kleine Zahlen in den Ecken. Mit dem Goniometer zeigt die Analoguhr die Restzeit weiter als Kreissegment.
- Geändert: **Einstellungen -> Klang -> Lautsprecher** **Aus** schaltet nur noch den eingebauten Lautsprecher ab. Kopfhörerbuchse, Bluetooth-Gerät, optischer Ausgang und UKW-Modulator spielen weiter, und zwar in Stereo. Bisher schaltete die Einstellung allen Ton ab. Allen Ton schaltet weiter ein Tipp in die Mitte des Lautstärkeknopfs stumm. Wer den optischen Ausgang nutzt, kann den Lautsprecher damit abschalten, ohne einen Stecker in die Kopfhörerbuchse zu stecken ([Klang](Bedienung.md#klang)).
- Geändert: Optischer Ausgang und UKW-Modulator des Bluetooth-Senders bekommen jetzt immer den vollen Pegel in Stereo, auch wenn der eingebaute Lautsprecher oder ein Kopfhörer mitspielt. Der Lautstärkeknopf regelt nur noch, was am Tab5 selbst spielt: Lautsprecher, Kopfhörerbuchse und Bluetooth-Gerät. Laut und leise stellst Du am Empfänger oder am Radio ein. Bisher folgten beide Ausgänge dem Knopf, bei Zimmerlautstärke war der UKW-Sender deshalb leise und verrauscht, und solange der Lautsprecher spielte, kam der Ton dort nur in Mono an. Allen Ton schaltet weiter ein Tipp in die Mitte des Lautstärkeknopfs stumm. Die Anleitung zum Bluetooth-Sender zeigt in einer Tabelle, welcher Ausgang wann spielt ([Welcher Ausgang wie laut spielt](Bluetooth-Sender.md#welcher-ausgang-wie-laut-spielt)).
- Geändert: Findet der Bluetooth-Sender beim Start keinen UKW-Modulator, nennt sein Startlog jetzt einmal, was er an den beiden Leitungen zum Modulator sieht: ob ein Chip antwortet und mit welcher Kennung und ob eine Leitung festhängt. Das hilft bei der Fehlersuche an selbst gebauten Modulatorplatinen.
- Geändert: Die Firmware trägt jetzt ein, für welche Revision des ESP32-P4 sie gebaut ist (v0.1 bis v1.99). Ein Tab5 mit einem neueren Chip (ab v3.0) weist der Upload damit vor dem Schreiben ab, statt eine Firmware aufzuspielen, die dort nicht startet. Für alle Tab5 mit passendem Chip ändert sich nichts.
- Geändert: Auf der Seite „Info & Neustart“ steht unter der I2C-Zeile kein Trennstrich mehr.

### Behoben

- Behoben: Der Bluetooth-Sender fand den UKW-Modulator mit dem Chip QN8007 nicht, die Seite **UKW** zeigte ihn als nicht angeschlossen. Die Ursache lag in der Firmware des Bluetooth-Senders, nicht an der Modulatorplatine. Jetzt wird der Modulator erkannt und sendet mit RDS. Dafür muss der Bluetooth-Sender (Pico) neu geflasht werden.
- Behoben: An der Kopfhörerbuchse kamen der linke und der rechte Kanal vertauscht an. Jetzt spielt links, was links gehört, und rechts, was rechts gehört. Der eingebaute Lautsprecher, Bluetooth-Geräte, der optische Ausgang und der UKW-Modulator waren davon nicht betroffen.
- Behoben: Der Balanceregler in Radio und SD-Player verschob den Ton kaum hörbar, am Anschlag wurde die andere Seite nur um 1 dB leiser. Jetzt wird sie um bis zu 16 dB leiser. Das gilt für Kopfhörerbuchse, Bluetooth-Gerät, optischen Ausgang und UKW-Modulator. Der eingebaute Lautsprecher spielt beide Seiten gemischt, dort ändert die Balance nur die Lautstärke. Steht Deine Balance nicht in der Mitte, hörst Du das nach dem Update deutlich. Den Knopf des Reglers etwa 0,8 Sekunden ruhig halten stellt sie zurück auf die Mitte ([Lautstärke und Klang](Radio-und-Musik.md#lautstärke-und-klang)).
- Behoben: Der optische Ausgang und der UKW-Modulator des Bluetooth-Senders konnten rund eine halbe Minute nach dem Einschalten verstummen, wenn das gespeicherte Bluetooth-Gerät nicht erreichbar war und die Wiedergabe schon lief. Der Ton kam erst nach einem Senderwechsel oder einer Stummschaltung wieder. Jetzt spielen beide Ausgänge durch. Die Korrektur steckt im Tab5, der Pico muss dafür nicht neu geflasht werden.
- Behoben: Ohne Akku blendeten Radio und SD-Player nach dem Drehen am Lautstärkeknopf für einige Sekunden ein Akkusymbol ein.
- Behoben: Ohne Akku zeigte die Startseite kurz nach dem Einschalten für einige Sekunden ein Akkusymbol mit 95 %.

## v26.11.26 vom 26.11.2026

Das erste reguläre Release nach vier Vorabversionen, [v26.11.26 auf GitHub](https://github.com/DIYLAB-DE/RetroRadioTab5/releases/tag/v26.11.26).

### Neu

- Neu: Das serielle Log nennt nach jeder WLAN-Verbindung in der Zeile `WLAN_FUNK` den Energiesparmodus und den ausgehandelten Funkstandard (`HT20` und `HT40` sind Wi-Fi 4, `HE20` ist Wi-Fi 6). Das hilft bei der Fehlersuche im WLAN. Die Ausgabe schaltest Du in den Einstellungen unter Serielle Logs ein ([Allgemein](Bedienung.md#allgemein)).

### Geändert

- Geändert: Ein kurzer Tipp auf das Haus unten rechts beendet in Radio und SD-Player die Wiedergabe sofort und führt direkt ins Hauptmenü. Den Sleep-Timer öffnest Du, indem Du das Haus mindestens 0,8 Sekunden gedrückt hältst. Er erscheint schon, während Dein Finger noch aufliegt, das anschließende Loslassen löst nichts weiter aus. Rutschst Du vorher vom Haus ab, passiert nichts. Bisher öffnete das Haus immer zuerst den Sleep-Timer ([Favoriten und Sleep-Timer](Radio-und-Musik.md#favoriten-und-sleep-timer)).
- Geändert: Die Audio-Bibliothek audio-lite liegt nicht mehr als Kopie im Projekt. RetroRadioTab5 verwendet jetzt die eigenständige Bibliothek [audio-lite](https://github.com/DIYLAB-DE/audio-lite) in Version 0.2.0. PlatformIO lädt sie beim ersten Build von selbst, wie M5GFX und M5Unified. Am Build ändert sich für Dich nichts, der Ordner `lib/audio-lite` entfällt. Die bisherigen Korrekturen an der Wiedergabe sind in der Bibliothek enthalten. Laut ihren Release-Notes kommen Korrekturen beim Spulen in FLAC-Dateien und beim Einlesen von M4A-Dateien hinzu.

### Behoben

- Behoben: An Routern mit Wi-Fi 6 im 2,4-GHz-Band setzte der Ton im Radio immer wieder für rund 5 bis 10 Sekunden aus, bei manchen Sendern im Abstand von etwa einer halben Minute. Sender, die viel Vorrat schicken, liefen dabei unauffällig. Betroffen sind Tab5, deren WLAN-Chip die Firmware 1.4.1 trägt, bisher bei Geräten mit den Displays ST7123 und ST7121 gesehen. Der Energiesparmodus des WLAN-Chips verträgt sich in dieser Kombination nicht mit Wi-Fi 6. Das Tab5 schaltet ihn jetzt ab. An der Firmware des WLAN-Chips und am Router musst Du nichts ändern. Wer das 2,4-GHz-Band seines Routers deswegen auf Wi-Fi 4 gestellt hat, kann das zurückstellen.
- Behoben: Sehr selten blieb auf dem Display ein kleines fremdes Bildstück stehen, zum Beispiel ein Stück der Digitaluhr oben in der Senderskala oder ein Balkenstück unter dem Spektrum. Es verschwand erst beim nächsten Wechsel der Ansicht. Die Ursache ist sehr wahrscheinlich ein bekannter Fehler im Grafikbeschleuniger des ESP32-P4, den der Treiber bei gedrehten Bildflächen nicht immer umgeht. Das Tab5 übergibt dem Beschleuniger jetzt nur noch Flächen, die dieser Fehler nicht trifft, den schmalen Rest überträgt der Prozessor selbst.

## v26.11.14 vom 14.11.2026

Die vierte Vorabversion, [v26.11.14 auf GitHub](https://github.com/DIYLAB-DE/RetroRadioTab5/releases/tag/v26.11.14).

### Neu

- Neu: In Radio und SD-Player springt ein Klangregler auf die Mittellinie (Balance 0 oder 0 dB), wenn Du seinen Knopf etwa 0,8 Sekunden ruhig gedrückt hältst. Die anderen Regler bleiben, wie sie sind. Ziehen und Tippen funktionieren wie bisher ([Lautstärke und Klang](Radio-und-Musik.md#lautstärke-und-klang)).

### Geändert

- Geändert: Die Erstinstallation und die Fehlerhilfe erklären, warum PowerShell unter Windows die Zeile `TAB5_ERSTFLASH=1 pio ...` ablehnt, und nennen die passende PowerShell-Zeile, auch mit vollem Pfad zum PlatformIO der Erweiterung.

### Behoben

- Behoben: Brach der Upload bei einem Tab5 mit Werksfirmware ab, weil die Erstinstallation nicht freigegeben war, blieb der Bildschirm dunkel, bis man das Tab5 aus- und wieder einschaltete. Jetzt startet das Tab5 nach jedem Abbruch vor dem Schreiben von selbst neu.
- Behoben: Im SD-Player standen die Zähne der Wickeldorne je nach Kassettendesign ein kleines Stück über ihren Ring hinaus. Sie enden jetzt bei allen acht Kassetten bündig am Ring.

## v26.11.11 vom 11.11.2026

Die dritte Vorabversion, [v26.11.11 auf GitHub](https://github.com/DIYLAB-DE/RetroRadioTab5/releases/tag/v26.11.11).

### Neu

- Neu: Das Tab5 lernt die Größe Deines Akkus selbst. Ab Werk rechnet es mit 2000 mAh. Lädst Du einmal in einem Zug von fast leer (rotes Segment blinkt) bis voll und lässt das Tab5 dabei eingeschaltet, misst es die wirkliche Größe und merkt sie sich. Unter Einstellungen -> Info & Neustart steht sie in der neuen Zeile „Akku“ mit dem Zusatz „gelernt“ statt „Vorgabe“. Die [Bedienung](Bedienung.md#akkuanzeige) beschreibt die drei Schritte im Abschnitt Akkuanzeige.

### Geändert

- Geändert: Das magische Auge EM34 ist um 45 Grad gegen den Uhrzeigersinn gedreht. Der breite Schatten liegt oben, der schmale unten. So war die Röhre in Radios meist eingebaut. Das gilt im Radio, in der Vorschau unter Einstellungen -> Anzeige und in der Weboberfläche.
- Geändert: Meldungen in der Statuszeile des SD-Players wie „keine Wiedergabe“ oder „Playlist beendet“ stehen jetzt mittig zwischen zwei Strichen, also „- keine Wiedergabe -“. Bisher fehlte der hintere Strich.

### Behoben

- Behoben: Beim Laden sprang die Prozentzahl der Akkuanzeige binnen Minuten viel zu hoch, ein leerer Akku zeigte nach kurzer Zeit am Netz 80 %. Das Tab5 zählt jetzt mit, wie viel Strom in den Akku fließt. Die Zahl steigt nur so schnell, wie der Akku wirklich lädt, zeigt beim Laden höchstens 95 % und springt erst auf 100 %, wenn der Akku voll ist.
- Behoben: Das Tab5 bringt seine Bilder mit dem Grafikbeschleuniger PPA auf das Display, der dabei auch ins Querformat dreht. Eine zu strenge Prüfung beim Start konnte ihn je nach Speicherbelegung ohne Meldung abschalten. Dann rechnete der Prozessor alles selbst, und ein volles Bild brauchte deutlich länger. Die Prüfung verlangt jetzt nur noch, was der Beschleuniger wirklich braucht.
- Behoben: Unter Einstellungen -> Zeitfenster füllten die Haken ihre Kästchen fast ganz aus. Sie sind jetzt deutlich dünner und berühren den Rahmen nicht mehr. Außerdem stand rechts neben dem Raster eine überzählige Linie außerhalb des Rahmens, sie ist weg.

## v26.11.10 vom 10.11.2026

Die zweite Vorabversion, [v26.11.10 auf GitHub](https://github.com/DIYLAB-DE/RetroRadioTab5/releases/tag/v26.11.10).

### Neu

- Neu: Mit angeschlossenem Akku zeigt das Tab5 in jeder Ansicht ein Akkusymbol mit fünf Segmenten (grün, bei zwei Segmenten gelb, bei einem rot). Im Hauptmenü und auf dem Sperrbildschirm steht die Prozentzahl daneben, in den Einstellungen darüber. Unter 10 % blinkt das rote Segment, ein Blitz zeigt Strom über USB. Die Prozentzahl ist aus der Akkuspannung geschätzt und zeigt beim Laden etwas zu viel. Ohne Akku erscheint kein Symbol und alle Ansichten bleiben wie bisher.
- Neu: Der Sekundenzeiger der Uhr im Hauptmenü schleicht in einer gleichmäßigen Bewegung, statt jede Sekunde zu springen. Wer die Sekundenschritte lieber mag, schaltet um: am Gerät unter Einstellungen -> Zeit & Zeitserver in der neuen Zeile „Sekundenzeiger“, in der Weboberfläche unter Systemeinstellungen mit dem Button neben „Sekundenzeiger“. Die Wahl gilt sofort, ohne Neustart, und bleibt gespeichert. Nach dem Update schleicht der Zeiger.

### Geändert

- Geändert: Im Radio zeigt der Button zum Zurücksetzen einen Kreispfeil statt des Wortes „reset“. Im SD-Player zeigen die Buttons für Dateiauswahl, Liste leeren und Zurücksetzen einen offenen Ordner, einen Papierkorb und einen Kreispfeil statt „durchs.“, „leeren“ und „reset“. Alle Buttons der unteren Reihe sind gleich breit, die Hinweise der leeren Titelliste nennen das Ordnersymbol.
- Geändert: Auf der Seite Zeit & Zeitserver stehen Datum und Uhrzeit links und „zeit setzen“ rechts daneben. In der Weboberfläche stehen „PIN-Sperre“ und „Sekundenzeiger“ mit ihren Buttons platzsparend in einer Zeile.
- Geändert: Erstinstallation und Fehlerhilfe erklären den Abbruch mit `resultcallback`. Er entsteht, wenn das Terminal ein veraltetes PlatformIO 4.3.4 aus den Paketquellen von Linux Mint oder Ubuntu startet statt des PlatformIO aus VS Code. Abhilfe ist das Terminal über **PlatformIO: New Terminal** oder der volle Pfad `~/.platformio/penv/bin/pio`.

### Behoben

- Behoben: Zerhackte Wiedergabe bei Streams ohne Vorlauf ([Issue 1](https://github.com/DIYLAB-DE/RetroRadioTab5/issues/1)). Ein Encoder im eigenen Netz, der in Echtzeit sendet, ließ dem Tab5 nach jedem Verbindungsaufbau nur rund 46 Millisekunden Reserve, jede kleine Verzögerung im WLAN wurde ein hörbarer Aussetzer. Die 18.000 Byte, ab denen ein Stream startet, sind jetzt ein echter Vorrat, bei 128 kbit/s rund 0,6 bis 0,8 Sekunden. Der Senderstart dauert dadurch nicht länger. Internetsender, die beim Verbinden einen Vorlauf schicken, waren nicht betroffen.
- Behoben: Jeder Start eines AAC-Senders ließ rund 7 KB Speicher belegt. Der AAC-Decoder gibt seine Tabellen beim Schließen jetzt frei.
- Behoben: Die Adresse von Radio Paradiso Berlin (Platz PARADISO) gibt es nicht mehr, das Radio meldete dort „Stream unterbrochen“. Die Werksliste enthält die neue Adresse `https://streams.paradiso.de/Berlin/mp3-192/radiode/`. Eine schon gespeicherte Senderliste behält die alte Adresse. Trage die neue dann in der Weboberfläche über den Sendermarker und **Bearbeiten** ein. **Reset** bei der Senderliste stellt ebenfalls die Werkssender her, überschreibt aber die eigene Liste.

## v26.11.8 vom 08.11.2026

Die erste öffentliche Version von RetroRadioTab5, [v26.11.8 auf GitHub](https://github.com/DIYLAB-DE/RetroRadioTab5/releases/tag/v26.11.8). Sie ist als Vorabversion gekennzeichnet, weil sie bisher nur an wenigen Geräten geprüft ist.

### Umfang

- **Hauptmenü:** große runde Uhr mit Datum und WLAN-Anzeige, darunter die Symbole für Radio, SD-Player und Einstellungen. Ein Sperrbildschirm mit PIN schützt das Gerät.
- **Radio:** Internetradio mit 70 Senderplätzen auf einer nachgebildeten Analogskala, Favoriten, vier magischen Augen, Lautstärke, Balance, Klangregler für Tiefen, Mitten und Höhen und Sleep-Timer. Im Stand zeigt das magische Auge die Stärke des WLAN-Empfangs.
- **Visualisierungen:** acht Ansichten in Radio und SD-Player, analoge und digitale VU-Meter, Spektrum, mittiges Spektrum, Wasserfall, Wellenform, Goniometer und Nordlicht.
- **SD-Player:** Musik von der microSD-Karte mit acht animierten Kassetten, Cover, Ordnerauswahl und Playlist.
- **Einstellungen:** WLAN, Bluetooth, UKW, Zeit, Zeitfenster, Sprache, PIN-Sperre, Klang, Anzeige, Thema, Bildschirm samt automatischer Drehung und Geräteinformationen.
- **Themen:** Retro mit den Farben des Originals, E-Paper in hellen Papiertönen und Individuell mit eigenen Farben aus der Weboberfläche.
- **Weboberfläche:** Fernbedienung, Senderpflege mit Sortieren, Sichern und Laden der Senderliste, Systemeinstellungen, Farben, Dateimanager und Bildschirmaufnahme im Browser. Für größere Dateien gibt es einen FTP-Zugang zur SD-Karte.
- **Bluetooth-Sender:** optionale Erweiterung mit einem M5Stamp Pico für Bluetooth-Kopfhörer und -Lautsprecher, mit optischem Ausgang und Ansteuerung eines UKW-Modulators mit RDS.
- **Hardware:** eine Firmware für alle drei Displayausführungen des Tab5. Der Ton kommt über den eingebauten Lautsprecher oder die Kopfhörerbuchse. Der Upload prüft die Chiprevision und erhält Sender und Einstellungen.

### Zuletzt hinzugekommen

- Neu: Die PIN-Sperre lässt sich am Gerät und in der Weboberfläche ein- und ausschalten, wie in RetroRadio v26.11.5. Ein gemeinsamer Schalter gilt für Radio und Weboberfläche. Ab Werk und nach dem Zurücksetzen auf Werkseinstellungen ist die Sperre eingeschaltet. Zum Ausschalten wird einmal die aktuelle PIN verlangt, Einschalten geht ohne, danach gilt wieder die bisherige PIN. Der Schalter wirkt sofort und bleibt über einen Neustart erhalten.
- Neu: Ohne PIN-Sperre öffnet das Tab5 beim Start und beim Aufwecken aus dem Zeitfenster direkt das Hauptmenü, die Geste in der linken Ecke sperrt nicht, und die Weboberfläche öffnet sich ohne PIN. Wird die Sperre ausgeschaltet, während der Sperrbildschirm offen ist, gibt er das Gerät sofort frei.
- Geändert: Die Seite Einstellungen -> Sicherheit hat oben die Zeile „PIN-Sperre“ mit Schalter und den Untertitel „Sperre für Radio und Weboberfläche“. In der Weboberfläche stehen der Schalter und „PIN ändern“ in einer Zeile unter Netzwerkname und Sprache. Ausschalten und PIN-Änderung laufen über einen kleinen Dialog, eine neue PIN gilt sofort ohne Neustart.
- Neu: Die Play-Taste des SD-Players wählt die Wiederholung. Kurz tippen während der Wiedergabe wiederholt den aktuellen Titel (Symbol grün), nochmals kurz tippen schaltet das wieder aus, ohne dass der Titel neu beginnt. Mindestens 0,8 Sekunden halten wiederholt die ganze Playlist (Symbol rot), auch aus dem Stopp oder der Pause heraus.
- Neu: Pause, Fortsetzen, Vor und Zurück und die Wahl eines Titels in der Liste behalten die Wiederholung. Stopp, Liste leeren und Verlassen des Players schalten sie aus. Die Wahl wird nicht gespeichert.
- Geändert: Die Kassette zeigt den Fortschritt der ganzen Playlist. Jeder Titel belegt denselben Bandanteil, am Ende der Liste ist das Band ganz rechts aufgewickelt. Der Fortschrittsbalken zeigt weiter den einzelnen Titel.

[RetroRadioTab5](../README.md) > [Dokumentation](../README.md#dokumentation) > Änderungen
