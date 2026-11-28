# Attribution and modifications

Mesh Pilot was created by **Chris Raynerd**:
<https://github.com/chrisraynerd/mesh-pilot>.

The original `Copyright (c) 2026 Chris Raynerd` MIT license is retained verbatim
in `LICENSE`. This fork does not claim authorship of the original project.

This directory contains a separately maintained CYD V6 adaptation, prepared for
<https://github.com/The-Dustman/mesh-pilot-CYD>. It is based on the supplied V6
0.22.0 snapshot and is versioned **0.22.1-public**. It does not replace or claim
to incorporate the repository root's later upstream development features.

CYD fork changes include the LovyanGFX ILI9341/ST7789 compatibility profiles,
touch polling and saved orientation, the guarded backup/migration flasher,
radio-GPS telemetry and clock following, opt-in breadcrumb and wardriving
reports, and local report logs. The public revision adds independently selected,
persistent, radio-bound destinations, a channel picker, fresh pre-send channel
checks, and publication/privacy regression tooling.

Contributor modifications are distributed under MIT, subject to the original
copyright and each dependency's separate notices. No dependency is relicensed.
The flasher, public documentation and release tooling are fork additions.

The public distribution contains no maintainer channel names, channel secrets,
Wi-Fi credentials, paired-radio identities, private infrastructure settings,
device backups or machine-specific upload port. Runtime user data remain local
to the device and, when the user runs the flasher/export, their private files.

This is an independent fork, not an official release from the original author,
MeshCore, Espressif or the display-library maintainers.
