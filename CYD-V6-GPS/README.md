# CYD V6 GPS — Mesh Pilot 0.22.0

An independently maintained CYD adaptation of [Mesh Pilot by Chris Raynerd](https://github.com/chrisraynerd/mesh-pilot). The original project and contributors provide the foundation for this work. The application retains the original MIT license and copyright; dependencies retain their own licenses and notices. This is not an official Mesh Pilot or MeshCore release.

## V6 features

- Classic ESP32 CYD support with separate ILI9341 and ST7789 display profiles.
- GPS telemetry and clock synchronization through a compatible MeshCore companion radio (not a directly wired GPS module).
- Opt-in breadcrumb and wardriving reports, with local report logs.
- Windows/PlatformIO flasher with firmware checksum verification, full flash backup and guarded partition migration.

## Distribution status

The V6 package is being revised for public distribution. Do not upload or install the earlier development package. The intended distribution includes `CYD-V6-GPS.zip`, both display firmware binaries, the Windows launcher, Python flasher and tests, `source.zip`, checksums, release instructions and license notices. Do not flash until the complete package is available.

## Important limitations

The V6 package targets a 4 MB classic ESP32 CYD with resistive touch, not an ESP32-S3 or Heltec. PlatformIO is required by the supplied Windows launcher. The partition migration removes the second app slot; retain the full flash backup. GPS features require a compatible companion radio. The public firmware package is pending removal of development-specific reporting channel names. Location sharing must remain disabled by default, and reporting destinations must be explicitly configured before use. Channel credentials are not distributed. Location reports may contain sensitive information.

The supplied release notes report successful compilation of both profiles and ILI9341 startup verification. Visual display/touch checks, live GPS integration and actual channel reception remain separate acceptance checks. See the supplied `README.txt` after upload for full instructions and limitations.
