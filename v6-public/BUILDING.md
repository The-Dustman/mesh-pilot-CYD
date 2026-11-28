# Building and testing

Use PlatformIO Core with Python 3 and the dependencies pinned in `platformio.ini`.
Run commands from this directory.

```sh
pio run -e cyd_ili9341_fix -e cyd_st7789_fix
```

Images appear under `.pio/build/<profile>/firmware.bin`. Use the packaged flasher
for installation; direct `pio upload` does not perform this distribution's
backup, layout checks or partition migration.

The platform is Espressif32 6.10.0 with Arduino-ESP32 2.0.17. Dependencies are
LovyanGFX 1.3.0, NimBLE-Arduino 1.4.3, ArduinoJson 6.21.5 and the pinned
XPT2046_Touchscreen commit. The retained stock display environment also lists
TFT_eSPI 2.5.43. Dependency sources are obtained through PlatformIO and their
upstream repositories; license texts are supplied under `licenses/`.

`build_time.py` accepts `SOURCE_DATE_EPOCH` to choose a fixed build timestamp.
It also maps workstation paths out of newly compiled diagnostic strings.
The release manifest records the build environments; no bit-for-bit
reproducibility claim is made for a different compiler or dependency set.

## Offline regressions

Install `pyserial` in the test Python environment. A C++11 compiler is required.

```sh
python tools/run_tests.py
```

For a portable Zig compiler:

```sh
python tools/run_tests.py --cxx zig c++
```

The runner compiles and executes every `tests/*.cpp` file, then runs
`test_flasher.py` and `tests/test_release_audit.py`. Assertions remain enabled. No serial ports, Bluetooth links,
or LoRa transmissions are used by these tests.

Channel tests cover independent and shared destinations, default-unassigned
state, persistence without enablement, clearing, radio/name/slot/key changes,
missing channels, maximum names, corrupt/truncated preference records, and
validation of fresh channel replies. The existing GPS timing and other
messenger regressions are retained.

The firmware also builds its existing boot fixtures. Hardware-only UI, storage,
Bluetooth and radio/GPS checks must be distinguished from host tests. Do not
enable location sharing as an automatic installation or test step.

## Release packaging

Build both profiles, run regressions, and review the public payload. Never copy
`.pio/`, a device backup, NVS/filesystem dumps, local settings, credentials,
private photos, or test-tool caches into a release or source archive.
`tools/audit_release.py` scans loose files and recursively scans ZIP contents.
It can take a separate local deny-pattern file for a maintainer's private
identifiers; that policy file must not be included in the public package.

Keep `LICENSE`, `THIRD_PARTY.md`, the dependency notices and modification
attribution with both source and binary distributions. Obtain maintainer review
before creating a public Git push, release or hosted upload.
