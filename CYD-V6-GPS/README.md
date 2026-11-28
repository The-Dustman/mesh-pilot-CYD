# CYD V6 public GPS adaptation — 0.22.1-public

The complete local review package is in [v6-public](../v6-public/README.md),
including separate ILI9341/ST7789 firmware, source, the guarded Windows flasher,
checksums, regression reports, dependency notices and installation instructions.
The [device photo](../v6-public/cyd-devices.png) accompanies that README.

This is a separately maintained adaptation of
[Mesh Pilot by Chris Raynerd](https://github.com/chrisraynerd/mesh-pilot).
The original MIT copyright and license are preserved. Dependencies retain their
own notices; see [modification attribution](../v6-public/MODIFICATIONS.md).
It is not an official Mesh Pilot or MeshCore release.

Breadcrumb and wardriving modes independently select existing radio channels.
Both destinations start unassigned and sharing requires explicit opt-in after
boot or reconnection. GPS comes from a compatible MeshCore companion radio.

The V6 snapshot is separate from the repository root's newer upstream source.
See [validation and hardware acceptance limits](../v6-public/VALIDATION.md).
This package is prepared for maintainer review; publication is a separate step.
