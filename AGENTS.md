# CURRENT v0.28
Read `new chat/CURRENT.md` first. User-supplied HD starter maps in the development ZIP; preserve native option and source-only GitHub. Build both binaries and verify actual exports.

# CURRENT v0.27
Read `new chat/CURRENT.md` first. Use actual supplied map fixtures privately; do not bundle stock game assets. Preserve presets and native actions.

# CURRENT v0.26
Read `new chat/CURRENT.md` first; map quality and authored PNG alpha. Build matching ASI/editor, preserve presets and native actions.

# CURRENT v0.24.3
Read `new chat/CURRENT.md` first. User confirmed preview transparency works; contextual cleanup now reduces speckles. Keep presets unchanged and build both binaries.

# CURRENT v0.24.2
Read the latest section of `new chat/CURRENT.md` first. User prefers proportional expandable map viewports, not forced distortion. Build the matching ASI and editor, update AI guides, publish source only.

# CURRENT v0.24.1
Read the latest section of `new chat/CURRENT.md` first. Use the full development archive and matching editor/ASI. No GitHub Actions or preset changes.

# CURRENT v0.24
Read `new chat/CURRENT.md` and `desktop/web/For AI HTML/WORKFLOW.md` first. Preserve presets and native actions; source-only GitHub, no Actions. Build matching ASI and editor and supply update + full development ZIPs.

# Hudimizer — instructions for development agents

Read [new chat/HANDOFF.md](new%20chat/HANDOFF.md), [new chat/CHANGELOG.md](new%20chat/CHANGELOG.md), [RUNTIME.md](RUNTIME.md), [HOODLUM_EVIDENCE.md](HOODLUM_EVIDENCE.md), [CROSS_BUILD.md](CROSS_BUILD.md), [TXD_PIPELINE.md](TXD_PIPELINE.md), [RENDERER.md](RENDERER.md), [ASSET_DISCOVERY.md](ASSET_DISCOVERY.md), [SMOKE_TEST.md](SMOKE_TEST.md) and [PUBLISH.md](PUBLISH.md). For theme authors read the embedded [For AI HTML guides](desktop/web/For%20AI%20HTML/README.md). Source-only GitHub, no Actions. User confirmed Windows cursor suppression. Map viewport/overview, marker and legend work is now active; consult the current handoff for remaining boundaries. Target GTA SA classic PC Hoodlum 1.0 US x86. The active handoff supersedes historical scope and validation. Do not create more UPDATE_vXX.md files; maintain the consolidated handoff/changelog.

## Engineering contract (retained evidence)


Use the active handoff for the current status. Preserve native identity and user assets. Target the freestanding runtime.

## Primary evidence and ABI
- User supplied `SA IDB dump(3).zip` (105 textual assembly parts), `safunctionlist(3).txt` and three sample TXDs. These are NOT included in the Git bundle. Do not distribute original game binaries, IDB dumps or stock textures/fonts. Use Hoodlum assembly for addresses, calling conventions and control flow. GTA-Reversed/Plugin-SDK only as secondary semantic references. Verify E8/E9 signatures before any patch. See extracted/ and inventory/ for derived data, including direct-call candidates and uncertain boundaries.
- Menu table VA 0x8CE008, 44 x 226 = 9,944 bytes, 169 nonempty entries. Manager 0xBA6748, page offset 0x15D, selected slot 0x54. Keep native slot, action, GXT identity, target and save-slot semantics unchanged. Never dispatch arbitrary theme-provided addresses. Live Options modifications may be legitimate; do not globally reject modded table or hide Mod Loader actions. Use per-page compatibility check.
- Confirmed actual v0.8 gameplay: pause page 41 and options page 33 rendered on pure D3D9. v0.10 user log confirms layer/style hooks and pages 41/35 full, 0/2/5/33 hybrid; v0.11 live rows are not in-game verified. User screenshot showed low-res old texture. Do not promote a mock or compiler success into a gameplay claim.

## Canonical code and pipeline
- `runtime/freestanding/runtime.cpp` is the shipping ASI, not the historical SDK path `runtime/hudimizer.cpp`. `core.hpp` validates page textures and SFM and owns immutable identity and input bridge; `d3d.hpp` owns upload/cache/draw and restoration; `live.hpp` owns HST1/HLT1 validation; `map_capture.hpp` owns optional native-map offscreen capture; `live_calls.inc` exact Hoodlum callsite bytes. No extra Present, swapchain, device or browser in game. Keep pure-device support. D3D9Ex DEFAULT resources must not survive reset; current staging cache still incurs copy each frame. Map RT transient and opt-in.
- `desktop/` Go executable and embedded `desktop/web/` (data.js, studio.js, editor.js, desktop.js). Chromium provisioned on Windows; offline compile with installed browser and `HUDIMIZER_BROWSER`. HTML/CSS export uses actual Chromium to bake texture and regions; dynamic native content is separate background pass, never rasterize fake slider/save values into runtime layer. Generated `widgets.json` describes action types, not live values. Full static pages use baked DOM; native content pages use native positioning/controls, with scoped font, labels and slider styles. Do not promise arbitrary HTML inverse editing. Reopen validates canonical model, references, HST/HLT, widgets metadata.
- `presets/` original inspired styles (not Rockstar asset copies or pixel-perfect replicas). Full-theme/one-page preset retains action identity. Map element editor manipulates optional HST rect; experimental inverse mouse mapping exists, but actual gameplay must verify it. Stock fonts and font metrics require user's game files for authentic export; private atlas and native CFont fallback coexist.
- No writes to base GTA EXE/TXD/GXT. Export creates a new folder outside game and refuses overwrites; explicit Save uses a bound verified workspace, staging and rollback with an exclusive lock. User owns installed mods. Do not overwrite INI except freshly generated workspace. Keep browser portable and local, don't force user installation.

## Build/test
- `./Build-Linux.sh` (clang++, clang-cl, lld-link, Python, objdump, Go) builds x86 DLL and both editors, runs Go and ASan/UBSan tests and checks imports. `cd desktop && GOOS=windows GOARCH=amd64 CGO_ENABLED=0 go build -trimpath -ldflags='-s -w -H windowsgui' -o ../dist/HudimizerEditor.exe .` compiles GUI. Copy exe into exported workspace. Do not use Actions.
- Full Go integration: create fresh output parents; `HUDIMIZER_SAMPLE_DIR=/path/to/three/txds HUDIMIZER_SAMPLE_TXD=/path/to/fronten1.txd HUDIMIZER_INTEGRATION=1 HUDIMIZER_SMOKE_EXPORT=/tmp/fresh1 HUDIMIZER_HD_SAMPLE=1 HUDIMIZER_V09_IMPORT_EXPORT=/tmp/fresh2 HUDIMIZER_PRESETS_EXPORT=/tmp/fresh3 HUDIMIZER_BROWSER=/usr/bin/chromium HUDIMIZER_NO_SANDBOX=1 go test -v ./...` from desktop. No sandbox disable on user's Windows machine by default. `python tools/test_editor_ui_v10.py` tests UI in Chromium via inline scripts; no HTTP browser navigation in restricted container. Old tests `python -m unittest discover -s tests` plus C++ bridge. Check validation logs, hashes, and all 44 pages; use exact counts from actual run. 
- Preserve safe fallbacks and test failure state restoration. F9 vanilla/custom and reload HST/HLT cache; INI Enabled=0 disables hooks. `LiveNativeStyles=0` disables scoped native styling; `ExperimentalMapWidget=0` disables offscreen map. Keep map capture disabled in theme unless explicitly enabled. New hooks not tested on actual Windows; no ASI unload.


## Development priorities
See active handoff for next tasks and precise verification boundaries. Inspect all affected code paths and test editor/export/runtime parity. Keep source-only publishing; never claim an offline preview is actual gameplay. When adding fields, update model validation, exporter, native reader, editor UI, tests and embedded AI docs as appropriate. Maintain one current handoff and a concise changelog. Do not introduce unverified addresses or make native action identity editable.
