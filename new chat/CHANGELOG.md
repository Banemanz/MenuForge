# Development history (consolidated)

Detailed original release notes and old handoffs remain in [the v0.23 source snapshot](https://github.com/Banemanz/hudimizer/tree/3481792a19bfbb20b01ced97bb31f8b82d2190ca). This is a navigation summary, not new test evidence.

| Version | Main change |
|---|---|
| 0.7–0.9 | Freestanding device compatibility, portable browser, texture caching, import/export |
| 0.10–0.12 | Native presentation hooks, live row capture, widget geometry and validation |
| 0.13 | Dynamic menu identities, Options extensions and mission pack handling |
| 0.14 | Experimental special viewport paths |
| 0.15–0.16 | Live text/image atlas, content roles and four Brief blocks |
| 0.17–0.18 | Individual binding styling, cursor artwork, radio retuning and glyph clipping |
| 0.19 | Cursor suppression, four imported font slots and bitmap font reconstruction |
| 0.20 | Binding offsets/order, GXT import, anchors and fade curves |
| 0.21 | Layer editor and pause layouts |
| 0.22 | Preset gallery, editor search/redo and selection effects |
| 0.23 | Workspace save/rollback, motion backgrounds, radio grid, panel layout, relative binding heights, Latin atlas |
| Post-0.23 | Portable AI authoring guide, exclusive save lock, second verification, element bound fixes |

Historical notes can be retrieved using git show 3481792a19bfbb20b01ced97bb31f8b82d2190ca:UPDATE_v23.md (substitute desired file). Current engineering notes are HANDOFF.md and root technical reference documents.

Post-0.23 map overview: stock map image layer, native clickable map navigation tile, static button heights and page 05 viewport presets. No new native hooks.

Native map appearance: per-theme legend/blip/gang visibility, textured radar icon scaling/tint, configurable clear color, optional HST extension and primary disassembly audit.

Live pause overview player marker: signature-gated native position, native projection, source-region mapping and editable marker size/color. Map background setting kept independent of legacy HWR layout.

Legend component: independently configurable native legend anchor and panel RGB/opacity, paired guarded callsites, validation and editor controls.

Pause overview: native CODEWAY marker read-only trace decode, independently toggled player/waypoint with editable colors.

Build scripts now generate matching ASI/editor targets; map component regression included in native suite.
