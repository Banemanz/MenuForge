# v0.44 release gate

Verify stock radar with solid and dashed lines, real file lists and long localized text on pages 09, 10 and 16. Retain the v0.43 hardware checks.

# v0.43 release gate

Verify a fresh install on stock radar in a vehicle, old INI migration, mission pack labels, controller input and D3D9Ex resets in GTA. Keep the HD files private.

# v0.42 release gate

- Verify stock radar GPS on a real drive including missed turns, tunnels, destination changes and clearing.
- Check physical controller navigation, Options with Mod Loader, font clipping and reset on D3D9 and Ex.
- Continue comparison of stock layouts and address shared focus for aliases.

# v0.41 status

- Connected locally — inline accent and emphasis, native-slot focus ordering and underline, Stats anchors, pause route clipping from player progress.
- Runtime only — selection follows native keyboard/controller events. The editor simulates a selected slot.
- Partial — shared focus for aliases of the same slot, single accent per label, approximate stock spacing and limited projection near the beginning of the route.
- Requires GTA — controller repeat and transitions, Stats comparison, GPS continuity at junctions and D3D9Ex state.
- Open — independent non-native actions, spatial navigation, font runs and exact stock parity.
- Missing native evidence — new stat sources and direct arbitrary callbacks.

# v0.40 status

- Connected locally — multiline captions, tint and alignment, six more eligible native actions, imported settings rows and GPS thresholds.
- Runtime only — displacement-triggered route refresh.
- Partial — 64 symbols per caption, one style per label, estimated stock spacing and native Enter semantics.
- Requires GTA — real station controls, focus and transitions, mouse and joypad layouts, live route changes and GPU state.
- Open — mixed typography, complex script shaping, custom keyboard focus and full visual parity.
- Missing native evidence — additional stat readers and direct arbitrary callbacks.

# v0.39 status

- Connected locally — template authoring and rendering, MFQ5 export and reopen, selected setting aliases, three stock option layouts and remaining route distance.
- Runtime only — live page age, waypoint candidate and cached road projection.
- Partial — single-line templates, export-host font coverage, native Enter semantics and estimated stock spacing.
- Requires GTA — settings behavior, real route readout, D3D9Ex reset, controller navigation and comparison against populated stock pages.
- Open — rich text, bidirectional shaping, custom controller focus and complete stock layout parity.
- Missing native evidence — additional stat readers and arbitrary callbacks.

# v0.38 status

- Connected — numeric live readouts, navigation aliases on animated layers, optional legend compaction, selected stock page anchors, GPS miss recovery.
- Runtime only — sampling game time, motion-dependent route retry.
- Partial — text supports percentages and game time. Action targets are native Back, menu and Resume only. Reflow preserves original panel dimensions.
- Requires GTA — controller coexistence, actual transitions, two-column legend, live route recovery, stock comparisons and driver state.
- Open — string templates, editable text format and typography, controller focus on custom-only controls and complete stock parity.
- Missing evidence — additional gameplay stat readers and safe native callbacks beyond existing slot dispatch.

# v0.37 status

- Connected locally — page 05 map and legend masks, category editing, route opacity and outline, directional binding fills.
- Runtime only — existing driving compatibility switches and native source sampling.
- Partial — intercepted sprites only, native legend spacing, single-layer fill clipping, visual hierarchy and stock reconstruction.
- Requires GTA — waypoint continuity, native input, sprite visibility, real driving reroutes and D3D state restoration.
- Open — interactive in-game category filtering, compacted legend layout, text interpolation and custom action dispatch.
- Missing native evidence — safe changes to legend layout iteration and additional stat readers.

# v0.36 status

- Connected and locally tested — page-local visual parents, normalized bindings, fill and opacity, threshold activation, one-shot timelines, editor simulation, group drag, language fallback and cached road trimming.
- Runtime only — player-zero health and armour values, live clock and player flags. The editor simulates their percentages.
- Partial — visual nesting covers motion and visibility. Numeric inspector coordinates are absolute. General native action dispatch, custom button ownership and text interpolation remain open.
- Requires GTA — HUD value accuracy, actual route continuity, controller behavior and stock pixel comparisons.
- Missing evidence — isolated player preview and additional native stat accessors.

# v0.35 implementation checklist

| State | Feature and next verification |
| --- | --- |
| Connected and locally exercised | Page 05 driving visibility and width, style serialization, editor street and radar preview, native action lookup and slot selection, lossless packing, station and cursor reconstruction from synthetic inputs |
| Implemented without editor control | DrivingGPS master switch, DrivingGPSWidth override and RoadRouting compatibility mode in menuforge.ini |
| Partial | Native action registry is a searchable view of the existing table. No new dispatch. Vanilla reconstruction still approximates geometry, text scale, background fragments, helper placement and conditional screens. Existing independent motion, map widgets and legend styling need further live review. |
| Requires GTA | Driving call timing, native search results, actual rerouting, live overlay depth and reset, player/target validity, controller and F9 behavior, mod load order, original multilingual assets |
| Not implemented in this revision | Generalized binding expressions, nested widget ownership, arbitrary action dispatch, additional animation triggers, sound editor, turn announcements, ETA and detached routes beyond the stock graph |
| Missing verified native evidence | Isolated live 3D character preview and safe accessors for additional player and save data. Verify each calling convention and ownership boundary before integration. |

# v0.34 live checks

Validate vehicle node coverage, one-way roads and cross-city limits in GTA. Check other path providers and map replacements separately. Gameplay minimap navigation remains open.

# v0.33 live priorities

Check both GPS load orders, modified map projection fallback, distance near edges, stock multilingual imports and hardware D3D9Ex uploads. Road pathfinding remains external.

# v0.32 priorities

Read [V032_HANDOFF.md](V032_HANDOFF.md) first. v0.31 is on main. The v0.32 source and binaries remain local. Prioritize the live checks in SMOKE_TEST.md, especially fullscreen pointer calibration, Ex transfers and Windows startup. Road routing remains open. Older sections below are historical.

---

# MenuForge finishing queue — for Work / Codex / Astra

## v0.31 progress

The local candidate implements independent two-endpoint foreground loops, scaled legend geometry and PNG radar art. See V031_HANDOFF.md. Confirm in game, profile transfers and check overlapping blips. Future work includes arbitrary keyframes, live entity markers and direct manipulation of timelines. Prior sections describe historical priorities.


Read CURRENT.md first. Do not redo working components or treat old historical notes as latest. Source repository Banemanz/MenuForge; preserve all 44 page keys/169 native slots, native table hash, original GXT/action identities and user themes. Target Hoodlum 1.0 US x86, pure D3D9 and D3D9Ex; no new device, Present, or game-file changes. No GitHub Actions; build both binaries locally. User wants total visual frontend control with low overhead, practical editor, actual game-compatible outputs, not perpetual speculative work.

## v0.30 status

See V030_HANDOFF.md first. Gesture cancellation, per-ID scale/tint/opacity, separate legend sprite appearance and hidden rows, shared scene motion for chosen layers and cropped dirty-region requests have local coverage. Remaining work includes native gameplay confirmation, artwork replacement, independent label and panel scaling, independent layer timelines and real device profiling. The following backlog preserves the original scope.

## P0 — integration and regression
1. Validate v0.30 on actual game: disable old Hudimizer ASI, verify MenuForge.ini section, main/pause and options, Back/Resume, save/load/modal, radio, map click, native Map pan/zoom/waypoints, keyboard/controller, Alt-Tab, F9, modloader options. Collect log and exact page screenshots, distinguish actual gameplay from mock COM/browser tests.
2. MFC1: profile page transitions / first asset load on target low-end PC; current decoder is bounded lossless with exact tests. Do not replace with DXT/BCn or shrink atlases to save disk. GPU residency is unrelated to disk packing. Add page-switch benchmark and fuzz malformed envelopes, test mixed raw/packed and unsupported files. Avoid repeated full-image decode per frame; keep existing lifetimes. Maintain all decoded hashes and no reraster migration.
3. Audit interactive map page 05 input changes (v0.28) against actual Hoodlum disassembly and native control paths. Back region stays separate from map gestures. Scoped mouse mode/button clears restore even on fallback. Test gestures across viewport boundary and mouse/controller mode changes. Fix real bugs before widening scope.
4. D3D9Ex upload: high-res HD preview 16 MiB transient DEFAULT upload can be costly. Study Reset vs ResetEx and wrapper behavior, use safe persistent texture only after verified lifecycle handling; otherwise preserve current reset-safe path. Test pure devices, device loss, F9, and state restoration.

## P1 — complete independent map controls
- Full interactive map uses native PrintMap capture and existing styles; water shader still not game-verified. Separate map terrain from legend/markers where possible; reuse safe alpha processing or genuine terrain mask, not per-frame CPU readback. Need correct map inverse pointer transform, no undiscovered markers revealed. Avoid substituting arbitrary art for interactive native map until projection and zoom are fully verified. User HD map already available for preview, modded native option retained.
- Independent legend scaling/layout: existing verified DrawWindow and DrawLegend callsites support position/fill, not scaling. Audit native calls and scope fonts/icon geometry, clipping and state. Preserve legend list and native logic.
- Individual radar icon art/scale/tint: hook only verified frontend sprite callsites; avoid changing minimap. Define stable sprite IDs and per-icon editor controls. Validate native and custom alpha, icon geometry and fallback.
- Dynamic preview entity/contact markers: current coordinate markers use bounded read-only trace decoding, excluded unsupported entity/contact types. Use original game visibility/discovery/filter rules, stale-handle guards and safe positions; no unverified pointer dereference. Offscreen clipping and marker crop projection must match viewport.
- Optional interactive embedded preview: only when explicit; retain read-only mode and click-to-map. Do not call PrintMap on arbitrary pages or duplicate game menu actions. Solve wheel/drag gesture ownership and page context first.

## P2 — visual authoring breadth
- General independent layer animation/timeline (currently motion background only), transforms and interpolation, per-layer ordering; preserve native input semantics and no per-frame browser. Extend records with versions/validation and backwards compatibility. Use GPU for cheap transforms rather than baking redundant per-frame textures.
- Editor UX: explicit element hierarchy, add/duplicate/remove/reorder, property search, numeric geometry, copy across pages, preview native live placeholders, responsive panel layouts, save status and error reporting. Preserve default presets unless requested. Test actual Chromium input with screenshots; render real generated pages and check overlap.
- Native content parity: stats/brief, save dialogs, controller settings, row-dependent slider/text values, Mod Loader extension rows. Audit every native action and native draw ownership; actual native code authoritative. Do not label background-only fallback as full replacement.
- Default themes: Nightshift and IV/V/RDR-inspired visual styles, HD starter assets supplied only in release. Do not silently replace existing user theme/art. Support own PNG, preserve author alpha, original native fallback.

## Acceptance checklist for each change
Read relevant Markdown and actual source, inspect Hoodlum evidence before native changes, update editor model + exporter + runtime + validator together; test malformed/legacy formats and all affected pages, full 44-page export/reopen, native ASan/UBSan suite, Chromium interaction when relevant, Win32 ASI and x64 editor compile, compare source hashes to GitHub, full install + update + development archives with current docs. No raw executable/IDB/stock textures/fonts in public source. Clearly list actual game verification outstanding. The user will test game locally; never claim synthetic tests prove driver behavior. Keep a concise CURRENT.md with exact changed paths, format offsets, tested cases, failure modes, and next steps.
