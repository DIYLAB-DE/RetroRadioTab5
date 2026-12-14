# Radio und Musik

[RetroRadioTab5](../README.md) > [Dokumentation](../README.md#dokumentation) > Radio und Musik

[Zur allgemeinen Bedienung](Bedienung.md)

## Internetradio

Öffne im Hauptmenü das Radiosymbol. Die große Analogskala zeigt die 70 Senderplätze, der rote Zeiger fährt zum ausgewählten Sender. Ein Tipp auf einen Sendernamen wählt ihn aus, der neue Sender startet, sobald der Zeiger angekommen ist. Favoriten sind unterstrichen. Unten stehen Lautstärke, Balance und die drei Klangregler. Die Pfeiltasten wechseln zum vorherigen oder nächsten Sender. Der Stern öffnet die Favoriten.

| Radio | Favoriten | Sleep-Timer |
| --- | --- | --- |
| [![Radio](bilder/bedienung/radio-uebersicht-klein.png)](bilder/bedienung/radio-uebersicht.png) | [![Favoriten](bilder/bedienung/radio-senderspeicher-klein.png)](bilder/bedienung/radio-senderspeicher.png) | [![Sleep-Timer](bilder/bedienung/radio-sleeptimer-klein.png)](bilder/bedienung/radio-sleeptimer.png) |

Die Infozeile unter der Skala zeigt Sendername, Titel und Bitrate. Links erscheint das erkannte Audioformat, beispielsweise MP3, AAC, Vorbis oder FLAC. Beim Senderwechsel wird das bisherige Format ausgeblendet, bis das neue erkannt wurde. Das Stereo-Symbol rechts folgt der tatsächlichen Mono-Erkennung des Audiosignals, kurze Schwankungen unter einer halben Sekunde ändern die Anzeige nicht.

Bricht ein Stream ab, zeigt die Infozeile **Stream unterbrochen**. Das Radio startet den Sender dann selbst neu, zuerst nach wenigen Sekunden, danach alle 30 Sekunden, bis er wieder spielt.

### Lautstärke und Klang

Der Lautstärkeknopf reicht von 0 bis 100 und reagiert auf eine Drehbewegung am äußeren Bereich. Die Markierung folgt dabei Deinem Finger. Ein Tipp in die Mitte schaltet stumm beziehungsweise hebt die Stummschaltung auf. Auch beim Herunterdrehen auf Lautstärke null erscheint das Mute-Symbol und die Visualisierungen gehen auf null. Durch Hochdrehen wird die Wiedergabe wieder hörbar, sofern sie nicht zusätzlich per Tipp stummgeschaltet wurde. Ist ein Bluetooth-Kopfhörer verbunden, regelt der Knopf dessen Lautstärke.

Balance (-16 bis 16) sowie Tiefen, Mitten und Höhen (je -12 bis 12 dB) stellst Du durch Ziehen der Schieberegler ein. Die Balance macht die jeweils andere Seite leiser, am Anschlag um 16 dB. Hältst Du den Knopf eines Reglers etwa 0,8 Sekunden ruhig gedrückt, springt nur dieser Regler auf die Mittellinie (Balance 0 oder 0 dB). Bei welchen Frequenzen die drei Klangregler ansetzen, legst Du unter [Einstellungen -> Klang](Bedienung.md#klang) fest. Sendernamen, Streamadressen und Favoriten pflegst Du in der [Weboberfläche](Weboberfläche.md#radiosteuerung-und-senderpflege).

[![Lautstärke null im Radio](bilder/bedienung/radio-lautstaerke-null-klein.png)](bilder/bedienung/radio-lautstaerke-null.png)

Die Taste mit dem **Kreispfeil** öffnet die Rückfrage **ZURÜCKSETZEN?**. Mit **weiter** gehen Lautstärke (auf 30), Balance, Klangregler und die Varianten der Visualisierungen auf ihre Grundeinstellung zurück, **abbruch** lässt alles, wie es ist. Die Taste nicht mit dem normalen Beenden verwechseln.

### Favoriten und Sleep-Timer

Der Stern öffnet **FAVORITEN** mit bis zu zehn markierten Sendern. Ein Tipp startet den Sender, **abbruch** schließt den Dialog. Welche Sender Favoriten sind, legst Du in der [Weboberfläche](Weboberfläche.md#radiosteuerung-und-senderpflege) fest.

Ein kurzer Tipp auf das Haus unten rechts beendet die Wiedergabe sofort und führt zurück ins Hauptmenü. Hältst Du das Haus mindestens **0,8 Sekunden** gedrückt, öffnet sich schon bei aufliegendem Finger der **SLEEP-TIMER** mit **5, 15, 25, 45 und 60 Minuten**. Das anschließende Loslassen löst nichts weiter aus. Rutschst Du vorher vom Haus ab, passiert nichts. Auch das Haus im Dialog beendet die Wiedergabe und führt ins Hauptmenü. **abbruch** schließt den Dialog. Nach Auswahl einer Zeit läuft die Wiedergabe bis zum Ablauf weiter. Rechts neben der Digitaluhr zeigen ein Balken und darunter die Restzeit in Minuten und Sekunden, wie lange noch. Mit dem Goniometer zeigt die Analoguhr die Restzeit als Kreissegment. Ein laufender Timer lässt sich im selben Dialog mit **stopp** beenden. Ist die Zeit abgelaufen, endet die Wiedergabe und das Tab5 schaltet sich aus. Ein kurzer Druck auf die [Ein-/Aus-Taste](Bedienung.md#ein--und-ausschalten) schaltet es wieder ein, eine Berührung des Displays weckt es dann nicht. Der Favoritendialog schließt sich nach zehn Sekunden ohne Berührung von selbst, der Sleep-Timer zehn Sekunden nach dem Öffnen.

## Alle acht Visualisierungen

**Im Visualisierungsbereich waagerecht wischen**, um den Modus zu wechseln. **Länger als etwa eine Sekunde drücken**, um innerhalb des Modus die zweite Darstellung auszuwählen. Alle acht Modi bieten zwei Varianten:

- **Analoges VU-Meter:** zwei Zeigerinstrumente mit klassischer oder grüner Skala.
- **Digitales VU-Meter:** Leuchtbalken in Grün oder mit einem Farbverlauf von Grün bis Rot.
- **Spektrumanalysator:** 63 Frequenzbänder in Grün oder im Farbverlauf.
- **Wellenform:** eine fortlaufende Zeitspur der letzten gut fünf Sekunden, beide Kanäle übereinander oder getrennt, links oben und rechts unten.
- **Goniometer:** die Stereofigur mit Pegelbalken und kleiner Uhr. Die zweite Variante färbt nur die Pegelbalken von Grün bis Rot, die Figur bleibt einfarbig.
- **Mittiges Spektrum:** von der Mitte nach oben und unten wachsende Bänder in zwei Farbgebungen.
- **Wasserfall:** das Spektrum als laufendes Farbbild in zwei Farbgebungen.
- **Nordlicht:** wehende Lichtschleier, kühl oder warm.

Das gilt im Radio und im SD-Player, beide teilen sich Modus und Varianten. Die Galerie zeigt echte Aufnahmen der laufenden Wiedergabe mit Lautstärke 1. Ein Klick auf das Vorschaubild öffnet die volle Displayaufnahme.

| Modus | Erste Variante | Zweite Variante |
| --- | --- | --- |
| Analoges VU-Meter | [![Analoges VU-Meter, erste Variante](bilder/bedienung/radio-visualizer-analog-a-klein.png)](bilder/bedienung/radio-visualizer-analog-a.png) | [![Analoges VU-Meter, zweite Variante](bilder/bedienung/radio-visualizer-analog-b-klein.png)](bilder/bedienung/radio-visualizer-analog-b.png) |
| Digitales VU-Meter | [![Digitales VU-Meter, erste Variante](bilder/bedienung/radio-visualizer-digital-a-klein.png)](bilder/bedienung/radio-visualizer-digital-a.png) | [![Digitales VU-Meter, zweite Variante](bilder/bedienung/radio-visualizer-digital-b-klein.png)](bilder/bedienung/radio-visualizer-digital-b.png) |
| Spektrumanalysator | [![Spektrumanalysator, erste Variante](bilder/bedienung/radio-visualizer-spektrum-a-klein.png)](bilder/bedienung/radio-visualizer-spektrum-a.png) | [![Spektrumanalysator, zweite Variante](bilder/bedienung/radio-visualizer-spektrum-b-klein.png)](bilder/bedienung/radio-visualizer-spektrum-b.png) |
| Wellenform | [![Wellenform, erste Variante](bilder/bedienung/radio-visualizer-welle-a-klein.png)](bilder/bedienung/radio-visualizer-welle-a.png) | [![Wellenform, zweite Variante](bilder/bedienung/radio-visualizer-welle-b-klein.png)](bilder/bedienung/radio-visualizer-welle-b.png) |
| Goniometer | [![Goniometer, erste Variante](bilder/bedienung/radio-visualizer-goniometer-a-klein.png)](bilder/bedienung/radio-visualizer-goniometer-a.png) | [![Goniometer, zweite Variante](bilder/bedienung/radio-visualizer-goniometer-b-klein.png)](bilder/bedienung/radio-visualizer-goniometer-b.png) |
| Mittiges Spektrum | [![Mittiges Spektrum, erste Variante](bilder/bedienung/radio-visualizer-mittig-a-klein.png)](bilder/bedienung/radio-visualizer-mittig-a.png) | [![Mittiges Spektrum, zweite Variante](bilder/bedienung/radio-visualizer-mittig-b-klein.png)](bilder/bedienung/radio-visualizer-mittig-b.png) |
| Wasserfall | [![Wasserfall, erste Variante](bilder/bedienung/radio-visualizer-wasserfall-a-klein.png)](bilder/bedienung/radio-visualizer-wasserfall-a.png) | [![Wasserfall, zweite Variante](bilder/bedienung/radio-visualizer-wasserfall-b-klein.png)](bilder/bedienung/radio-visualizer-wasserfall-b.png) |
| Nordlicht | [![Nordlicht, erste Variante](bilder/bedienung/radio-visualizer-nordlicht-a-klein.png)](bilder/bedienung/radio-visualizer-nordlicht-a.png) | [![Nordlicht, zweite Variante](bilder/bedienung/radio-visualizer-nordlicht-b-klein.png)](bilder/bedienung/radio-visualizer-nordlicht-b.png) |

Die Anzeigen folgen den Audiodaten. Bei angehaltener Wiedergabe, Stummschaltung oder sehr leisem Signal sind entsprechend wenige Ausschläge sichtbar. Während der Zeiger zu einem neuen Sender fährt, ruhen die Anzeigen.

## Vier magische Augen

Ein langer Druck auf das magische Auge oben rechts schaltet reihum durch **EM11, EM34, EM80 und EM84**. Dieselbe Wahl gibt es unter [Einstellungen -> Anzeige](Bedienung.md#anzeige-thema-und-bildschirm). Es ist eine grafische Nachbildung, keine zusätzliche Röhre.

Beim Senderwechsel begleitet das magische Auge die Zeigerfahrt. Sobald der Zeiger seine Zielposition erreicht hat, zeigt es die aktuelle WLAN-Signalstärke an: Je stärker das Signal, desto weiter schließt sich das Auge beziehungsweise wächst das Leuchtband. Der Wert wird etwa jede Sekunde aktualisiert, sodass auch Empfangsschwankungen bei laufendem Sender sichtbar werden. Ohne WLAN-Verbindung zeigt das Auge den minimalen Ausschlag. Angezeigt wird die Funkverbindung zum WLAN-Router.

| WLAN-Signalstärke | Ausschlag des magischen Auges |
| --- | --- |
| -55 dBm oder stärker | Vollständig geschlossen, 100 Prozent |
| -70 dBm | Halber Ausschlag, 50 Prozent |
| -85 dBm oder schwächer | Vollständig offen, 0 Prozent |

Zwischen diesen Werten ändert sich der Ausschlag stufenlos. Die vier Bauformen behalten ihre jeweils typische Darstellung.

| EM11 | EM34 | EM80 | EM84 |
| --- | --- | --- | --- |
| [![EM11](bilder/bedienung/radio-auge-1-klein.png)](bilder/bedienung/radio-auge-1.png) | [![EM34](bilder/bedienung/radio-auge-2-klein.png)](bilder/bedienung/radio-auge-2.png) | [![EM80](bilder/bedienung/radio-auge-3-klein.png)](bilder/bedienung/radio-auge-3.png) | [![EM84](bilder/bedienung/radio-auge-4-klein.png)](bilder/bedienung/radio-auge-4.png) |

## SD-Player

Der SD-Player verbindet eine animierte Kassette, Coveranzeige, Titelinformationen und eine scrollbare Titelliste. Die fünf Tasten unter der Kassette stehen für vorherigen Titel, Wiedergabe, Pause, Stop und nächsten Titel. Der Fortschritt zeigt verstrichene und gesamte Spielzeit des laufenden Titels. Ein Tipp in die Titelliste startet den betreffenden Titel. Radio und SD-Player spielen nie gleichzeitig: Startet der eine, stoppt der andere.

| Laufende Wiedergabe mit Cover | Pause | Noch keine Titel |
| --- | --- | --- |
| [![SD-Player mit Cover](bilder/bedienung/sdplayer-cover-wiedergabe-klein.png)](bilder/bedienung/sdplayer-cover-wiedergabe.png) | [![SD-Player pausiert](bilder/bedienung/sdplayer-pause-klein.png)](bilder/bedienung/sdplayer-pause.png) | [![Leere Titelliste](bilder/bedienung/sdplayer-uebersicht-klein.png)](bilder/bedienung/sdplayer-uebersicht.png) |

Der SD-Player spielt Dateien mit den Endungen **MP3, AAC, M4A, FLAC, OGG und WAV**, WAV auch mit 24 Bit und 96 kHz. Die Karte steckt im microSD-Kartenleser des Tab5 und wird beim Start eingebunden. Sie muss mit FAT32 formatiert sein, exFAT kann die Firmware nicht lesen. Karten ab 64 GB sind ab Werk meist mit exFAT formatiert und müssen vorher am Rechner auf FAT32 umformatiert werden. RetroRadioTab5 selbst formatiert eine Karte nie, auch nicht bei einem Lesefehler.

### Musik auswählen

Das **Ordnersymbol** öffnet die Dateiauswahl. Ein kurzer Tipp öffnet einen Ordner, **..** führt eine Ebene zurück. Dateien beziehungsweise ein ganzer Ordner lassen sich durch längeres Drücken auswählen, auch mehrere nacheinander. Die Auswahl wird unten zusammengefasst. **ok** übernimmt sie in die Titelliste, **abbruch** schließt den Dialog ohne Übernahme. Bereits enthaltene Dateien werden beim Hinzufügen übersprungen.

| Dateiauswahl | Musikordner | Albumordner | Ordner ausgewählt |
| --- | --- | --- | --- |
| [![Dateiauswahl](bilder/bedienung/sdplayer-dateiauswahl-klein.png)](bilder/bedienung/sdplayer-dateiauswahl.png) | [![Musikordner](bilder/bedienung/sdplayer-musikordner-klein.png)](bilder/bedienung/sdplayer-musikordner.png) | [![Albumordner](bilder/bedienung/sdplayer-albumauswahl-klein.png)](bilder/bedienung/sdplayer-albumauswahl.png) | [![Ausgewählter Ordner](bilder/bedienung/sdplayer-ordner-ausgewaehlt-klein.png)](bilder/bedienung/sdplayer-ordner-ausgewaehlt.png) |

Ein ausgewählter Ordner bringt seine Titel nach Namen sortiert mit, danach die seiner Unterordner. Die Titelliste fasst höchstens 300 Einträge, gesammelt wird bis 20 Ordnerebenen tief. Wird eine Grenze erreicht, meldet der Dialog **Auswahlgrenze erreicht**. Verwaltungsdateien von Windows und macOS, etwa `._Titel.mp3`, `.DS_Store` oder `System Volume Information`, blendet die Dateiauswahl aus.

Die Titel werden über die Wiedergabetaste gestartet. Der **Papierkorb** entfernt nach der Rückfrage **LISTE LEEREN?** die Titelliste, nicht die Musikdateien auf der SD-Karte. Ein kurzer Tipp auf das Haus unten rechts beendet wie im Radio die Wiedergabe und führt ins Hauptmenü, Halten ab **0,8 Sekunden** öffnet den Sleep-Timer. Lautstärke, Balance, Klang, der **Kreispfeil** zum Zurücksetzen und Visualisierungswechsel funktionieren wie im Radio.

Die Abbildungen zeigen vorhandene Musikdateien und ein Cover zur Demonstration. Titel, Künstlernamen und Coverabbildungen dienen als Beispiele, Musikdateien sind nicht Bestandteil des Repositorys.

[![Lautstärke null im SD-Player](bilder/bedienung/sdplayer-lautstaerke-null-klein.png)](bilder/bedienung/sdplayer-lautstaerke-null.png)

### Wiedergabe wiederholen

Die Farbe der Play-Taste zeigt den gewählten Modus. Die Farben gelten für das Thema Retro, die anderen Themen verwenden eigene Töne.

| Farbe | Modus | Bedienung |
| --- | --- | --- |
| Orange | Normal | Die Liste wird einmal abgespielt. |
| Grün | Aktuellen Titel wiederholen | Während normaler laufender Wiedergabe kurz auf Play tippen. |
| Rot | Gesamte Wiedergabeliste wiederholen | Play mindestens 0,8 Sekunden halten und loslassen. |

Ein kurzer Druck auf Play während laufender Wiedergabe mit aktiver Wiederholung schaltet zurück auf normal, ohne dass der Titel neu beginnt. Pause, Titelsprünge und die Wahl eines Titels in der Liste behalten den Modus. Play setzt eine Pause mit dem gewählten Modus fort. **Stop**, der **Papierkorb** und das Verlassen des Players schalten die Wiederholung aus. Die Listenwiederholung umfasst auch eine Wiedergabeliste mit Titeln aus mehreren Ordnern. Die Wahl wird nicht gespeichert.

### Zufallswiedergabe

Das Symbol mit den zwei gekreuzten Pfeilen links neben dem Ordnersymbol schaltet die Zufallswiedergabe ein. Sie braucht keine Auswahl: Der SD-Player sucht sich auf der ganzen Karte einen zufälligen Titel, hängt ihn unten an die Titelliste und spielt ihn sofort. Dafür wählt er von der obersten Ebene aus Ordner für Ordner zufällig, bis er auf einen Titel trifft, und liest nur die Ordner auf diesem Weg. Auch eine große Karte mit tausenden Titeln braucht deshalb keinen langen Suchlauf. Während ein Titel läuft, steht der nächste schon bereit. Eingeschaltet leuchtet das Symbol im Thema Retro orange.

Die bisherige Titelliste bleibt stehen, die zufälligen Titel kommen darunter. Mit den Buttons für vorherigen und nächsten Titel geht es durch die schon gespielten Titel, am Ende der Liste wird neu gewählt. Ein Titel, der bereits in der Liste steht, kommt erst wieder an die Reihe, wenn sich kein neuer mehr findet. Lässt sich ein Titel nicht abspielen, geht es mit dem nächsten weiter, nach fünf solchen Titeln in Folge endet die Zufallswiedergabe. Findet sie gar keinen Titel, meldet sie **Keine Titel**.

Ein zweiter Tipp auf das Symbol, **Stop**, der **Papierkorb** und das Verlassen des Players schalten die Zufallswiedergabe aus. Die Wahl wird nicht gespeichert. Die Titelwiederholung wirkt auch hier und wiederholt den laufenden Titel.

Jeder Eintrag einer Ordnerebene hat dieselbe Chance. Titel in kleinen Ordnern kommen deshalb etwas öfter an die Reihe als Titel in großen. Ordner mit mehr als 300 Titeln überspringt die Zufallswiedergabe.

### Ordnercover und Bildgrenzen

Lege ein JPEG-Bild mit dem Namen **`folder.jpg`** in denselben Ordner wie die Musiktitel. Es hat Vorrang vor dem eingebetteten Cover und gilt für alle Titel dieses Ordners. Groß- und Kleinschreibung sind beliebig, beispielsweise funktioniert auch `Folder.JPG`. Eine `folder.png` wird nicht als Ordnerbild gesucht.

Fehlt das Ordnerbild oder ist es zu groß, beschädigt oder nicht ladbar, versucht der Player das eingebettete Cover. Ist auch dieses nicht nutzbar, erscheint der Platzhalter. Dafür wird kein Fehlerdialog geöffnet und die Wiedergabe nicht angehalten.

| Eigenschaft | Grenze oder Verhalten |
| --- | --- |
| Bildgröße | Höchstens 1 MB pro Bilddatei oder eingebettetem Cover. Die Größe der gesamten Musikdatei ist dafür unerheblich. |
| Eingebettetes Cover | JPEG oder PNG, ein PNG höchstens 500 x 500 Pixel. |
| Darstellung | 345 x 330 Pixel, ohne Verzerrung skaliert, überstehende Ränder werden mittig beschnitten. |

### Kassetten wechseln

Ein Tipp auf die Kassette wechselt zur nächsten der acht Gestaltungen. Die Wickel und Naben werden bei der Wiedergabe animiert. Die Bandwickel zeigen den Fortschritt der gesamten Wiedergabeliste. Jeder Titel belegt dabei einen gleich großen Anteil, hinzu kommt der laufende Fortschritt des aktuellen Titels. Am Listenende ist das Band vollständig rechts aufgewickelt. Die Wickel zeigen daher keine genaue Restspielzeit an. Die Gestaltung ändert nicht die Musikauswahl.

| Variante 1 | Variante 2 | Variante 3 | Variante 4 |
| --- | --- | --- | --- |
| [![Kassette 1](bilder/bedienung/sdplayer-kassette-1-klein.png)](bilder/bedienung/sdplayer-kassette-1.png) | [![Kassette 2](bilder/bedienung/sdplayer-kassette-2-klein.png)](bilder/bedienung/sdplayer-kassette-2.png) | [![Kassette 3](bilder/bedienung/sdplayer-kassette-3-klein.png)](bilder/bedienung/sdplayer-kassette-3.png) | [![Kassette 4](bilder/bedienung/sdplayer-kassette-4-klein.png)](bilder/bedienung/sdplayer-kassette-4.png) |

| Variante 5 | Variante 6 | Variante 7 | Variante 8 |
| --- | --- | --- | --- |
| [![Kassette 5](bilder/bedienung/sdplayer-kassette-5-klein.png)](bilder/bedienung/sdplayer-kassette-5.png) | [![Kassette 6](bilder/bedienung/sdplayer-kassette-6-klein.png)](bilder/bedienung/sdplayer-kassette-6.png) | [![Kassette 7](bilder/bedienung/sdplayer-kassette-7-klein.png)](bilder/bedienung/sdplayer-kassette-7.png) | [![Kassette 8](bilder/bedienung/sdplayer-kassette-8-klein.png)](bilder/bedienung/sdplayer-kassette-8.png) |

## Dateien übertragen und Lautsprecher abschalten

Musik kann über einen Kartenleser auf die SD-Karte kopiert werden. Bei eingelegter Karte stehen zusätzlich die [Web-Dateiverwaltung und FTP](Weboberfläche.md#dateien-auf-der-sd-karte) zur Verfügung. Solange Dateimanager oder FTP auf die Karte zugreifen, startet der SD-Player keine Wiedergabe und meldet **Anforderung nicht angenommen**. Über **Einstellungen -> Klang -> Lautsprecher** schaltest Du den Ton ganz ab, ein eingesteckter Kopfhörer bringt den Ton an die Buchse statt an den Lautsprecher.

[RetroRadioTab5](../README.md) > [Dokumentation](../README.md#dokumentation) > Radio und Musik
