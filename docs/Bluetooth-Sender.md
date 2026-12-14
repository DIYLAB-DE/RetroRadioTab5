# Bluetooth-Sender

[RetroRadioTab5](../README.md) > [Dokumentation](../README.md#dokumentation) > Bluetooth-Sender

Das Tab5 funkt WLAN über seinen ESP32-C6. Dieser Chip kann nur Bluetooth LE, Kopfhörer und Lautsprecher brauchen für Musik aber klassisches Bluetooth mit dem Audioprofil A2DP. Deshalb übernimmt ein kleiner externer ESP32 diese Aufgabe: ein **M5Stamp Pico** aus dem Stamp Pico DIY Kit. Das Tab5 liefert ihm den Ton über I2S und steuert ihn über eine serielle Leitung, beides über den M5-Bus auf der Rückseite. Bedient wird alles am Tab5 unter **Einstellungen -> Bluetooth** und **Einstellungen -> UKW/AM**.

Der Pico kann drei Dinge, die sich frei kombinieren lassen. Wann welcher Ausgang wie laut spielt, zeigt die Übersicht unter [Welcher Ausgang wie laut spielt](#welcher-ausgang-wie-laut-spielt).

- **Bluetooth:** Ton an einen Bluetooth-Kopfhörer oder -Lautsprecher, die Lautstärke regelt der Drehknopf des Tab5.
- **Optischer Ausgang:** ein TOSLINK-Sender am Pico gibt den Ton als S/PDIF an eine Anlage weiter.
- **UKW-Modulator:** eine kleine Senderbaugruppe mit einem Chip der Reihe QN8006/QN8007 sendet den Ton an Radios im Haus, je nach Chip samt RDS-Text ([welche Chips gehen](#welche-chips-gehen)).

Für eigene Erweiterungsplatinen stellt das Tab5 außerdem einen [AM-Sender für Mittelwelle](#am-sender-für-mittelwelle) ein. Seine Steuerleitungen hängen nicht am Pico, sondern direkt am M5-Bus.

Ohne Pico läuft RetroRadioTab5 ganz normal, die beiden Einstellungsseiten zeigen dann **nicht verfügbar** beziehungsweise **nicht angeschlossen**.

## Prüfstand

| Funktion | Stand |
| --- | --- |
| Suchen, Koppeln, Verbinden, Trennen und Vergessen auf der Einstellungsseite | Am Gerät mit einem Bluetooth-Kopfhörer geprüft |
| Ton aus Radio und SD-Player über den Kopfhörer, Lautstärke am Drehknopf | Am Gerät mit einem Bluetooth-Kopfhörer geprüft |
| Wiederverbindung mit dem gespeicherten Kopfhörer nach einem Neustart | Neustart von Pico und Tab5 geprüft, ein Stromausfall des Tab5 nicht |
| Versorgung des Pico über den M5-Bus | Am Gerät geprüft |
| Bluetooth-Lautsprecher statt Kopfhörer | Am Gerät mit einem Bluetooth-Lautsprecher geprüft, Radio und SD-Player |
| Optischer Ausgang | Der Pico sendet am Ausgang, an einem Empfänger ist der Ton noch nicht geprüft |
| UKW-Modulator | Am Gerät geprüft mit QN8007 (Ton, RDS mit Sendername und Uhrzeit) und mit QN8007L (Ton, ohne RDS). QN8006 und QN8006L sind nach Datenblatt eingebaut und noch an keinem Chip geprüft. Die Reichweite ist nicht gemessen |
| Mastertakt an Kontakt 9 für einen eigenen DAC | An einer Erweiterungsplatine mit einem CS4344 geprüft: Der Takt kommt sauber und mit der richtigen Frequenz an, der DAC spielt, wenn er auch den Bittakt von Kontakt 2 bekommt. Ein Wechsel der Abtastrate und Raten unter 32 kHz sind an einem DAC noch nicht geprüft |
| AM-Sender für Mittelwelle | An einer Erweiterungsplatine mit AD9838 an einem Radio geprüft: Die Frequenzeinstellung wirkt und bleibt über einen Neustart erhalten. Den Ton bekam die Platine dabei vom Kopfhörerausgang, über einen DAC am M5-Bus ist er noch nicht geprüft |
| Pico flashen | Unter Linux geprüft, Windows und macOS nicht |

## Bauteile

| Bauteil | Zweck |
| --- | --- |
| [M5Stamp Pico DIY Kit](https://docs.m5stack.com/en/core/stamp_pico_diy_kit), K051-B, etwa [bei DigiKey](https://www.digikey.de/de/products/detail/m5stack-technology-co-ltd/K051-B/14672109) | Der Pico mit ESP32-PICO-D4, Stiftleisten und dem Programmieradapter [ESP32 Downloader](https://docs.m5stack.com/en/accessory/esp32_downloader_kit) |
| Stiftleiste 2 x 15, Raster 2,54 mm | Steckt in der M5-Bus-Buchse des Tab5 und nimmt die Kabel auf |
| Dupont-Kabel, bis etwa 20 cm | Verbindungen zwischen M5-Bus und Pico |
| Jumper (Steckbrücke) | Trennstelle in der 5-V-Leitung, damit der Pico später gefahrlos am Programmieradapter geflasht werden kann |
| USB-Datenkabel | Rechner zum Programmieradapter, ein reines Ladekabel reicht nicht |
| TOSLINK-Sender, etwa Cliff FCR684208T (optional) | Optischer Ausgang |
| UKW-Modulator-Baugruppe mit QN8007, QN8006, QN8007L oder QN8006L (optional) | UKW-Sender für Radios im Haus, mit QN8007 und QN8006 samt RDS ([welche Chips gehen](#welche-chips-gehen)) |

Wer mehrere Sender baut, bekommt fünf Stamp Pico im Beutel als C050-B, etwa [bei DigiKey](https://www.digikey.de/de/products/detail/m5stack-technology-co-ltd/C050-B/15667526). Ein Programmieradapter ist dort nicht genannt, einer aus einem DIY Kit oder ein einzelnes [ESP32 Downloader Kit](https://docs.m5stack.com/en/accessory/esp32_downloader_kit) reicht für alle. Die Baugruppe für den UKW-Modulator ist kein Handelsprodukt, eine Bezugsquelle gibt es derzeit nicht.

## Verdrahtung

[![Verdrahtungsplan Tab5 und M5Stamp Pico](hardware/pläne/RetroRadioTab5-Verdrahtungsplan.png)](hardware/pläne/RetroRadioTab5-Verdrahtungsplan.png)

Der Plan steht auch als [PDF im Format A4 quer zum Herunterladen](hardware/pläne/RetroRadioTab5-Verdrahtungsplan.pdf) und als [SVG zum Bearbeiten](hardware/pläne/RetroRadioTab5-Verdrahtungsplan.svg) bereit. Die Kabelfarben sind Vorschläge. Die Belegung des M5-Bus stammt aus der Dokumentation und dem Schaltplan von M5Stack.

| Kabel | M5-Bus-Kontakt | Tab5 | Pico | Signal |
| --- | --- | --- | --- | --- |
| Schwarz | 1 | GND | GND, lange Reihe, letzter Kontakt | Masse |
| Orange | 2 | G16 | G18 | I2S-Bittakt |
| Gelb | 4 | G17 | G19 | I2S-Wortauswahl |
| Grün | 7 | G18 | G21 | I2S-Daten |
| Blau | 15 | G7 | G22 | Pico sendet zum Tab5 |
| Violett | 16 | G6 | G25 | Tab5 sendet zum Pico |
| Rot, mit Jumper | 28 | 5V | 5V, lange Reihe, vorletzter Kontakt | Versorgung des Pico |

Der **TOSLINK-Sender** bekommt seine Daten von G26 des Pico und seine Versorgung von 3V3 und GND des Pico. Die **UKW-Baugruppe** hört an ihrem Eingang J2 die drei I2S-Leitungen parallel zum Pico mit (BCK an G18, WCK an G19, DAT an G21). Ihre Steuerleitungen kommen an die Lötpunkte auf der Unterseite des Pico: SDA an G32, SCL an G33, VCC an 5V und GND an GND.

**Mastertakt für einen eigenen DAC:** An Kontakt 9 (G19) gibt das Tab5 zusätzlich den Mastertakt des Tonstroms aus, mit dem 256-Fachen der Abtastrate, also 11,2896 MHz bei 44,1 kHz und 12,288 MHz bei 48 kHz, mit 3,3-V-Pegel. Damit lässt sich auf einer eigenen Erweiterungsplatine ein DAC anschließen, der einen Mastertakt braucht. Der Takt hängt fest am Bittakt und an der Wortauswahl, folgt der Abtastrate der Quelle und liegt wie die drei I2S-Leitungen nur an, solange das Tab5 den Pico erkannt hat. Der DAC braucht neben dem Mastertakt auch den Bittakt von Kontakt 2: Das Tab5 sendet 32-Bit-Worte, also 64 Bittakte je Abtastwert (2,8224 MHz bei 44,1 kHz, 3,072 MHz bei 48 kHz). Ein DAC, der sich den Bittakt selbst aus dem Mastertakt bildet, erwartet dabei oft 16-Bit-Worte und klingt dann verzerrt, so der CS4344 ohne angeschlossenen Bittakt. Bei ihm gehört der Bittakt deshalb an den Anschluss SCLK. Für den Aufbau nach dem Plan oben bleibt Kontakt 9 frei.

> **Diese Kontakte bleiben frei:** Kontakt 12 (3V3, die Hauptversorgung des Tab5), Kontakt 6 (Reset) sowie 25, 27, 29 (HVIN) und 30 (BAT). Steckt ein Akku im Tab5, können HVIN und BAT auch im ausgeschalteten Zustand Spannung führen. Berühre sie nie, auch nicht mit einer Messspitze.

So gehst Du vor:

1. Schalte das Tab5 aus (Ein-/Aus-Taste zweimal drücken), ziehe sein USB-Kabel und ziehe den Programmieradapter vom Rechner ab.
2. Stecke die Stiftleiste in die M5-Bus-Buchse. Neben der Buchse ist die Belegung aufgedruckt: GND (1, 3, 5) am einen Ende, HVIN, 5V und BAT (25 bis 30) am anderen.
3. Wer ein Multimeter hat, prüft die Zählung vorher: Tab5 einschalten, schwarze Spitze an Kontakt 1, rote an Kontakt 12. Es müssen etwa 3,3 V anliegen. Danach das Tab5 wieder ausschalten.
4. Zuerst die Masse verbinden, dann die fünf Signalleitungen. Sieh Dir jedes Kabel an beiden Enden an und hake es in der Tabelle ab.
5. Zuletzt die rote 5-V-Leitung mit dem Jumper darin. Der Programmieradapter ist dabei nicht am Pico.
6. Tab5 einschalten. Nach einigen Sekunden zeigt **Einstellungen -> Bluetooth** im Feld **Sender** den Zustand **bereit**.

Abbauen in umgekehrter Reihenfolge: Tab5 aus, Adapter ab, dann 5 V und Signale ziehen, Masse zuletzt.

> **Nie Programmieradapter und Bus-5-V gleichzeitig am Pico.** Der Adapter versorgt den Pico mit eigenen 3,3 V. Mit gestecktem Jumper hätte der Pico zwei Versorgungen gegeneinander. Ziehe deshalb immer zuerst den Jumper, bevor Du den Adapter ansteckst.

## Pico flashen

Der Pico bekommt seine Firmware aus dem Unterordner [`bt-sender`](../bt-sender/README.md) dieses Projekts. Am einfachsten flashst Du ihn, bevor Du ihn verdrahtest. PlatformIO und das Projekt richtest Du dafür wie in der [Erstinstallation](RetroRadioTab5-Ersteinrichtung.md) ein.

1. Stecke den Programmieradapter auf die kurze Sechserreihe des Pico (3V3, G1, G3, EN, G0, GND) und verbinde ihn per USB-Datenkabel mit dem Rechner. Hängt der Pico schon am Tab5, schalte das Tab5 vorher aus und ziehe den Jumper. Danach darf das Tab5 wieder laufen.
2. Öffne in VS Code über die Befehlspalette **PlatformIO: New Terminal** und zeige die seriellen Geräte an:

   ```text
   pio device list
   ```

   Der Adapter erscheint unter Linux etwa als `/dev/ttyACM0` oder `/dev/ttyUSB0`, unter Windows als `COM`-Anschluss und unter macOS als `/dev/cu.`-Anschluss. Je nach Fertigung steckt im Adapter ein CH9102F oder ein CP2104. Erscheint unter Windows oder macOS kein Anschluss, installiere den passenden Treiber, die [Seite des Adapters](https://docs.m5stack.com/en/accessory/esp32_downloader_kit) nennt beide.
3. Baue und übertrage die Firmware. **Ersetze den Anschluss durch den tatsächlich angezeigten.** Verwende hier nie den Anschluss des Tab5.

   ```text
   pio run -d bt-sender -t upload --upload-port /dev/ttyACM0
   ```

4. Warte auf **SUCCESS**. Der Adapter schaltet den Pico selbst in den Download-Modus, ein Tastendruck ist nicht nötig. Eine gespeicherte Kopplung bleibt beim Flashen erhalten.
5. Ziehe den Adapter vom Pico ab. Hängt der Pico am Tab5, schalte das Tab5 aus, stecke erst dann den Jumper wieder und schalte das Tab5 ein.

Wer die Startmeldungen sehen möchte, liest sie bei gestecktem Adapter mit `pio device monitor -d bt-sender --port /dev/ttyACM0` mit. Die erste Zeile beginnt mit `START RetroRadio`.

## Koppeln

Die Seite **Einstellungen -> Bluetooth** zeigt oben das gespeicherte Gerät mit seinem Zustand und einem Schalter, darunter die Tasten **suchen**, **test** und **vergessen**. Das Feld **Sender** zeigt, ob der Pico **bereit** oder **nicht angeschlossen** ist. Der Pico wird wenige Sekunden nach dem Start des Tab5 erkannt. Rechts oben in der Titelbox steht dann sein Firmwarestand, etwa **Bluetooth-Sender v5.9**, daran siehst Du nach einem Update, ob der Pico schon neu geflasht ist.

[![Einstellungsseite Bluetooth](bilder/bedienung/einstellungen-bluetooth-klein.png)](bilder/bedienung/einstellungen-bluetooth.png)

1. Bringe den Kopfhörer oder Lautsprecher in Kopplungsbereitschaft, meist durch langes Halten der Ein-Taste, bis die LED blinkt.
2. Tippe auf **suchen**. Nach etwa zehn Sekunden zeigt die Liste **Gerät wählen:** die gefundenen Geräte mit Signalstärke, das stärkste ist vorgewählt. **scan** sucht erneut, das Kreuz bricht ab.
3. Wähle Dein Gerät und tippe auf **ok**. Der Dialog **Bluetooth-Verbindung** zeigt den Fortschritt und meldet am Ende **Verbunden** oder **Keine Verbindung**.
4. Die Kopplung bleibt im Pico gespeichert. Kopfhörer koppeln in der Regel ohne PIN, ältere Geräte fragen nach **1234**.

Danach schaltet der Schalter in der Gerätezeile die Verbindung ein und aus. **test** spielt bei bestehender Verbindung drei Sekunden lang einen leisen Ton. **vergessen** löscht nach einer Rückfrage die Kopplung im Pico, für eine neue Kopplung muss das Gerät wieder in Kopplungsbereitschaft. **suchen** geht nur, solange keine Verbindung besteht, trenne sie vorher mit dem Schalter.

Nach einem Neustart wartet der Pico kurz auf den gespeicherten Kopfhörer und ruft ihn dann bis zu dreimal an. Der Kopfhörer muss dafür nur eingeschaltet sein. Meldet er sich später von selbst, nimmt der Pico ihn an. Andere Geräte weist er ab. Gegenüber Kopfhörern und Lautsprechern heißt der Pico **RetroRadio** mit sechs Zeichen seiner Adresse dahinter, so lassen sich mehrere Sender unterscheiden.

### Was sich mit Bluetooth ändert

- Solange ein Bluetooth-Gerät verbunden ist, schweigen Lautsprecher und Kopfhörerbuchse des Tab5.
- Der Drehknopf in Radio und SD-Player zeigt und regelt die Lautstärke des Bluetooth-Geräts. Drückst Du eine Lautstärketaste am Kopfhörer, folgt der Knopf. Das setzt voraus, dass das Gerät seine Lautstärke meldet. Nach dem Trennen steht der Knopf wieder auf der Lautsprecherlautstärke.
- Bluetooth verzögert den Ton um einen Bruchteil einer Sekunde. Visualisierungen und VU-Meter laufen dem Ton dann leicht voraus.
- **Einstellungen -> Klang -> Lautsprecher** **Aus** schaltet nur den eingebauten Lautsprecher ab. Der Ton zum Bluetooth-Gerät bleibt.

## Optischer Ausgang

Mit einem TOSLINK-Sender an G26 gibt der Pico den Ton als S/PDIF aus. Der Ausgang ist immer an, ohne Schalter. Er kommt immer in Stereo und mit vollem Pegel, unabhängig vom Drehknopf: Laut und leise stellst Du am Empfänger ein. Der Drehknopf regelt nur, was am Tab5 selbst spielt. Der Lautsprecher des Tab5 spielt dabei weiter, es sei denn, Du schaltest ihn unter **Einstellungen -> Klang -> Lautsprecher** ab oder ein Kopfhörer steckt. Alle Fälle stehen unter [Welcher Ausgang wie laut spielt](#welcher-ausgang-wie-laut-spielt).

Die optische Abtastrate folgt der Quelle, meist 44,1 oder 48 kHz. Niedrigere Raten verdoppelt der Pico, höhere halbiert er, damit gängige Empfänger einrasten. Ohne Ton sendet er Stille, damit der Empfänger nicht abschaltet.

## UKW-Modulator

Mit der UKW-Baugruppe sendet der Pico den Ton auf einer UKW-Frequenz. Mit einem Chip mit RDS zeigen Radios im Haus dazu den Sendernamen und den laufenden Titel, beim SD-Player in der Form Interpret - Titel. Ab Pico-Firmware 5.6 sendet er auch die Uhrzeit des Tab5 mit, Radios mit Uhr stellen sie danach, oft erst nach einigen Minuten.

[![Einstellungsseite UKW/AM](bilder/bedienung/einstellungen-ukw-klein.png)](bilder/bedienung/einstellungen-ukw.png)

Auf der Seite **Einstellungen -> UKW/AM** schaltest Du oben den **UKW-Sender** mit seinem Schalter ein. **Frequenz** reicht von 87,5 bis 108,0 MHz in Schritten von 0,1 MHz. Hältst Du **-** oder **+** fest, läuft die Frequenz von selbst weiter, erst langsam und nach zwei Sekunden schnell. Ein Tipp auf den Wert öffnet die Tastatur. Wähle eine freie Frequenz, auf der kein anderer Sender zu hören ist. **Leistung** reicht von Stufe 0 bis 15. Ab Werk sind der Sender aus, 87,5 MHz und Stufe 0 eingestellt. Alle Änderungen wirken sofort, **speichern** behält sie über einen Neustart. Rechts neben dem Namen **UKW-Sender** steht, welcher Chip erkannt wurde und ob er RDS kann.

Unter der Leistung legst Du den **RDS-Namen** fest, den Radios als Sendernamen zeigen. Ab Werk steht dort **wie Radiostation**: Das Radio zeigt dann den Namen des laufenden Senders, gekürzt auf acht Zeichen. Weil dabei viele Namen gleich aussehen, kannst Du nach einem Tipp auf das Feld mit dem Stift einen eigenen Namen mit bis zu acht Zeichen eingeben. Er gilt dann immer, auch im SD-Player. Leerst Du das Feld, gilt wieder der Name der Radiostation.

Für den Betrieb eines UKW- oder AM-Senders gelten die Bestimmungen Deines Landes, etwa zu Frequenz und Sendeleistung. Dafür bist Du selbst verantwortlich.

Die Zeile unter dem Namen zeigt den Zustand, etwa **sendet auf 101,3 MHz**. Steht dort **stumm**, ist das Tab5 stumm geschaltet oder die Abtastrate der Quelle passt nicht: Der Chip nimmt nur 32, 40, 44,1 und 48 kHz an. Der Sender bekommt wie der optische Ausgang immer den vollen Pegel, unabhängig vom Drehknopf. Die Lautstärke stellst Du am Radio ein. Der Lautsprecher des Tab5 kann dabei leise mitspielen oder unter **Einstellungen -> Klang -> Lautsprecher** abgeschaltet sein. Alle Fälle stehen unter [Welcher Ausgang wie laut spielt](#welcher-ausgang-wie-laut-spielt).

### Welche Chips gehen

Der Pico erkennt den Chip der Baugruppe beim Start selbst. Einzustellen ist nichts.

| Chip | RDS (Sendername, Titel, Uhrzeit) | Ab Pico-Firmware | Geprüft |
| --- | --- | --- | --- |
| QN8007 | ja | 5.4 | am Gerät |
| QN8006 | ja | 5.7 | nur nach Datenblatt |
| QN8007L | nein | 5.4 | am Gerät |
| QN8006L | nein | 5.7 | nur nach Datenblatt |

Die Chips ohne RDS senden den Ton genauso, das Radio zeigt dann nur die Frequenz. Maßgeblich ist, als was sich der Chip selbst meldet, nicht der Aufdruck: Eine Baugruppe mit dem Aufdruck 8006 meldete sich im Test als QN8007L. Die Seite **Einstellungen -> UKW/AM** zeigt den erkannten Chip in der Zeile **Modulator**. Andere Chips steuert der Pico nicht an, die Seite zeigt dann **nicht angeschlossen**. Für QN8006 und QN8006L muss auf dem Pico mindestens die Firmware 5.7 laufen ([Pico flashen](#pico-flashen)).

> **Reichweite und Vorschriften:** Die Baugruppe ist für wenige Meter gedacht. Halte die Leistung so klein wie möglich und beachte die gesetzlichen Grenzen für den Betrieb von UKW-Sendern in Deinem Land.

## AM-Sender für Mittelwelle

Für alte Radios ohne UKW stellt das Tab5 einen AM-Sender für Mittelwelle ein. Er sitzt auf einer eigenen Erweiterungsplatine am M5-Bus. Den Träger erzeugt dort ein DDS-Chip **AD9838** mit einem Oszillator von 16 MHz, das Tab5 sagt ihm über drei Leitungen, auf welcher Frequenz er senden soll. Eine fertige Platine oder eine Bezugsquelle gibt es derzeit nicht.

| M5-Bus-Kontakt | Tab5 | Chip | Signal |
| --- | --- | --- | --- |
| 8 | G45 | FSYNC | wählt den Chip für ein Datenwort an |
| 10 | G52 | SCLK | Takt |
| 22 | G48 | SDATA | Daten |

Die drei Leitungen arbeiten mit 3,3 V, der Chip sollte deshalb ebenfalls mit 3,3 V laufen. Den Ton bekommt die Platine über die drei I2S-Leitungen und den Mastertakt an Kontakt 9 ([Verdrahtung](#verdrahtung)), dafür braucht sie einen eigenen DAC. Ton und Mastertakt liegen nur an, solange das Tab5 den Pico erkannt hat.

Auf der Seite **Einstellungen -> UKW/AM** schaltest Du unten den **AM-Sender (Mittelwelle)** mit seinem Schalter ein. **Frequenz** reicht von 531 bis 1602 kHz. **-** und **+** gehen zum nächsten Kanal im 9-kHz-Raster und laufen beim Festhalten von selbst weiter. Ein Tipp auf den Wert öffnet die Tastatur, dort gehen auch Frequenzen zwischen den Kanälen. Ab Werk ist der Sender aus und auf 531 kHz eingestellt. Alle Änderungen wirken sofort, **speichern** behält sie über einen Neustart.

- **Keine Erkennung:** Der Chip antwortet nicht, das Tab5 kann deshalb nicht anzeigen, ob er angeschlossen ist. Die Zeile unter dem Namen zeigt, was eingestellt ist, etwa **eingestellt auf 999 kHz**.
- **Einmal einschalten und speichern:** Solange der AM-Sender nie eingeschaltet und gespeichert wurde, fasst das Tab5 die drei Kontakte nicht an, und der Chip bleibt nach dem Einschalten uneingestellt. Hast Du die Platine, schalte den AM-Sender deshalb einmal ein und tippe **speichern**. Danach stellt das Tab5 den Chip bei jedem Start ein und hält ihn auch im Zustand **aus** stumm.
- **Lautstärke:** Der Ton geht wie beim optischen Ausgang immer mit vollem Pegel zur Platine. Wie stark er den Träger moduliert, legt die Platine fest.
- **Oszillator:** Das Tab5 rechnet mit 16 MHz. Mit einem anderen Oszillator stimmt die Frequenz nicht.

> **Vorschriften:** Beachte die gesetzlichen Bestimmungen für den Betrieb von Sendern in Deinem Land.

## Welcher Ausgang wie laut spielt

Der Lautstärkeknopf regelt nur, was am Tab5 selbst spielt: den eingebauten Lautsprecher, die Kopfhörerbuchse oder das Bluetooth-Gerät. Daraus folgt eine einfache Regel:

> **Der Knopf macht Lautsprecher, Kopfhörer und Bluetooth-Gerät laut und leise. Optischer Ausgang und UKW-Sender laufen immer mit vollem Pegel und in Stereo.**

| Zustand | Eingebauter Lautsprecher | Kopfhörerbuchse | Bluetooth-Gerät |
| --- | --- | --- | --- |
| **Lautsprecher An**, Buchse frei | spielt in Mono, Lautstärke am Knopf | frei | nicht verbunden |
| Kopfhörer in der Buchse | still | spielt in Stereo, Lautstärke am Knopf | nicht verbunden |
| **Lautsprecher Aus**, Buchse frei | still | frei | nicht verbunden |
| Bluetooth-Gerät verbunden | still | still | spielt in Stereo, der Knopf regelt seine Lautstärke |

Was das im Alltag heißt:

- **UKW-Sender oder optischer Ausgang:** Laut und leise stellst Du am Radio oder an der Anlage ein. Der Lautsprecher des Tab5 kann dabei leise mitspielen. Soll er schweigen, stelle **Einstellungen -> Klang -> Lautsprecher** auf **Aus** und tippe **speichern**.
- **Bluetooth:** Der Knopf in Radio und SD-Player regelt die Lautstärke des Bluetooth-Geräts. Optischer Ausgang und UKW-Sender laufen dabei mit vollem Pegel mit.
- **Stumm:** Ein Tipp in die Mitte des Lautstärkeknopfs schaltet immer alle Ausgänge stumm. Der Knopf auf 0 macht dagegen nur Lautsprecher und Kopfhörerbuchse still.
- **Klangregelung:** Tiefen, Mitten, Höhen, Balance und Basisbreite wirken auf alle Ausgänge. Hebst Du einen Klangregler an, sinkt der Pegel am optischen Ausgang und am UKW-Sender um denselben Betrag, damit nichts verzerrt.
- **Loudness:** Sie richtet sich nach dem Knopf und wirkt wie die Klangregelung auf alle Ausgänge, solange am Tab5 selbst etwas spielt. Mit **Lautsprecher** **Aus** und freier Kopfhörerbuchse bleibt sie ohne Wirkung.

## Technische Beschreibung

Anschlüsse, I2S-Format und das vollständige serielle Protokoll des Pico stehen in der [README des Unterprojekts](../bt-sender/README.md). Damit lässt sich der Pico auch an anderen Geräten mit 3,3-V-UART und I2S betreiben.

[Zur Gerätebedienung](Bedienung.md) | [Fehlerhilfe](Fehlerhilfe.md)

[RetroRadioTab5](../README.md) > [Dokumentation](../README.md#dokumentation) > Bluetooth-Sender
