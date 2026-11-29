/** Oberfläche und Ablauf des Web-Flashers: Firmwareliste laden, Gerät und seine Partitionstabelle lesen, Dateien laden und prüfen, ein Werksgerät vorher sichern, schreiben, vergleichen, neu starten. Prüfungen und Schreibschritte folgen dem geprüften Upload in scripts/flash_tab5.py. */

import { CHIP_NAME, DATEI_BOOTLOADER, DATEI_FIRMWARE, DATEI_TABELLE, FIREFOX_AB, FlasherFehler, SEKTOR, beschreibeTabelle, formatMac, formatMegabyte, formatRevision, gesamtFortschritt, istBekanntesLayout, lesePartitionen, pruefeAbbild, pruefeLayout, pruefeManifest, sha256Hex, sicherungsName, waehleFassung } from "./kern.js";
import { TEXTE, text } from "./texte.js";

const MANIFEST = "firmware/manifest.json";
const SPRACHE_SCHLUESSEL = "webflasher.sprache";
const PROTOKOLL_ZEICHEN = 200000; // ältere Zeilen fallen weg, damit die Seite bei langen Übertragungen nicht wächst
const ANSICHTEN = ["Start", "Beschaeftigt", "Ziel", "Sicherung", "Fertig", "Fehler"];

/**
 * Verbindet die Seite mit dem Gerätezugriff und zeigt die Startansicht.
 * @param {{browserHinweis: () => string | null, verbindeGeraet: (optionen: {protokoll: (text: string) => void}) => Promise<object>}} zugriff im Betrieb die Funktionen aus geraet.js, im Test eine Attrappe mit denselben Rückgaben
 */
export async function starte({ browserHinweis, verbindeGeraet }) {
  const el = (id) => document.getElementById(id);
  const manifestUrl = new URL(MANIFEST, document.baseURI);
  let sprache = waehleSprache();
  let manifest = null;
  let geraet = null;
  let fassung = null;
  let update = false; // true: Die Tabelle im Gerät ist das Layout dieser Firmware, Bootloader und Daten bleiben.
  let geladen = new Map(); // Pfad -> geprüfte Daten, gilt für eine Verbindung
  let sicherungUrl = null;
  let beschaeftigt = false;
  // Textschlüssel, wenn der Browser nicht freigegeben ist. Dann bleibt „Verbinden“ gesperrt.
  const hinweis = browserHinweis();

  function waehleSprache() {
    let gespeichert = null;
    try {
      gespeichert = localStorage.getItem(SPRACHE_SCHLUESSEL);
    } catch {
      // Ohne Speicherzugriff gilt die Sprache des Browsers.
    }
    if (gespeichert in TEXTE) return gespeichert;
    return (navigator.language || "de").toLowerCase().startsWith("de") ? "de" : "en";
  }

  /** Merkt Schlüssel und Werte am Element, damit ein Sprachwechsel auch laufende Meldungen übersetzt. */
  function setze(element, schluessel, werte = {}) {
    element.dataset.i18n = schluessel;
    element.dataset.i18nWerte = JSON.stringify(werte);
    element.textContent = text(sprache, schluessel, werte);
  }

  function uebersetze() {
    document.documentElement.lang = sprache;
    document.title = text(sprache, "seite.titel");
    for (const element of document.querySelectorAll("[data-i18n]")) {
      element.textContent = text(sprache, element.dataset.i18n, JSON.parse(element.dataset.i18nWerte || "{}"));
    }
    for (const element of document.querySelectorAll("[data-i18n-title]")) {
      element.title = text(sprache, element.dataset.i18nTitle);
    }
  }

  function zeige(ansicht) {
    for (const name of ANSICHTEN) el(`ansicht${name}`).hidden = name !== ansicht;
  }

  /** Zeigt die Ansicht mit Meldung und Balken ohne Wert. warnung blendet den Hinweis ein, Kabel und Seite in Ruhe zu lassen. */
  function zeigeBeschaeftigt(schluessel, werte, warnung) {
    el("balken").removeAttribute("value");
    el("warnung").hidden = !warnung;
    setze(el("status"), schluessel, werte);
    zeige("Beschaeftigt");
  }

  function protokoll(zeile) {
    const feld = el("protokoll");
    const inhalt = feld.textContent + zeile;
    feld.textContent = inhalt.length > PROTOKOLL_ZEICHEN ? inhalt.slice(-PROTOKOLL_ZEICHEN) : inhalt;
    feld.scrollTop = feld.scrollHeight;
  }

  function zeigeFehler(fehler) {
    if (fehler instanceof FlasherFehler) {
      if (fehler.werte.grund) protokoll(`Abbruch: ${fehler.werte.grund}\n`);
      setze(el("fehlerText"), fehler.schluessel, fehler.werte);
    } else {
      protokoll(`${fehler?.stack || fehler}\n`);
      setze(el("fehlerText"), "fehler.unbekannt", { text: String(fehler?.message || fehler) });
    }
    zeige("Fehler");
  }

  /** Gibt den Anschluss frei. Ein Neustart nur, solange nichts geschrieben wurde oder alles geprüft ist, sonst liefe ein halb geschriebenes Abbild an. */
  async function gibFrei(neuStarten) {
    const altes = geraet;
    geraet = null;
    if (altes === null) return;
    if (neuStarten) await altes.neustart();
    await altes.trenne();
  }

  /** Gibt den Speicher einer gelesenen Sicherung frei. */
  function verwirfSicherung() {
    if (sicherungUrl !== null) URL.revokeObjectURL(sicherungUrl);
    sicherungUrl = null;
    el("speichern").removeAttribute("href");
  }

  async function ladeManifest() {
    setze(el("firmware"), "firmware.laedt");
    try {
      const antwort = await fetch(manifestUrl, { cache: "no-store" });
      if (!antwort.ok) throw new Error(`HTTP ${antwort.status}`);
      manifest = pruefeManifest(await antwort.json());
    } catch (fehler) {
      protokoll(`Firmwareliste: ${fehler instanceof FlasherFehler ? fehler.werte.grund : fehler}\n`);
      el("firmware").classList.add("fehler");
      setze(el("firmware"), "fehler.manifest");
      return;
    }
    setze(el("firmware"), "firmware.zeile", { version: manifest.version, datum: manifest.datum });
    el("linkQuelle").href = manifest.quelle;
    el("verbinden").disabled = hinweis !== null;
  }

  /** Lädt eine Datei der Fassung und prüft Größe, SHA-256 und Abbildkopf. Jede Datei wird je Verbindung nur einmal geladen. */
  async function ladeDatei(datei) {
    if (geladen.has(datei.pfad)) return geladen.get(datei.pfad);
    let daten;
    try {
      const antwort = await fetch(new URL(datei.pfad, manifestUrl));
      if (!antwort.ok) throw new Error(`HTTP ${antwort.status}`);
      daten = new Uint8Array(await antwort.arrayBuffer());
    } catch (fehler) {
      protokoll(`${datei.pfad}: ${fehler}\n`);
      throw new FlasherFehler("fehler.download", { name: datei.name });
    }
    if (daten.length !== datei.groesse) throw new FlasherFehler("fehler.download", { name: datei.name });
    if ((await sha256Hex(daten)) !== datei.sha256) throw new FlasherFehler("fehler.pruefsumme", { name: datei.name });
    pruefeAbbild(daten, geraet.revision, datei.name);
    protokoll(`${datei.name}: ${daten.length} Bytes geladen, SHA-256 stimmt\n`);
    geladen.set(datei.pfad, daten);
    return daten;
  }

  /** Lädt die genannten Dateien der Fassung und gibt sie in dieser Reihenfolge mit ihren Daten zurück. */
  async function ladeTeile(namen) {
    const teile = [];
    for (const name of namen) {
      const datei = fassung.dateien.find((eintrag) => eintrag.name === name);
      teile.push({ ...datei, daten: await ladeDatei(datei) });
    }
    return teile;
  }

  /** Schreibt teile[von] bis teile[bis - 1] in einem Durchgang. Der Balken läuft über alle Teile, auch wenn sie in mehreren Durchgängen geschrieben werden. */
  async function schreibe(teile, von, bis) {
    const groessen = teile.map((teil) => teil.groesse);
    let gemeldet = -1;
    await geraet.schreibe(teile.slice(von, bis), (index, bytes, gesamt) => {
      const nummer = von + index;
      if (nummer !== gemeldet) {
        gemeldet = nummer;
        setze(el("status"), teile[nummer].leer ? "status.loesche" : "status.schreibe", { name: teile[nummer].name });
      }
      el("balken").value = gesamtFortschritt(groessen, nummer, bytes, gesamt);
    });
  }

  /** Vergleicht jeden geschriebenen Bereich im Flash mit der MD5-Summe aus dem Manifest. */
  async function vergleiche(teile) {
    setze(el("status"), "status.pruefe");
    for (const teil of teile) {
      const summe = await geraet.md5(teil.adresse, teil.groesse);
      protokoll(`Vergleich ${teil.name}: MD5 im Flash ${summe}, erwartet ${teil.md5}\n`);
      if (summe !== teil.md5) throw new FlasherFehler("fehler.vergleich", { name: teil.name }, true);
    }
  }

  async function schliesseAb(schluessel) {
    el("balken").removeAttribute("value");
    setze(el("status"), "status.neustart");
    await gibFrei(true);
    setze(el("fertigText"), schluessel, { version: manifest.version });
    zeige("Fertig");
  }

  /** Beendet einen gescheiterten Durchgang. Nach dem ersten Schreiben gibt es keinen Neustart, und ein Fehler der Bibliothek wird zur Meldung über die abgebrochene Übertragung. */
  async function scheitere(fehler, geschrieben) {
    await gibFrei(!geschrieben);
    if (geschrieben && !(fehler instanceof FlasherFehler)) {
      protokoll(`${fehler?.stack || fehler}\n`);
      zeigeFehler(new FlasherFehler("fehler.schreiben", {}, true));
    } else {
      zeigeFehler(fehler);
    }
  }

  async function verbinde() {
    verwirfSicherung();
    geladen = new Map();
    zeigeBeschaeftigt("status.verbinde", {}, false);
    try {
      geraet = await verbindeGeraet({ protokoll });
    } catch (fehler) {
      geraet = null;
      zeigeFehler(fehler);
      return;
    }
    try {
      if (geraet.chip !== CHIP_NAME) throw new FlasherFehler("fehler.falscherChip", { chip: geraet.chip });
      if (geraet.revision === null) throw new FlasherFehler("fehler.revisionUnbekannt");
      fassung = waehleFassung(manifest, geraet.revision);
      if (fassung === null) throw new FlasherFehler("fehler.keineFassung", { revision: formatRevision(geraet.revision) });
      const tabelle = fassung.dateien.find((datei) => datei.name === DATEI_TABELLE);
      const neu = lesePartitionen(await ladeDatei(tabelle), tabelle.adresse, manifest.flash_groesse);
      pruefeLayout(fassung, neu);
      const alt = lesePartitionen(await geraet.lies(tabelle.adresse, SEKTOR), tabelle.adresse, manifest.flash_groesse);
      update = istBekanntesLayout(alt, neu, fassung.fruehere_app);
      protokoll(`Tabelle im Gerät: ${beschreibeTabelle(alt)}\n`);
      protokoll(update ? "Layout dieser Firmware erkannt: Update, Bootloader und Daten bleiben.\n" : "Anderes Layout: Erstinstallation mit Sicherung.\n");
    } catch (fehler) {
      await gibFrei(true);
      zeigeFehler(fehler);
      return;
    }
    setze(el("zielChip"), "ziel.chipwert", { chip: geraet.chip, revision: formatRevision(geraet.revision) });
    el("zielMac").textContent = formatMac(geraet.mac);
    setze(el("zielFirmware"), "ziel.firmwarewert", { version: manifest.version, datum: manifest.datum });
    setze(el("zielZustand"), update ? "ziel.update" : "ziel.erst");
    setze(el("zielHinweis"), update ? "ziel.hinweisUpdate" : "ziel.hinweisErst", { mb: formatMegabyte(manifest.flash_groesse, sprache) });
    setze(el("installieren"), update ? "knopf.installieren" : "knopf.sichern");
    zeige("Ziel");
  }

  /** Update eines Geräts mit dem Layout dieser Firmware: nur Firmware und Tabelle, Bootloader und alle Daten bleiben. */
  async function aktualisiere() {
    let geschrieben = false;
    beschaeftigt = true;
    zeigeBeschaeftigt("status.lade", { mb: formatMegabyte(fassung.dateien.find((datei) => datei.name === DATEI_FIRMWARE).groesse, sprache) }, true);
    try {
      const teile = await ladeTeile([DATEI_FIRMWARE, DATEI_TABELLE]);
      geschrieben = true;
      // Erst die Firmware schreiben und vergleichen, dann die Tabelle: Zeigt das Gerät noch auf eine frühere App-Partition, bleibt es bis zum letzten Schritt startfähig.
      await schreibe(teile, 0, 1);
      await vergleiche(teile.slice(0, 1));
      await schreibe(teile, 1, 2);
      await vergleiche(teile.slice(1, 2));
      await schliesseAb("fertig.update");
    } catch (fehler) {
      await scheitere(fehler, geschrieben);
    } finally {
      beschaeftigt = false;
    }
  }

  /** Erster Teil der Erstinstallation: liest den ganzen Flash und bietet ihn zum Speichern an. Geschrieben wird hier nichts. */
  async function sichere() {
    const mb = formatMegabyte(manifest.flash_groesse, sprache);
    beschaeftigt = true;
    zeigeBeschaeftigt("status.lade", { mb: formatMegabyte(fassung.dateien.reduce((summe, datei) => summe + datei.groesse, 0), sprache) }, true);
    try {
      // Erst die Firmware laden und prüfen: Ein Ladefehler soll sich zeigen, bevor Minuten ins Lesen der Sicherung gehen.
      await ladeTeile([DATEI_BOOTLOADER, DATEI_TABELLE, DATEI_FIRMWARE]);
      el("balken").value = 0;
      setze(el("status"), "status.sichere", { mb });
      const abbild = await geraet.lies(0, manifest.flash_groesse, (gelesen, gesamt) => {
        el("balken").value = gelesen / gesamt;
      });
      const summe = await sha256Hex(abbild);
      const name = sicherungsName(geraet.mac);
      protokoll(`Sicherung ${name}: ${abbild.length} Bytes gelesen, SHA-256 ${summe}\n`);
      sicherungUrl = URL.createObjectURL(new Blob([abbild], { type: "application/octet-stream" }));
      el("speichern").href = sicherungUrl;
      el("speichern").download = name;
      setze(el("sicherungText"), "sicherung.text", { mb });
      setze(el("sicherungSumme"), "sicherung.summe", { summe });
      // „Installieren“ wird erst mit dem Klick auf „Sicherung speichern“ frei.
      el("installierenErst").disabled = true;
      zeige("Sicherung");
    } catch (fehler) {
      await scheitere(fehler, false);
    } finally {
      beschaeftigt = false;
    }
  }

  /** Zweiter Teil der Erstinstallation: löscht die Datenbereiche der Werksfirmware und schreibt Bootloader, Tabelle und Firmware. */
  async function erstinstalliere() {
    let geschrieben = false;
    beschaeftigt = true;
    zeigeBeschaeftigt("status.lade", { mb: formatMegabyte(fassung.dateien.reduce((summe, datei) => summe + datei.groesse, 0), sprache) }, true);
    try {
      const dateien = await ladeTeile([DATEI_BOOTLOADER, DATEI_TABELLE, DATEI_FIRMWARE]);
      // Gelöscht wird durch Schreiben von 0xFF, so steht ein gelöschter Flash. esptool-js bietet kein Löschen einzelner Bereiche an.
      const leer = fassung.loeschen.map((bereich) => ({ ...bereich, leer: true, daten: new Uint8Array(bereich.groesse).fill(0xff) }));
      const teile = [...leer, ...dateien];
      geschrieben = true;
      await schreibe(teile, 0, teile.length);
      el("balken").removeAttribute("value");
      await vergleiche(teile);
      await schliesseAb("fertig.erst");
    } catch (fehler) {
      await scheitere(fehler, geschrieben);
    } finally {
      beschaeftigt = false;
    }
  }

  async function brichAb() {
    const knoepfe = [el("installieren"), el("abbrechen"), el("installierenErst"), el("abbrechenErst")];
    for (const knopf of knoepfe) knopf.disabled = true;
    await gibFrei(true);
    verwirfSicherung();
    for (const knopf of knoepfe) knopf.disabled = false;
    zeige("Start");
  }

  el("sprache").addEventListener("click", () => {
    sprache = sprache === "de" ? "en" : "de";
    try {
      localStorage.setItem(SPRACHE_SCHLUESSEL, sprache);
    } catch {
      // Ohne Speicherzugriff gilt die Wahl bis zum Schließen der Seite.
    }
    uebersetze();
  });
  el("verbinden").addEventListener("click", verbinde);
  el("installieren").addEventListener("click", () => (update ? aktualisiere() : sichere()));
  el("abbrechen").addEventListener("click", brichAb);
  el("speichern").addEventListener("click", () => {
    el("installierenErst").disabled = false;
  });
  el("installierenErst").addEventListener("click", erstinstalliere);
  el("abbrechenErst").addEventListener("click", brichAb);
  el("nochmal").addEventListener("click", () => zeige("Start"));
  el("weiteres").addEventListener("click", () => zeige("Start"));
  // Der Browser fragt nach, bevor er die Seite während des Lesens oder Schreibens schließt.
  window.addEventListener("beforeunload", (ereignis) => {
    if (beschaeftigt) {
      ereignis.preventDefault();
      ereignis.returnValue = "";
    }
  });

  el("verbinden").disabled = true;
  if (hinweis !== null) setze(el("browserFehlt"), hinweis, { firefox: FIREFOX_AB });
  el("browserFehlt").hidden = hinweis === null;
  uebersetze();
  zeige("Start");
  await ladeManifest();
}
