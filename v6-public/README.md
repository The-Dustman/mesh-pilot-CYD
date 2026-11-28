# Mesh Pilot CYD — V6 public GPS distribution

**Version 0.22.1-public.** A separately maintained CYD adaptation of
[Mesh Pilot by Chris Raynerd](https://github.com/chrisraynerd/mesh-pilot).
The original MIT copyright and license remain in [LICENSE](LICENSE).
See [MODIFICATIONS.md](MODIFICATIONS.md) for the fork's changes and
[THIRD_PARTY.md](THIRD_PARTY.md) for dependency notices.

Repository: [The-Dustman/mesh-pilot-CYD](https://github.com/The-Dustman/mesh-pilot-CYD).

![Two CYD devices, one showing the Mesh Pilot settings screen](cyd-devices.png)

This packaged V6 source is independent of the repository root's newer upstream
development line. It is not an official Mesh Pilot or MeshCore release.

## Supported hardware

- Classic ESP32 CYD, 4 MB flash, 240 × 320 resistive-touch display.
- Separate **ILI9341** and **ST7789** firmware images with the existing CYD wiring.
- A MeshCore Bluetooth companion radio supplies LoRa messaging and, when fitted,
  GPS telemetry. Direct GPS wiring to the CYD is not supported in this release.

A PCB model marking alone does not identify its display controller. Choose the
correct profile. These images are not for ESP32-S3, ESP32-C6, capacitive-touch
boards, or the companion radio itself.

##Suggested Parts List

https://a.co/d/0bYylucG LiPo Battery Module, USB-C Rechargeable 1200mAh, 3.3V 5V USB Output


https://www.aliexpress.us/item/3256807545460982.html 2.8" ESP32-2432S028R ESP32 Display ILI9341 Resistive Touchscreen TFT LCD Module ESP-WROOM-32 Development Board or Acrylic Case


https://www.aliexpress.us/item/3256807908323566.html  ESP32 S3 LoRa Meshtastic LoRa Module SX1262 868MHz 915MHz Antenna XIAO ESP32S3 for Meshtastic LoRa Starter Kit, LoRaWAN, WiFi, B


Your antenna of choice.

## Install on Windows

1. Extract the complete distribution ZIP into a new folder. Keep its files together.
2. Install [PlatformIO Core](https://docs.platformio.org/en/latest/core/installation/index.html)
   if it is not already available. The launcher uses its standard Windows Python
   environment and installed esptool package.
3. Close serial monitors and run **Flash-CYD.cmd**. Enter the confirmed CYD port
   and select the display profile. No COM port is preselected.
4. If the known stock partition layout needs migration, review the explanation
   and answer **Y**. The application needs more space than the stock OTA slot.
5. Keep USB connected until upload verification and the startup check finish.

The flasher verifies the firmware checksum, classic ESP32 chip, and 4 MB flash.
It backs up all flash in sixteen blocks at 115200 baud, with a 57600-baud retry
for failed reads. Allow approximately seven minutes for a full backup.
No writes occur if backup or partition validation fails.

Both supported stock layouts are recognized: a filesystem followed by a core-dump
partition, or a filesystem extending to the end of flash. Migration enlarges
app0 into app1 while retaining NVS and filesystem addresses. Compatible layouts
receive an application-only update; unknown layouts are refused.

Backups, device identification and startup logs go into a timestamped `backups/`
folder. Retain them privately: they can contain keys, messages and locations.
An interrupted write may require another flash attempt. Factory/demo filesystem
contents may be initialized for Mesh Pilot at first boot; retain the full backup
if you want to restore the original application and data.

The package expects an existing bootloader and supported partition table; it is
not a blank-board installer. Do not flash an application image at address zero
or overwrite a repaired board with PlatformIO's generated partition binary.

## First use

Complete the calibration crosses, holding and lifting between taps. Hold BOOT
for ten seconds to restart calibration when needed. **Settings → Flip 180**
rotates the display and touch mapping and remembers the choice.

Keep the companion radio nearby and disconnect its phone app before connecting
the CYD. Scan for MeshCore radios, select one, and enter its Bluetooth PIN.
Channels and contacts load from that radio. Saved Bluetooth bonds support the
existing optional reconnect behavior; GPS sharing does not resume automatically.

## Select GPS destinations

**Both breadcrumb and wardriving destinations default to Unassigned.**

1. Connect the companion radio and let its channel list finish loading.
2. Open **Settings → GPS → Timing / channels**.
3. Tap **Crumbs: Unassigned** and choose an existing named radio channel.
4. Independently tap **Wardrive: Unassigned** and choose its destination.
5. **Clear** unassigns that mode's destination. Selecting or clearing a channel
   stops that mode; it never starts sharing. The other mode remains independent.
6. Return to GPS, choose **Start crumbs** or **Start wardrive**, review the
   destination and location notice, then explicitly enable sharing.

The two choices may be different or intentionally the same. Their bindings
survive reboot, but their enabled state is never saved. Both modes start **off**
after reboot, disconnect, scan, or radio connection change.

Each binding records the radio public identity, slot, exact channel name, and a
SHA-256 fingerprint of the channel key. It does not create a channel, derive a
key, copy a key into the distribution, or replace radio configuration.
Before every report, the CYD queries that channel again and checks its current
identity against the saved binding. Missing, renamed, moved, re-keyed, or
different-radio destinations stop the affected mode. Select the channel again
and explicitly enable the mode when you intend to use the new configuration.

## GPS and automatic clock

The companion radio must expose GPS settings and self telemetry. **GPS power**
controls its supported local GPS setting; **GPS reads** controls CYD polling.
These controls alone do not broadcast position over LoRa.

When usable GPS telemetry is present, the CYD follows the radio UTC clock and
updates both application time and ESP32 system time. The radio firmware must
synchronize its own clock from GNSS. On compatible protocol-v14 radios, local
GPS diagnostics are checked and a reported invalid or stale fix pauses sharing.

Standard telemetry does not attach a GNSS timestamp or accuracy to its position.
Older radios may not expose fix diagnostics. The confirmation and reports retain
that uncertainty; a recently received radio position is not certified as a fresh
GNSS fix. Saved self-information coordinates are not substituted for missing GPS.

## Breadcrumb timing

- Send an initial report once usable position, radio UTC and channel checks pass.
- While stationary: every **30 minutes**.
- Movement exceeding **50 feet / 15.24 metres**: request an immediate update,
  then report once per minute while moving.
- Return to stationary after two minutes without another 50-foot displacement.

Movement accumulates from the last movement anchor, not merely the previous
sample. GPS is polled every five seconds; radio activity may delay transmission.

## Wardriving and reports

Wardriving sends timestamp/position channel messages to its selected destination.
Choose a **1, 2 (default), or 5 minute** interval on the GPS page. It does not
start or modify any external receiver service, schedule, or map ingestion system.

Synthetic payload example:

```text
BREADCRUMB t=1704067200 geo:1.000000,2.000000 radio_pos fix_age=unknown
```

Wardriving uses the `WARDRIVE` marker. `t` is sender/radio-based Unix UTC, not an
independently known GPS-fix timestamp. Reports fit the existing channel text
limit. **Net → Sent** retains available radio acceptance/repeat evidence;
channel delivery and remote reception are not guaranteed or described as ACKs.

Stop an individual mode or use **Stop all sharing**. Already transmitted reports
cannot be recalled. No saved position backlog is replayed, and uncertain sends
are not automatically retried.

Report intents are saved in `/gps-reports.csv`, up to 512 KB. Full/unavailable
storage stops sharing. Export through **Timing / channels → Export via USB** or
send `GPSLOG?` to a USB serial monitor at 115200 baud. The CSV records intents;
the separate send-results list records observed outcomes. **Clear** asks before
deleting the GPS log and stops both modes.

## Existing messenger functions

This snapshot retains channel/direct chat, contacts, saved history and drafts,
quoted channel replies, scrolling, clock controls, brightness/dimming, radio
statistics, discovery, saved send evidence, coverage and antenna tools, and
per-channel opt-in bots. The original button styling and color palette remain.

Wi-Fi credentials start blank and Wi-Fi is off until configured. The existing
Open-Meteo weather lookup remains UK-place based. Bot location text starts blank;
configure a location or include a place in the weather request. Public examples
and regression data are synthetic, not device configuration.

## Source, validation and licenses

- [BUILDING.md](BUILDING.md): build both profiles and run regression tests.
- [CHANGELOG.md](CHANGELOG.md): public-release changes.
- [MODIFICATIONS.md](MODIFICATIONS.md): attribution and fork boundaries.
- [VALIDATION.md](VALIDATION.md): checks and physical acceptance limits.
- `source.zip`: application, tests, build files, documentation and notices.
- `SHA256SUMS.txt`: checksums for loose payload files and source ZIP; excludes
  itself and the enclosing complete distribution ZIP.
- `mesh-pilot-CYD-v6-public.zip`: complete reviewed-content distribution archive.

The original MIT license is unchanged. Dependency licenses and notices are in
`licenses/` and the supplied `LovyanGFX-license.txt`. This review package is
prepared locally; publication requires the maintainer's separate approval.
