# Dependencies and protocol references

Mesh Pilot's application source is licensed under MIT. Dependencies retain their
own licences and notices. PlatformIO downloads them; their source is not vendored
in this repository.

- TFT_eSPI 2.5.43: https://github.com/Bodmer/TFT_eSPI (see its licence notices).
- XPT2046_Touchscreen, pinned commit in platformio.ini:
  https://github.com/PaulStoffregen/XPT2046_Touchscreen (MIT).
- NimBLE-Arduino 1.4.3: https://github.com/h2zero/NimBLE-Arduino (Apache-2.0
  and the notices for included components).
- Arduino-ESP32 / Espressif framework and bundled mbedTLS retain their respective
  licences. See https://github.com/espressif/arduino-esp32 and its third-party notices.

The application implements the MeshCore companion protocol independently.
Protocol/reference source: https://github.com/meshcore-dev/MeshCore.
No WADAMESH source is used. Mesh Pilot is an independent project and is not an
official MeshCore product.

- ArduinoJson 6.21.5: https://github.com/bblanchon/ArduinoJson (MIT).
- Display compatibility builds use LovyanGFX 1.3.0:
  https://github.com/lovyan03/LovyanGFX (BSD-2-Clause; bundled fonts and
  components retain their individual notices). The stock TFT_eSPI environment
  remains available as `e32r28t`.
- ISRG root certificates from https://letsencrypt.org/certs/gen-y/root-ye.pem and
  https://letsencrypt.org/certs/gen-y/root-yr.pem, embedded for HTTPS verification.
- Weather data: Open-Meteo, https://open-meteo.com/ (attribution in replies).

## Notices supplied with the public CYD distribution

The original application MIT license and Chris Raynerd copyright remain in
`LICENSE`. Fork modifications are identified in `MODIFICATIONS.md`.
Dependencies are not relicensed by that MIT license.

`licenses/` contains the installed LovyanGFX component/font notices,
NimBLE-Arduino and NimBLE Apache licenses and NOTICE, TinyCrypt, ArduinoJson,
XPT2046, TFT_eSPI, Arduino-ESP32 LGPL license, ESP-IDF and MbedTLS Apache
licenses, Espressif Wi-Fi/Bluetooth/PHY binary licenses, FreeRTOS, lwIP,
Arduino libb64, Newlib/Libgloss notices, GCC GPL and GCC Runtime Library Exception.
The existing `LovyanGFX-license.txt` is also preserved. Public author names and
contact information in required license notices are retained deliberately.

Build dependency versions and source locations are in `platformio.ini` and
`BUILDING.md`. Arduino core sources can be obtained from the Arduino-ESP32
2.0.17 tag; ESP-IDF components from the framework's corresponding 4.4 branch.
The complete application source, build configuration and relinkable dependency
source references are supplied so recipients can rebuild with modified libraries.
Esptool is an external installation prerequisite; it is not bundled here.
