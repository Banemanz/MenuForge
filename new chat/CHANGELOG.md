# Development history (consolidated)

Detailed original release notes and old handoffs remain in [the v0.23 source snapshot](https://github.com/Banemanz/hudimizer/tree/3481792a19bfbb20b01ced97bb31f8b82d2190ca). This is a navigation summary, not new test evidence.

| Version | Main change |
|---|---|
| 0.41 | Inline caption styling, keyboard/controller focus order, imported Stats layout and trimmed pause routes |
| 0.40 | Multiline tinted labels, additional control and audio aliases, three settings layouts, route distance units and jump recovery |
| 0.39 | Live template labels, native settings aliases, stock option anchors and remaining route distance |
| 0.38 | Percentage and clock readouts, navigation actions, legend reflow, file and Brief anchors, earlier GPS retries |
| 0.37 | Independent marker visibility, route outline and opacity, four widget fill directions |
| 0.36 | Nested visual layers, live bindings, one-shot triggers, stock language fallback and route trimming |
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

### Native map terrain appearance and repeatable ASI build
- Map page 05 accepts an optional 128-byte HST1 record: terrain RGB at 112 (white default), surround-water RGB at 116, unrevealed overlay RGB at 120, flags at 124. Flags 0x100/0x200/0x400 enable water RGB/overlay RGB/overlay alpha respectively; low byte stores alpha. Earlier record sizes remain supported. No native menu action or discovery state changes.
- Scoped signature-checked Hoodlum calls: 58662A -> 727420 (tile vertex color), 5759C9 -> 728350 (overview sprite color), 57549D and 575917 -> 727B60 (water surround), 575B0E -> 727B60 (unrevealed overlay). All default to native appearance. In-texture water pixels are not isolated. Not yet verified in GTA.
- Actual complete Win32 ASI cross-compiled locally from verified Git blobs, SHA256 3e35b45d7ba8afa56844b83c02889e006f9f0693eab69914e74b6960f3df0efc. PE32 x86, all 30 KERNEL32/USER32 imports validated. Terrain regression passes 2,048 combinations with ASan/UBSan. Editor source integrated but not rebuilt here.
- **Build the ASI directly**: bash Build-ASI-Linux.sh. Requires clang-cl, lld-link, objdump, Python 3, no Go, Chromium, GTA, or workspace. Output dist/Hudimizer.asi. In subsequent chats use the downloadable runtime source snapshot rather than relying on network clone or rebuilding the full editor. Keep GitHub source-only.

Live pause-map coordinate blips with native visibility/discovery gating, sprite allow-list, independent size/color, legacy projection alignment fix and centered map artwork option. Batched marker rendering and regression tests; complete local x86 ASI build.

Authored pause map crop, custom PNG import, live marker clipping, inspector reentrancy fix; complete local Windows editor and ASI build, Linux editor, 44-page save/export regression and reusable full development archive.


Exclusive custom static/live-row input: native early hover bypass and slider latch clear; same-slot click ownership, opaque black-based fades. Optional native pause map preview widget, HWR3 record, overlap validation and marker toggles; defaults/presets untouched. New tests for input, fade, map projection, export/reopen and UI.


v0.24 — reusable live map preview on 16 static pages; + Add Element picker; map-only PS2 stretch, alpha key, independent recolor, four edge fade controls; HWR4/HWR5; current AI authoring guides and actual compiled editor/runtime.


v0.24.1 — free-aspect map resizing by default, explicit fit/fill controls, placeholder fades, fixed-function map edge fade mesh and water-shader failure fallback with HRESULT. No presets or record format changes.


v0.24.2 — proportional cropped live preview, explicit fit/stretch, cached native water key with direct RGB/DXT lock and one-time render/readback fallback, matching marker UVs, HWR6, regression tests.


v0.24.3 — remove locally supported chroma-compatible residual water speckles, strict-key escape hatch, editor reference processing cache, session-only map PNG import and copy/paste live map widget across supported pages. No preset or record changes.

v0.25 — Nightshift starter theme, complete precompiled 44-page install, default native pause-map and radio layout, coherent panels and dialog styling. Bound Chromium renderer lifetime to 11 pages per session. Matching editor starter JSON and actual export verified; no new native runtime hooks.


v0.26 — connected chroma-bounded water mask, mixed shoreline matte, invisible RGB bleed, alpha-aware 2× cartographic scaling, actual transparent PNG import into independent map widgets (HMP1), verified per-page artwork export/reopen, clipboard replacement, editor mask parity. No new native hook addresses or preset changes.

v0.27 — opponent-color water classification, bounded gap repair, wider local foreground/water fit, deblock and alpha-aware anti-ringing cubic/diagonal 2x reconstruction, reference water sampler, real-image probe and synthetic regressions. Existing workspaces/presets unchanged.


v0.28 — supplied transparent and watered 2048² starter art, clickable pause map alias (optional read-only), page 05 exclusive Back handling and scoped outside-viewport mouse input, larger themed default Map page, compatible named preset geometry, native click and real Chromium raster regression tests.


v0.29 — MenuForge rebrand, exact lossless MFC1 disk envelopes, verified old-workspace compact-copy migration, shared portable browser fallback, detailed current finishing queue. No changes to native hooks, layout or rendering fidelity.

## v0.42

Spatial custom buttons, italic and dim template spans, stock Options anchors and a separate Mod Loader area, gold route on new stock imports, independent driving GPS with diagnostics and a legacy theme override.

## v0.43

Fresh installs default to independent driving GPS. Added missed-turn and height checks, scissor reset, bounded diagnostics, a radar visibility readout and mission pack layout. Cancelling the map studio no longer creates an empty style.

## v0.44

Corrected file screen footer anchors, added keyboard navigation and pointer ownership in the map studio, optimized radar clipping and line geometry, and subdivided long driving route dashes.

## v0.44.1

Remove the vehicle requirement for the HUD route. Add readable once-per-session diagnostics for HUD entry, configuration, provider conflicts and rendering.
