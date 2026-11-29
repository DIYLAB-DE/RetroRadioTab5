"""Bindet den geprüften Tab5-Upload in PlatformIO ein und trägt nach dem Bauen die Chiprevision in firmware.bin ein, mit der der Upload vergleicht. Anschluss: --upload-port oder upload_port, sonst das einzige angeschlossene Tab5. TAB5_ERSTFLASH=1 richtet ein Werksgerät einmalig ein."""

import os
from pathlib import Path
import sys

Import("env")
sys.path.insert(0, str(Path(env.subst("$PROJECT_DIR")) / "scripts"))
from flash_tab5 import core_revisions, esptool_command, flash, limit_image_revisions, revision_text, FIRST_FLASH_VARIABLE, WEB_APP


def limit_revisions(source, target, env):
    """Trägt in firmware.bin ein, für welche Chiprevision die Kernbibliotheken dieses Environments gebaut sind. PlatformIO lässt den Bereich im Abbildkopf offen, Upload und Bootloader könnten einen unpassenden Chip sonst nicht abweisen."""
    libraries = Path(env.PioPlatform().get_package_dir("framework-arduinoespressif32-libs"))
    minimum, maximum = core_revisions(libraries / env.BoardConfig().get("build.chip_variant") / "sdkconfig")
    image = Path(str(target[0]))
    image.write_bytes(limit_image_revisions(image.read_bytes(), minimum, maximum))
    print(f"firmware.bin gilt für Chiprevision {revision_text(minimum)} bis {revision_text(maximum)}.")


def upload_tab5(source, target, env):
    """Verwendet Bootloader, Tabelle und App dieses Environments. Sicherungen von Werksgeräten landen unter .pio/recovery/."""
    build = Path(env.subst("$BUILD_DIR"))
    images = [(0x8000, build / "partitions.bin"), (WEB_APP[2], build / "firmware.bin")]
    flash(esptool_command(env.subst("$OBJCOPY")), env.subst("$UPLOAD_PORT"), images, bootloader=build / "bootloader.bin", first_flash=os.environ.get(FIRST_FLASH_VARIABLE) == "1", recovery_root=Path(env.subst("$PROJECT_DIR")) / ".pio" / "recovery")


env.AddPostAction("$BUILD_DIR/${PROGNAME}.bin", env.VerboseAction(limit_revisions, "Chiprevision der Kernbibliotheken in firmware.bin eintragen"))
env.Replace(UPLOADCMD=env.VerboseAction(upload_tab5, "Geprüfter Upload auf das Tab5"))
