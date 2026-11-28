"""Mesh Pilot CYD public firmware: classic ESP32, two panel profiles."""
import hashlib
from pathlib import Path
import re
import struct
import subprocess
import sys
import time
from datetime import datetime

ROOT = Path(__file__).resolve().parent
IMAGE = ROOT / "meshpilot-ili9341.bin"
ENTRY = struct.Struct("<HBBII16sI")
RELEASE = "Mesh Pilot CYD 0.22.1-public"
PANEL = "ili9341"


def esptool_path():
    tool=Path.home()/".platformio/packages/tool-esptoolpy/esptool.py"
    if not tool.is_file():raise ValueError("PlatformIO esptool is missing on this PC.")
    return tool


def read_with_retry(run, address, size, destination):
    """Publish a backup only after esptool succeeds and its length matches."""
    partial = destination.with_suffix(destination.suffix + ".partial")
    for baud in (115200, 57600):
        try:
            print(f"Reading {size} bytes at {baud} baud...", flush=True)
            run("read_flash", hex(address), hex(size), partial, baud=baud)
            if partial.stat().st_size != size:
                raise ValueError("Backup length does not match the requested read.")
            partial.replace(destination)
            return
        except (subprocess.CalledProcessError, OSError, ValueError) as exc:
            if partial.exists():
                partial.unlink()
            print(f"Read failed at {baud}: {exc}", flush=True)
    raise ValueError("Backup failed at both speeds. No firmware or partitions written. Try another USB data cable/port.")


def backup_flash(run, directory):
    destination = directory / "full-flash-original.bin"
    partial = destination.with_suffix(".bin.partial")
    with partial.open("wb") as output:
        for address in range(0, 0x400000, 0x40000):
            print(f"Backup block {address // 0x40000 + 1}/16 (about 7 minutes total)", flush=True)
            block = directory / f"block-{address:06x}.bin"
            read_with_retry(run, address, 0x40000, block)
            output.write(block.read_bytes())
            block.unlink()
    if partial.stat().st_size != 0x400000:
        raise ValueError("Incomplete full backup. No firmware or partitions written.")
    partial.replace(destination)
    return destination


def verify_startup(port, directory):
    import serial
    with serial.Serial(port, 115200, timeout=0.3) as connection:
        connection.dtr = False
        connection.rts = True
        time.sleep(0.15)
        connection.rts = False
        deadline = time.monotonic() + 30
        data = bytearray()
        required = (b"Mesh Pilot CYD 0.22.1-public", ("CYD LCD fix: " + PANEL.upper()).encode(), b"GPS fixtures passed", b"History storage: ready")
        good_at = None
        while time.monotonic() < deadline:
            data.extend(connection.read(connection.in_waiting or 1))
            if all(message in data for message in required):
                if good_at is None:good_at = time.monotonic()
                if time.monotonic()-good_at>=2:break
    output = data.decode(errors="replace")
    (directory / "startup.txt").write_text(output, encoding="utf-8")
    if not all(message in data for message in required) or any(message in output for message in ("Guru Meditation", "Boot fixtures FAILED", "Backtrace:")):
        raise ValueError("Flash was written, but startup could not be confirmed. See startup.txt in the backup folder; do not erase the board.")
    print("PASS: Mesh Pilot booted, selected panel initialized, GPS fixtures passed, storage ready.")
    if "Ready; free heap" not in output:
        print("Complete the calibration crosses on the display to finish setup.")


def prepare_table(data, image_size):
    if len(data) != 4096:
        raise ValueError("Incomplete partition-table read. No firmware written.")
    entries = []
    for offset in range(0, 4096, 32):
        row = data[offset:offset + 32]
        if row[:2] != b"\xaa\x50":
            break
        entries.append(ENTRY.unpack(row))
    if not entries:
        raise ValueError("No supported partition table. No firmware written.")
    body = b"".join(ENTRY.pack(*e) for e in entries)
    marker = data[len(body):len(body) + 32]
    if marker[:2] == b"\xeb\xeb":
        if marker[16:] != hashlib.md5(body).digest():
            raise ValueError("Partition checksum failed. No firmware written.")
    elif marker != b"\xff" * 32:
        raise ValueError("Unrecognized partition trailer. No firmware written.")
    for i, e in enumerate(entries):
        if e[3] < 0x9000 or e[4] <= 0 or e[3] + e[4] > 0x400000:
            raise ValueError("Unsupported partition boundaries.")
        if any(max(e[3], p[3]) < min(e[3]+e[4], p[3]+p[4]) for p in entries[:i]):
            raise ValueError("Overlapping partitions. No firmware written.")
    apps = [e for e in entries if e[1] == 0]
    if len(apps) == 1 and apps[0][3] == 0x10000 and apps[0][4] >= image_size:
        return None
    # Only migrate the exact stock two-slot layout observed on this CYD.
    expected = [(1, 2, 0x9000, 0x5000, b"nvs"),
                (1, 0, 0xe000, 0x2000, b"otadata"),
                (0, 16, 0x10000, 0x140000, b"app0"),
                (0, 17, 0x150000, 0x140000, b"app1"),
                (1, 130, 0x290000, 0x160000, b"spiffs"),
                (1, 3, 0x3f0000, 0x10000, b"coredump")]
    actual = [(e[1], e[2], e[3], e[4], e[5].rstrip(b"\0")) for e in entries]
    # The second tested ESP32-2432S028 stock map has no core-dump partition;
    # its existing filesystem extends to 4 MB. Keep that filesystem intact.
    alternate = expected[:4] + [(1, 130, 0x290000, 0x170000, b"spiffs")]
    if actual not in (expected, alternate) or any(e[6] != 0 for e in entries) or image_size > 0x280000:
        raise ValueError("Unknown/undersized partition layout. No firmware written; manual review needed.")
    updated = []
    for e in entries:
        if e[1:3] == (0, 17):
            continue
        e = list(e)
        if e[1:3] == [0, 16]:
            e[4] = 0x280000
        updated.append(ENTRY.pack(*e))
    body = b"".join(updated)
    body += b"\xeb\xeb" + b"\xff" * 14 + hashlib.md5(body).digest()
    return body.ljust(4096, b"\xff")


def main():
    global IMAGE, PANEL
    print(RELEASE, flush=True)
    port = sys.argv[1] if len(sys.argv) > 1 else input("Confirmed CYD COM port: ").strip()
    if not re.fullmatch(r"COM[1-9][0-9]*", port, re.I):
        raise ValueError("Enter a COM port in the form COM followed by its number.")
    panel = sys.argv[2].lower() if len(sys.argv) > 2 else ""
    if not panel:
        print("Display profile: 1 = ILI9341 (previous working CYD), 2 = ST7789 alternate")
        panel = input("Choose display profile [1]: ").strip().lower() or "1"
    PANEL = {"1":"ili9341", "2":"st7789"}.get(panel, panel)
    if PANEL not in ("ili9341", "st7789"):
        raise ValueError("Choose ili9341 or st7789. Chip model cannot identify the LCD controller.")
    IMAGE = ROOT / ("meshpilot-" + PANEL + ".bin")
    tool = esptool_path()
    sums = dict((row.split()[1], row.split()[0]) for row in (ROOT / "SHA256SUMS.txt").read_text().splitlines() if row.strip())
    expected = sums.get(IMAGE.name)
    if hashlib.sha256(IMAGE.read_bytes()).hexdigest() != expected:
        raise ValueError("Firmware checksum failed; extract a fresh copy of the ZIP.")
    print("Target: classic ESP32 CYD / " + PANEL.upper() + " resistive-touch display. Not a Heltec.", flush=True)
    print("Only the selected port will be accessed. Close serial monitors first.", flush=True)
    backup = ROOT / "backups" / (datetime.now().strftime("%Y%m%d-%H%M%S-%f") + "-" + port.upper())
    backup.mkdir(parents=True)
    identity = subprocess.run([sys.executable, str(tool), "--chip", "esp32", "--port", port,
                               "--baud", "115200", "flash_id"], check=True, capture_output=True, text=True)
    (backup / "flash-id.txt").write_text(identity.stdout + identity.stderr, encoding="utf-8")
    print(identity.stdout, flush=True)
    if not re.search(r"Detected flash size:\s*4MB\b", identity.stdout):
        raise ValueError("This package requires a 4 MB classic ESP32 CYD. No firmware or partitions written.")

    def run(*args, baud=115200):
        subprocess.run([sys.executable, str(tool), "--chip", "esp32", "--port", port,
                        "--baud", str(baud), *map(str, args)], check=True)

    table_file = backup / "partitions-original.bin"
    read_with_retry(run, 0x8000, 0x1000, table_file)
    repaired = prepare_table(table_file.read_bytes(), IMAGE.stat().st_size)
    if repaired is not None:
        print("Stock partition is too small. Repair removes the second app slot.", flush=True)
        print("Settings/filesystem addresses stay unchanged. A full backup will be saved first.", flush=True)
        print("This is the built-in fix for the known stock CYD layout. Keep USB connected.", flush=True)
        answer = input("Back up, repair the app partition, and install firmware? [y/N]: ")
        if answer.strip().lower() not in ("y", "yes", "repair"):
            print("Cancelled. No firmware or partitions written.")
            return
    # Back up every byte that this updater may replace, including the old app.
    full_backup = backup_flash(run, backup)
    # Ensure the full backup contains the same partition table we inspected.
    with full_backup.open("rb") as stream:
        stream.seek(0x8000)
        if stream.read(0x1000) != table_file.read_bytes():
            raise ValueError("Partition reads disagree. No firmware or partitions written.")
    (backup / "SHA256SUMS.txt").write_text(
        hashlib.sha256(full_backup.read_bytes()).hexdigest() + "  full-flash-original.bin\n",
        encoding="ascii")
    if repaired is not None:
        new_table = backup / "partitions-repaired.bin"
        new_table.write_bytes(repaired)
        # Write the app and table in one invocation to avoid an intermediate reset.
        run("write_flash", "0x8000", new_table, "0x10000", IMAGE)
    else:
        run("write_flash", "0x10000", IMAGE)
    print("Upload verified. Backup: " + str(backup))
    verify_startup(port, backup)
    print("Settings > Flip 180 changes orientation and saves it. Touch stays aligned.")
    print("If calibration appears, tap and hold each cross, lifting between taps.")


if __name__ == "__main__":
    try:
        main()
    except (ValueError, OSError, subprocess.CalledProcessError) as exc:
        print("STOPPED: " + str(exc), file=sys.stderr)
        sys.exit(1)
