# Changelog

## 0.22.1-public

- Replace fixed GPS destinations with independent breadcrumb/wardriving pickers
  using the connected radio's existing named channel list.
- Default both destinations to unassigned. Save bindings, never sharing state.
- Validate radio identity, slot, exact name and channel-key fingerprint.
- Query and validate the selected radio channel immediately before each report.
- Stop affected sharing after a missing/changed destination; require explicit
  reselection and opt-in. Stop sharing on disconnect, scan and connection change.
- Preserve GPS timing, clock following, diagnostics, logs, message size limits,
  no-retry behavior, existing messenger tools, touch polling and orientation.
- Generalize default location text, serial-port prompts, documentation and test
  fixtures; omit private settings and infrastructure from the public payload.
- Strip workstation paths from newly compiled firmware strings.
- Retain the original MIT copyright and expand packaged dependency notices.
- Add native channel/persistence regressions and recursive release auditing.

The previous V6 working package is not modified by this release preparation.
