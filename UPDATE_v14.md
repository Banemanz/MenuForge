# v0.14 — special screens and consistent styling

## Changes
- Page 5 and 38 have dedicated native render-target capture paths rather than ordinary live rows. A configurable viewport retains native map and key-binding content. The map Back button is independently editable and cannot overlap its panel in newly exported workspaces.
- Scoped input adapters at Hoodlum callsites 0x58008D (0x5773D0) and 0x58006C (0x57EF50) inverse-map mouse coordinates while the original routines run, restoring the original coordinates afterwards. No game table is rewritten. Native fallback when callsite checks, device, capture or layout validation fail. Both special screens share the existing ExperimentalMapWidget INI enable flag; their capture failure latches are independent.
- Explicit per-row color disables the native heavy black outline. Live title baking is selectable through `baked_title` (HST1 final word bit 0); dynamic Options and mission pack backgrounds retain the baked title during composition. The bundled theme uses matching static/live titles and readable row colors.
- Statistics and mission brief now have an explicit panel background (`panel_fill`) in compiled live artwork. Existing panel capture supplies actual native content.
- Workspace schema 5; previous schema 4 map sidecars remain importable. Native menu identity unchanged. New editor default map widget is enabled; key-binding page has a content widget.

## Evidence and limitations
User v0.13 log confirms successful Options (relocated table), Audio, Display, Controller, Language, Start and Stats rendering. Map visit did not render custom. v0.14 newly added special capture/input paths require real game testing; mock testing is not functional parity. Native map legend and control binding table remain captured as a group, not separately editable controls. Mod Loader's separate page 44 is native. Brief content needs an active mission to exercise live text. Arbitrary runtime fonts, full bitmap reconstruction, direct radio-icon input, independently editable map blips/legend and individual bindings remain unfinished. No original files modified. Background-only fallback disabled by default.
