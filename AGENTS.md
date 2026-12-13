# CURRENT v0.23
Read UPDATE_v23.md and new chat/V23_HANDOFF.md. Cursor suppression confirmed. Preserve native actions and map internals. Source only on GitHub. No Actions.

# CURRENT v0.22
Read UPDATE_v22.md and new chat/V22_HANDOFF.md. Windows cursor suppression confirmed by user. Keep native actions and maps intact. Source-only GitHub, no Actions.

# CURRENT v0.21
Read UPDATE_v21.md and new chat/V21_HANDOFF.md. Cursor confirmed. Preserve native identity. GitHub source only, no Actions.

# CURRENT v0.20
Read UPDATE_v20.md and new chat/V20_HANDOFF.md first. Earlier sections are historical. Windows cursor suppression confirmed working by user. Map icon and legend work deferred. Keep GitHub source only. No Actions.

# v0.18 current work

Read UPDATE_v18.md and new chat/V18_HANDOFF.md first. The stock shadow itself was the likely second cursor; distinguish native foreground/shadow sites and do not draw a synthetic cursor. Direct logo retuning and bounded glyphs added. Actual gameplay unverified; retain original input/fallback, no original file writeback, no Actions.

# v0.17 current work

Read UPDATE_v17.md and new chat/V17_HANDOFF.md first. User confirmed Brief satisfactory in v16. Control rows now have independent presentation with native geometry; default synthetic cursor removed, optional private custom cursor. Both still need actual gameplay verification. Leave internal Mod Loader pages native for now. Do not claim row reordering or full parity.

# v0.16 current work

Read UPDATE_v16.md and new chat/V16_HANDOFF.md first. Brief four message blocks and native text roles are implemented but not game-verified. Old v0.15 logs confirm menu paths, not glyph presentation. Keep original actions/native data intact. Do not count role-level styles as individual control or visual parity. Compile locally and publish source without Actions.

# Current v0.15 priorities

Read UPDATE_v15.md and new chat/V15_HANDOFF.md first. Live per-row glyph atlas and image replacements now implemented; native text fallback for unsupported strings. Map/keybind viewport rendering confirmed in user v0.14 log, not full functionality. Special text hooks experimental. Continue independent text elements, map legends, keybinding rows, brief/stats and Mod Loader pages. No background-only completion; no original assets overwritten.

# Current v0.13 priorities

Read UPDATE_v13.md and new chat/V13_HANDOFF.md first. Options no longer deliberately excludes Mod Loader from the live-row path; verified table operand relocation, safe semantic mapping, extension rectangle and conditional mission packs. 40/42 candidates, NOT completed or verified in game. Background-only does not count. Map/keybind and live widget completeness are the main outstanding work.

# Current v0.12 priorities (supersedes historical scope below)

Read UPDATE_v12.md and new chat/V12_HANDOFF.md first. Background-only mode is not completion and defaults off. Full replacement candidates: 17 static + 19 live, conditional on verified capture; never claim all 42 pages complete. Preserve native actions, original files and existing D3D9 device. Next: conditional mission pack and keybind rows, processing dialogs, map mouse transforms, individual live fonts/geometry, original asset fidelity. Compile locally; distinguish offline and game tests.

# Hudimizer — engineering contract

Read UPDATE_v11.md, RUNTIME.md, HOODLUM_EVIDENCE.md, CROSS_BUILD.md, TXD_PIPELINE.md and new chat/V11_HANDOFF.md before editing. Earlier UPDATE_v*.md describe historical releases, not current guarantees. User wants practical implementation, local compiled ASI and intuitive desktop editor; no GitHub Actions usage (quota exhausted). Target GTA San Andreas PC classic Hoodlum 1.0 US x86; Plugin-SDK 2025-10-25 only where necessary. Do not replace game files. Keep existing ASI-adjacent `hudimizer/` workspace and editor EXE inside it.

## Primary evidence and ABI
- User supplied `SA IDB dump(3).zip` (105 textual assembly parts), `safunctionlist(3).txt` and three sample TXDs. These are NOT included in the Git bundle. Do not distribute original game binaries, IDB dumps or stock textures/fonts. Use Hoodlum assembly for addresses, calling conventions and control flow. GTA-Reversed/Plugin-SDK only as secondary semantic references. Verify E8/E9 signatures before any patch. See extracted/ and inventory/ for derived data, including direct-call candidates and uncertain boundaries.
- Menu table VA 0x8CE008, 44 x 226 = 9,944 bytes, 169 nonempty entries. Manager 0xBA6748, page offset 0x15D, selected slot 0x54. Keep native slot, action, GXT identity, target and save-slot semantics unchanged. Never dispatch arbitrary theme-provided addresses. Live Options modifications may be legitimate; do not globally reject modded table or hide Mod Loader actions. Use per-page compatibility check.
- Confirmed actual v0.8 gameplay: pause page 41 and options page 33 rendered on pure D3D9. v0.10 user log confirms layer/style hooks and pages 41/35 full, 0/2/5/33 hybrid; v0.11 live rows are not in-game verified. User screenshot showed low-res old texture. Do not promote a mock or compiler success into a gameplay claim.

## Canonical code and pipeline
- `runtime/freestanding/runtime.cpp` is the shipping ASI, not the historical SDK path `runtime/hudimizer.cpp`. `core.hpp` validates page textures and SFM and owns immutable identity and input bridge; `d3d.hpp` owns upload/cache/draw and restoration; `live.hpp` owns HST1/HLT1 validation; `map_capture.hpp` owns optional native-map offscreen capture; `live_calls.inc` exact Hoodlum callsite bytes. No extra Present, swapchain, device or browser in game. Keep pure-device support. D3D9Ex DEFAULT resources must not survive reset; current staging cache still incurs copy each frame. Map RT transient and opt-in.
- `desktop/` Go executable and embedded `desktop/web/` (data.js, studio.js, editor.js, desktop.js). Chromium provisioned on Windows; offline compile with installed browser and `HUDIMIZER_BROWSER`. HTML/CSS export uses actual Chromium to bake texture and regions; dynamic native content is separate background pass, never rasterize fake slider/save values into runtime layer. Generated `widgets.json` describes action types, not live values. Full static pages use baked DOM; native content pages use native positioning/controls, with scoped font, labels and slider styles. Do not promise arbitrary HTML inverse editing. Reopen validates canonical model, references, HST/HLT, widgets metadata.
- `presets/` original inspired styles (not Rockstar asset copies or pixel-perfect replicas). Full-theme/one-page preset retains action identity. Map element editor manipulates optional HST rect, capture controller/keyboard only; mouse fallback until correct transform proven. Stock fonts and font metrics require user's game files for authentic export; current bitmap-font styling uses native CFont only.
- No writes to base GTA EXE/TXD/GXT. Export creates new folder outside game and refuses overwrites; backup existing customizations. User owns installed mods. Do not overwrite INI except freshly generated workspace. Keep browser portable and local, don't force user installation.

## Build/test
- `./Build-Linux.sh` (clang++, clang-cl, lld-link, Python, objdump) builds x86 DLL, runs ASan/UBSan tests and checks imports. `cd desktop && GOOS=windows GOARCH=amd64 CGO_ENABLED=0 go build -trimpath -ldflags='-s -w -H windowsgui' -o ../dist/HudimizerEditor.exe .` compiles GUI. Copy exe into exported workspace. Do not use Actions.
- Full Go integration: create fresh output parents; `HUDIMIZER_SAMPLE_DIR=/path/to/three/txds HUDIMIZER_SAMPLE_TXD=/path/to/fronten1.txd HUDIMIZER_INTEGRATION=1 HUDIMIZER_SMOKE_EXPORT=/tmp/fresh1 HUDIMIZER_HD_SAMPLE=1 HUDIMIZER_V09_IMPORT_EXPORT=/tmp/fresh2 HUDIMIZER_PRESETS_EXPORT=/tmp/fresh3 HUDIMIZER_BROWSER=/usr/bin/chromium HUDIMIZER_NO_SANDBOX=1 go test -v ./...` from desktop. No sandbox disable on user's Windows machine by default. `python tools/test_editor_ui_v10.py` tests UI in Chromium via inline scripts; no HTTP browser navigation in restricted container. Old tests `python -m unittest discover -s tests` plus C++ bridge. Check validation logs, hashes, and all 44 pages; use exact counts from actual run. 
- Preserve safe fallbacks and test failure state restoration. F9 vanilla/custom and reload HST/HLT cache; INI Enabled=0 disables hooks. `LiveNativeStyles=0` disables scoped native styling; `ExperimentalMapWidget=0` disables offscreen map. Keep map capture disabled in theme unless explicitly enabled. New hooks not tested on actual Windows; no ASI unload.

## Next architecture
1. Verify v0.10 in actual GTA across settings/save/map/control screens and Mod Loader options; use logs only for actual issues. Fix hook/layer ordering and scope if needed.
2. Native map input coordinates and bounds inverse transform (mouse hit-testing, legend, zoom, blip placement) against Hoodlum, then reset-safe capture caching; current map widget is controller/keyboard only and clips whole native map view, not custom tile rendering.
3. Per-widget native layout/input for settings, individual sliders/toggles and save-slot visual cards; avoid changing native preferences or save semantics. Add actual live value extraction and retained widget renderer. Keep native fallback.
4. Original bitmap glyph metrics/atlas export, original background overlays/conditional geometry, aspect handling and differential pixel reference capture; cannot claim vanilla 1:1 before comparison. Font tint/style now hooked for standard native menus, but editor preview uses approximate fonts. 
5. richer animation/transitions, icon assets, true cross-page navigation/tabs and styles; D3D9Ex cache optimization. Improve editor UX, full HTML import without silently dropping edits.
6. Publish complete Git checkout without Actions, release only after real milestone. Direct Git DNS unavailable in current container; GitHub has partial AGENTS and live.hpp commits only. Full source available in local Git bundle; do not mistake remote stub for full code. 

## v0.11 live rows
See UPDATE_v11.md. Treat 10 additional candidates as experimental until actual capture and inputs are verified. Preserve all native side effects; capture is frame-local and fail-closed. No full replacement of Mod Loader, map, statistics or brief yet.

## v0.14 continuation
Read UPDATE_v14.md and new chat/V14_HANDOFF.md first. v0.13 user log confirms relocated Options, Audio, Display, Controller and Stats render. Page 5 remained vanilla. v0.14 experimental map/key binding viewport paths and scoped inverse pointer adapters are not yet game tested. Do not count grouped native content as fully editable.
