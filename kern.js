/** Prüf- und Auswahlregeln des Web-Flashers. Ohne Gerät und ohne Seite benutzbar, damit sie sich einzeln testen lassen. */

export const CHIP_NAME = "ESP32-P4";
export const MANIFEST_FORMAT = 1;
export const DATEI_BOOTLOADER = "bootloader.bin";
export const DATEI_TABELLE = "partitions.bin";
export const DATEI_FIRMWARE = "firmware.bin";
export const SEKTOR = 0x1000; // Schreibadressen liegen auf Flash-Sektorgrenzen, die Partitionstabelle belegt einen Sektor
const ABBILD_MAGIC = 0xe9; // erstes Byte eines ESP-Abbilds (Bootloader, Anwendung)
const ABBILD_CHIP_ID = 18; // Kennung des ESP32-P4 im Abbildkopf
const ABBILD_KOPF_BYTES = 24;
const EINTRAG_BYTES = 32; // ein Eintrag der Partitionstabelle
const EINTRAG_MAGIC = 0x50aa;
const PRUEFSUMMEN_MAGIC = 0xebeb; // Abschlusseintrag mit der MD5-Summe der Einträge davor
const TYP_APP = 0;
const TYP_DATEN = 1;

/** USB-Kennung des USB-Serial-JTAG im ESP32-P4, dieselbe wie im geprüften Upload. */
export const TAB5_KENNUNGEN = [{ usbVendorId: 0x303a, usbProductId: 0x1001 }];

/** Fehler mit Textschlüssel für die Oberfläche. werte füllt die Platzhalter des Textes. */
export class FlasherFehler extends Error {
  constructor(schluessel, werte = {}) {
    super(schluessel);
    this.name = "FlasherFehler";
    this.schluessel = schluessel;
    this.werte = werte;
  }
}

function ganzzahl(wert, minimum = 0) {
  return Number.isInteger(wert) && wert >= minimum;
}

function hexText(wert, stellen) {
  return typeof wert === "string" && wert.length === stellen && /^[0-9a-f]+$/.test(wert);
}

function hex(bytes) {
  return Array.from(bytes, (byte) => byte.toString(16).padStart(2, "0")).join("");
}

/** Ein Pfad im Manifest bleibt unterhalb des Manifestordners: relativ, ohne Schema, ohne "..". */
function pfadErlaubt(pfad) {
  return typeof pfad === "string" && pfad.length > 0 && !/^[\/\\]|[:\\]|(^|\/)\.\.(\/|$)/.test(pfad);
}

export const FIREFOX_AB = 160; // älteste Firefox-Version, mit der der Ablauf an einem Gerät geprüft ist

/**
 * Ob der Browser auf einem Smartphone oder Tablet läuft. Auf Android-Tablets kann mobile in navigator.userAgentData false sein, deshalb zählt zusätzlich die Browserkennung. In der Desktopansicht gibt sich ein Android-Browser als Rechner aus und wird nicht erkannt.
 * @param {{mobile?: boolean} | undefined} daten navigator.userAgentData, undefined in Browsern ohne diese Schnittstelle
 * @param {string} kennung navigator.userAgent
 * @returns {boolean} true für Smartphone oder Tablet
 */
export function istMobil(daten, kennung) {
  return daten?.mobile === true || /Android|iPhone|iPad|iPod/i.test(kennung);
}

/**
 * Ob der Browser für den Web-Flasher freigegeben ist. Freigegeben sind Browser auf Chromium-Grundlage (Chrome, Edge, Opera) und Firefox ab FIREFOX_AB am Rechner. Andere Browser und ältere Firefox-Versionen bleiben gesperrt, auch wenn sie Web Serial anbieten, ebenso Smartphones und Tablets: Mit ihnen ist der Ablauf nicht geprüft.
 * @param {{serial: boolean, marken: string[] | null, mobil: boolean, firefox: number | null}} merkmale Web Serial vorhanden, Markennamen aus navigator.userAgentData (null, wenn der Browser sie nicht nennt), mobiles Gerät, Hauptversion von Firefox (null in anderen Browsern)
 * @returns {string | null} Textschlüssel des Hinweises, null für einen freigegebenen Browser
 */
export function pruefeBrowser({ serial, marken, mobil, firefox }) {
  if (!serial) return "browser.fehlt";
  if (mobil) return "browser.ungeprueft";
  if (marken?.includes("Chromium")) return null;
  if (typeof firefox === "number" && firefox >= FIREFOX_AB) return null;
  return "browser.ungeprueft";
}

/**
 * Ob ein gewählter Anschluss der USB-Serial-JTAG eines Tab5 sein kann. Alles andere wird nicht geöffnet: USB-Seriell-Wandler wie der CH9102F am Bluetooth-Sender, Espressif-Boards mit anderer Kennung und Anschlüsse ohne USB-Kennung.
 * @param {{usbVendorId?: number, usbProductId?: number} | null | undefined} info Rückgabe von SerialPort.getInfo()
 */
export function istTab5Anschluss(info) {
  return TAB5_KENNUNGEN.some((kennung) => kennung.usbVendorId === info?.usbVendorId && kennung.usbProductId === info?.usbProductId);
}

/**
 * Prüft ein geladenes Manifest und gibt es unverändert zurück.
 * Verlangt genau die Felder, die beim Zusammenstellen der Seite geschrieben werden. Revisionen stehen wie bei esptool als Haupt * 100 + Neben.
 * @throws {FlasherFehler} fehler.manifest mit dem Grund in werte.grund
 */
export function pruefeManifest(manifest) {
  const ablehnen = (grund) => {
    throw new FlasherFehler("fehler.manifest", { grund });
  };
  if (manifest === null || typeof manifest !== "object") ablehnen("kein Objekt");
  if (manifest.format !== MANIFEST_FORMAT) ablehnen("unbekanntes Format");
  if (manifest.chip !== CHIP_NAME) ablehnen("anderer Chip");
  for (const feld of ["version", "datum", "quelle"]) {
    if (typeof manifest[feld] !== "string" || manifest[feld] === "") ablehnen(`${feld} fehlt`);
  }
  if (!/^https:\/\//.test(manifest.quelle)) ablehnen("quelle ist keine https-Adresse");
  const flash = manifest.flash_groesse;
  if (!ganzzahl(flash, SEKTOR) || flash % SEKTOR !== 0) ablehnen("flash_groesse");
  if (!Array.isArray(manifest.fassungen) || manifest.fassungen.length === 0) ablehnen("keine Fassungen");
  const bereiche = [];
  for (const fassung of manifest.fassungen) {
    if (typeof fassung.umgebung !== "string" || fassung.umgebung === "") ablehnen("umgebung fehlt");
    if (!ganzzahl(fassung.revision_von) || !ganzzahl(fassung.revision_bis, fassung.revision_von)) ablehnen(`Revisionsbereich von ${fassung.umgebung}`);
    if (bereiche.some(([von, bis]) => fassung.revision_von <= bis && von <= fassung.revision_bis)) ablehnen("Revisionsbereiche überschneiden sich");
    bereiche.push([fassung.revision_von, fassung.revision_bis]);
    if (!Array.isArray(fassung.dateien)) ablehnen(`keine Dateien in ${fassung.umgebung}`);
    // Genau diese drei, in Schreibreihenfolge. Die Seite wählt daraus je Weg aus, was sie schreibt.
    if (fassung.dateien.map((datei) => datei?.name).join() !== [DATEI_BOOTLOADER, DATEI_TABELLE, DATEI_FIRMWARE].join()) ablehnen(`Dateien von ${fassung.umgebung}`);
    let ende = 0;
    for (const datei of fassung.dateien) {
      if (!pfadErlaubt(datei.pfad)) ablehnen(`Pfad von ${datei.name}`);
      if (!ganzzahl(datei.adresse) || datei.adresse % SEKTOR !== 0) ablehnen(`Adresse von ${datei.name}`);
      // Vielfache von 4: esptool-js füllt sonst mit 0xFF auf, und die Prüfsumme der Datei gälte nicht mehr für den Flash.
      if (!ganzzahl(datei.groesse, 1) || datei.groesse % 4 !== 0) ablehnen(`Größe von ${datei.name}`);
      if (!hexText(datei.sha256, 64) || !hexText(datei.md5, 32)) ablehnen(`Prüfsumme von ${datei.name}`);
      if (datei.adresse < ende) ablehnen(`${datei.name} überschneidet die Datei davor`);
      ende = datei.adresse + datei.groesse;
      if (ende > flash) ablehnen(`${datei.name} reicht über den Flash hinaus`);
    }
    if (!Array.isArray(fassung.loeschen)) ablehnen(`loeschen fehlt in ${fassung.umgebung}`);
    for (const bereich of fassung.loeschen) {
      if (typeof bereich.name !== "string" || bereich.name === "") ablehnen("Name eines Löschbereichs fehlt");
      if (!ganzzahl(bereich.adresse) || bereich.adresse % SEKTOR !== 0) ablehnen(`Adresse von ${bereich.name}`);
      if (!ganzzahl(bereich.groesse, SEKTOR) || bereich.groesse % SEKTOR !== 0 || bereich.adresse + bereich.groesse > flash) ablehnen(`Größe von ${bereich.name}`);
      if (!hexText(bereich.md5, 32)) ablehnen(`Prüfsumme von ${bereich.name}`);
      if (fassung.dateien.some((datei) => bereich.adresse < datei.adresse + datei.groesse && datei.adresse < bereich.adresse + bereich.groesse)) ablehnen(`${bereich.name} überschneidet eine Datei`);
    }
    if (!Array.isArray(fassung.fruehere_app)) ablehnen(`fruehere_app fehlt in ${fassung.umgebung}`);
    for (const app of fassung.fruehere_app) {
      if (!ganzzahl(app?.adresse) || !ganzzahl(app?.groesse, 1)) ablehnen("frühere App-Partition");
    }
  }
  return manifest;
}

/** Die Fassung, deren Revisionsbereich die Chiprevision (Haupt * 100 + Neben) enthält, sonst null. */
export function waehleFassung(manifest, revision) {
  return manifest.fassungen.find((fassung) => fassung.revision_von <= revision && revision <= fassung.revision_bis) ?? null;
}

/**
 * Liest eine ESP-IDF-Partitionstabelle mit denselben Regeln wie der geprüfte Upload: Einträge bis zum Abschlusseintrag, dessen MD5-Summe stimmen muss, keine doppelten Namen, keine Überschneidung, alle Partitionen hinter der Tabelle und innerhalb des Flash.
 * @param {Uint8Array} daten Tabelle oder der Sektor, in dem sie liegt
 * @param {number} tabellenAdresse Adresse der Tabelle im Flash
 * @param {number} flashGroesse Größe des Flash in Bytes
 * @returns {{name: string, typ: number, subtyp: number, adresse: number, groesse: number, flags: number}[] | null} null für eine fehlende, unvollständige oder beschädigte Tabelle
 */
export function lesePartitionen(daten, tabellenAdresse, flashGroesse) {
  const sicht = new DataView(daten.buffer, daten.byteOffset, daten.byteLength);
  const eintraege = [];
  for (let position = 0; position + EINTRAG_BYTES <= daten.length; position += EINTRAG_BYTES) {
    const magic = sicht.getUint16(position, true);
    if (magic === PRUEFSUMMEN_MAGIC) {
      const summe = hex(daten.subarray(position + 16, position + EINTRAG_BYTES));
      return eintraege.length > 0 && summe === md5Hex(daten.subarray(0, position)) ? eintraege : null;
    }
    if (magic !== EINTRAG_MAGIC) return null;
    const namensfeld = daten.subarray(position + 12, position + 28);
    const ende = namensfeld.indexOf(0);
    const zeichen = Array.from(ende < 0 ? namensfeld : namensfeld.subarray(0, ende));
    if (zeichen.some((byte) => byte > 0x7f)) return null;
    const eintrag = { name: String.fromCharCode(...zeichen), typ: daten[position + 2], subtyp: daten[position + 3], adresse: sicht.getUint32(position + 4, true), groesse: sicht.getUint32(position + 8, true), flags: sicht.getUint32(position + 28, true) };
    if (eintrag.groesse === 0 || eintrag.adresse < tabellenAdresse + SEKTOR || eintrag.adresse + eintrag.groesse > flashGroesse) return null;
    if (eintraege.some((anderer) => anderer.name === eintrag.name || (eintrag.adresse < anderer.adresse + anderer.groesse && anderer.adresse < eintrag.adresse + eintrag.groesse))) return null;
    eintraege.push(eintrag);
  }
  return null;
}

function gleichePartition(a, b) {
  return a.typ === b.typ && a.subtyp === b.subtyp && a.adresse === b.adresse && a.groesse === b.groesse && a.flags === b.flags;
}

/**
 * Ob die Tabelle im Gerät das Layout dieser Firmware ist. Nur dann ist es ein Update, bei dem Bootloader und alle Daten bleiben: dieselben Partitionsnamen, jede Datenpartition unverändert, die App-Partition wie in der neuen Tabelle oder an einer der früheren Lagen.
 * @param {object[] | null} alt Einträge aus dem Gerät, null für eine nicht lesbare Tabelle
 * @param {object[]} neu Einträge der Tabelle dieser Firmware
 * @param {{adresse: number, groesse: number}[]} fruehereApp frühere Lagen der App-Partition, die ebenfalls als Update gelten
 */
export function istBekanntesLayout(alt, neu, fruehereApp) {
  if (alt === null || alt.length !== neu.length) return false;
  return neu.every((eintrag) => {
    const vorhanden = alt.find((anderer) => anderer.name === eintrag.name);
    if (vorhanden === undefined) return false;
    if (gleichePartition(vorhanden, eintrag)) return true;
    return eintrag.typ === TYP_APP && fruehereApp.some((app) => gleichePartition(vorhanden, { ...eintrag, adresse: app.adresse, groesse: app.groesse }));
  });
}

/**
 * Prüft, dass die Dateien und Löschbereiche einer Fassung in die Tabelle passen, die mitgeschrieben wird: Bootloader vor der Tabelle, Tabelle in ihrem Sektor, Firmware in der einzigen App-Partition, gelöscht werden nur ganze Datenpartitionen.
 * @param {object} fassung Fassung aus dem Manifest
 * @param {object[] | null} neu Einträge aus partitions.bin dieser Fassung
 * @throws {FlasherFehler} fehler.manifest mit dem Grund in werte.grund
 */
export function pruefeLayout(fassung, neu) {
  const ablehnen = (grund) => {
    throw new FlasherFehler("fehler.manifest", { grund });
  };
  if (neu === null) ablehnen("partitions.bin ist keine gültige Partitionstabelle");
  const [bootloader, tabelle, firmware] = fassung.dateien;
  if (bootloader.adresse + bootloader.groesse > tabelle.adresse) ablehnen("bootloader.bin reicht in die Partitionstabelle");
  if (tabelle.groesse > SEKTOR) ablehnen("partitions.bin ist größer als ein Sektor");
  const apps = neu.filter((eintrag) => eintrag.typ === TYP_APP);
  if (apps.length !== 1 || firmware.adresse !== apps[0].adresse || firmware.groesse > apps[0].groesse) ablehnen("firmware.bin passt nicht in die App-Partition");
  for (const bereich of fassung.loeschen) {
    if (!neu.some((eintrag) => eintrag.typ === TYP_DATEN && eintrag.name === bereich.name && eintrag.adresse === bereich.adresse && eintrag.groesse === bereich.groesse)) ablehnen(`${bereich.name} ist keine Datenpartition der Tabelle`);
  }
}

/** Partitionen als eine Zeile für das Protokoll, etwa "nvs@0x9000/0x6000, factory@0x520000/0xae0000". */
export function beschreibeTabelle(eintraege) {
  return eintraege === null ? "nicht lesbar" : eintraege.map((eintrag) => `${eintrag.name}@0x${eintrag.adresse.toString(16)}/0x${eintrag.groesse.toString(16)}`).join(", ");
}

/**
 * Liest Chipkennung und Revisionsbereich aus dem Kopf eines ESP-Abbilds.
 * @param {Uint8Array} daten
 * @returns {{chipId: number, revisionVon: number, revisionBis: number} | null} null für Dateien ohne Abbildkopf wie die Partitionstabelle
 */
export function leseAbbildkopf(daten) {
  if (daten.length < ABBILD_KOPF_BYTES || daten[0] !== ABBILD_MAGIC) return null;
  const sicht = new DataView(daten.buffer, daten.byteOffset, daten.byteLength);
  return { chipId: sicht.getUint16(12, true), revisionVon: sicht.getUint16(15, true), revisionBis: sicht.getUint16(17, true) };
}

/**
 * Bricht ab, wenn ein Abbild für einen anderen Chip gebaut ist oder die Chiprevision ausschließt. Dieselbe Prüfung macht esptool vor dem Schreiben, esptool-js macht sie nicht.
 * @throws {FlasherFehler} fehler.abbild
 */
export function pruefeAbbild(daten, revision, name) {
  const kopf = leseAbbildkopf(daten);
  if (kopf === null) return;
  if (kopf.chipId !== ABBILD_CHIP_ID || revision < kopf.revisionVon || revision > kopf.revisionBis) {
    throw new FlasherFehler("fehler.abbild", { name });
  }
}

/** Chiprevision als Text, 103 wird "v1.3". */
export function formatRevision(revision) {
  return `v${Math.floor(revision / 100)}.${revision % 100}`;
}

/** MAC in Großbuchstaben mit Doppelpunkten, aus zwölf Hexziffern mit oder ohne Trennzeichen. Andere Eingaben bleiben unverändert. */
export function formatMac(mac) {
  const ziffern = String(mac).replace(/[:-]/g, "").toUpperCase();
  return /^[0-9A-F]{12}$/.test(ziffern) ? ziffern.match(/../g).join(":") : String(mac);
}

/** Größe in MB mit einer Nachkommastelle und dem Dezimalzeichen der Sprache. */
export function formatMegabyte(bytes, sprache) {
  return (bytes / (1024 * 1024)).toLocaleString(sprache, { minimumFractionDigits: 1, maximumFractionDigits: 1 });
}

/** Dateiname der Sicherung eines Werksgeräts mit der MAC als Kennung, ohne Zeichen, die ein Dateisystem ablehnt. */
export function sicherungsName(mac) {
  const kennung = String(mac ?? "").replace(/[^0-9A-Za-z]/g, "").toLowerCase();
  return `RetroRadioTab5-Werkssicherung-${kennung || "unbekannt"}.bin`;
}

/** SHA-256 als Kleinbuchstaben-Hex. Braucht die Web-Crypto-Schnittstelle, die Browser nur über https und localhost anbieten. */
export async function sha256Hex(daten) {
  return hex(new Uint8Array(await crypto.subtle.digest("SHA-256", daten)));
}

const MD5_DREHUNG = [7, 12, 17, 22, 5, 9, 14, 20, 4, 11, 16, 23, 6, 10, 15, 21]; // je Runde vier Werte, die sich wiederholen
const MD5_KONSTANTEN = new Uint32Array([
  0xd76aa478, 0xe8c7b756, 0x242070db, 0xc1bdceee, 0xf57c0faf, 0x4787c62a, 0xa8304613, 0xfd469501, 0x698098d8, 0x8b44f7af, 0xffff5bb1, 0x895cd7be, 0x6b901122, 0xfd987193, 0xa679438e, 0x49b40821,
  0xf61e2562, 0xc040b340, 0x265e5a51, 0xe9b6c7aa, 0xd62f105d, 0x02441453, 0xd8a1e681, 0xe7d3fbc8, 0x21e1cde6, 0xc33707d6, 0xf4d50d87, 0x455a14ed, 0xa9e3e905, 0xfcefa3f8, 0x676f02d9, 0x8d2a4c8a,
  0xfffa3942, 0x8771f681, 0x6d9d6122, 0xfde5380c, 0xa4beea44, 0x4bdecfa9, 0xf6bb4b60, 0xbebfbc70, 0x289b7ec6, 0xeaa127fa, 0xd4ef3085, 0x04881d05, 0xd9d4d039, 0xe6db99e5, 0x1fa27cf8, 0xc4ac5665,
  0xf4292244, 0x432aff97, 0xab9423a7, 0xfc93a039, 0x655b59c3, 0x8f0ccc92, 0xffeff47d, 0x85845dd1, 0x6fa87e4f, 0xfe2ce6e0, 0xa3014314, 0x4e0811a1, 0xf7537e82, 0xbd3af235, 0x2ad7d2bb, 0xeb86d391,
]);

/**
 * MD5 als Kleinbuchstaben-Hex. Die Web-Crypto-Schnittstelle kennt MD5 nicht, das Gerät und die Partitionstabelle rechnen aber damit: Das Hilfsprogramm im Gerät sendet nach gelesenen Daten deren MD5, und die Tabelle trägt die MD5 ihrer Einträge. Dient nur dem Erkennen von Übertragungsfehlern, nicht dem Schutz vor Manipulation.
 * @param {Uint8Array} daten
 */
export function md5Hex(daten) {
  const laenge = daten.length;
  const gefuellt = new Uint8Array((Math.floor((laenge + 8) / 64) + 1) * 64);
  gefuellt.set(daten);
  gefuellt[laenge] = 0x80;
  const sicht = new DataView(gefuellt.buffer);
  sicht.setUint32(gefuellt.length - 8, (laenge * 8) % 0x100000000, true);
  sicht.setUint32(gefuellt.length - 4, Math.floor(laenge / 0x20000000), true);
  const zustand = new Uint32Array([0x67452301, 0xefcdab89, 0x98badcfe, 0x10325476]);
  const worte = new Uint32Array(16);
  for (let block = 0; block < gefuellt.length; block += 64) {
    for (let i = 0; i < 16; i += 1) worte[i] = sicht.getUint32(block + i * 4, true);
    let [a, b, c, d] = zustand;
    for (let i = 0; i < 64; i += 1) {
      const runde = i >> 4;
      let f;
      let wort;
      if (runde === 0) {
        f = (b & c) | (~b & d);
        wort = i;
      } else if (runde === 1) {
        f = (d & b) | (~d & c);
        wort = (5 * i + 1) % 16;
      } else if (runde === 2) {
        f = b ^ c ^ d;
        wort = (3 * i + 5) % 16;
      } else {
        f = c ^ (b | ~d);
        wort = (7 * i) % 16;
      }
      const summe = (f + a + MD5_KONSTANTEN[i] + worte[wort]) | 0;
      const drehung = MD5_DREHUNG[runde * 4 + (i % 4)];
      a = d;
      d = c;
      c = b;
      b = (b + ((summe << drehung) | (summe >>> (32 - drehung)))) | 0;
    }
    zustand[0] += a;
    zustand[1] += b;
    zustand[2] += c;
    zustand[3] += d;
  }
  return hex(new Uint8Array(zustand.buffer));
}

/**
 * Gesamtfortschritt einer Übertragung zwischen 0 und 1.
 * @param {number[]} groessen Dateigrößen in Schreibreihenfolge
 * @param {number} index Datei, die gerade geschrieben wird
 * @param {number} geschrieben gesendete Bytes dieser Datei, komprimiert gezählt
 * @param {number} gesamt komprimierte Größe dieser Datei
 */
export function gesamtFortschritt(groessen, index, geschrieben, gesamt) {
  const summe = groessen.reduce((a, b) => a + b, 0);
  if (summe === 0) return 0;
  const davor = groessen.slice(0, index).reduce((a, b) => a + b, 0);
  const anteil = gesamt > 0 ? Math.min(geschrieben / gesamt, 1) : 0;
  return Math.min((davor + anteil * (groessen[index] ?? 0)) / summe, 1);
}
