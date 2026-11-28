# Public release validation

Release: **0.22.1-public**, prepared 2026-11-27 for maintainer review.

## Completed checks

- Both default PlatformIO environments build: `cyd_ili9341_fix` and
  `cyd_st7789_fix`. Their application images are packaged separately.
- All eight portable C++ regression programs pass with assertions enabled,
  including the added channel-selection suite and aggregate core fixtures.
- All eleven existing mocked flasher tests pass. They use no attached hardware.
- Three added audit regressions pass, including recursive ZIP scanning, PEM
  key material detection and rejection of backups/image metadata problems.
- Source, application binaries and recursively expanded source/distribution
  archives pass the included heuristic audit with an additional local private
  identifier deny policy. No device backup, configuration dump, build cache or
  credential store is included. Public dependency copyright notices remain.
- The original Chris Raynerd MIT LICENSE is preserved byte for byte. Dependency
  license notices are included beside source and binaries.
- The supplied device photo was re-encoded as RGB PNG with only IHDR, IDAT and
  IEND chunks. No EXIF, GPS, text, timestamp or color-profile metadata remains.
  Visual inspection found no coordinates or other visible location information.
- SHA-256 checksums cover all loose release files and the source archive.
  Archive contents are verified against the loose payload and ZIP CRC checks.

The machine-readable regression and privacy reports are in `validation/`.
Private audit patterns, local compiler caches and build logs are intentionally
kept outside this public payload.

## Physical acceptance still required

Compilation and host tests do not establish physical touch, display, Bluetooth,
storage, radio firmware compatibility, GNSS accuracy or over-the-air delivery.
This public revision has not been flashed to a physical board during release
preparation. Before recommending a hardware combination, manually verify:

1. Each display variant, calibration, Flip 180, chat and stored configuration.
2. Both destinations start unassigned on fresh preferences and off at every boot.
3. Independent selection persists; scanning, disconnecting and reconnecting stop
   sharing without losing choices. Selecting a destination never enables a mode.
4. With deliberate opt-in only, missing, renamed, moved or re-keyed channels and
   another radio prevent a report and require renewed configuration/enablement.
5. GPS clock, invalid/stale fix pauses, breadcrumb movement/stationary timing,
   wardriving intervals, log export/full-storage handling and send evidence.

Channel configuration can change after any query. The companion protocol offers
no atomic compare-key-and-send command; the implementation queries immediately
before each report and refuses a mismatch. Reconfigure channels with sharing off.

This package is staged locally. No Git push, release upload, repository visibility
change or other publication is part of this preparation.
