# Hudimizer v0.23

[Element controls, workspace saves and background motion](UPDATE_v23.md) • [Technical handoff](new%20chat/V23_HANDOFF.md)

# Hudimizer v0.22

[Preset gallery, editor and selection effects](UPDATE_v22.md) • [Technical handoff](new%20chat/V22_HANDOFF.md)

# Hudimizer v0.21

[Layer editor and pause layouts](UPDATE_v21.md) • [Technical handoff](new%20chat/V21_HANDOFF.md)

# Hudimizer v0.20

See [v20 changes](UPDATE_v20.md) for control row ordering, binding offsets, extended GXT import, stock anchors and fade curves. Windows cursor suppression is user-confirmed.

# Hudimizer v0.19

See [UPDATE_v19.md](UPDATE_v19.md). Scoped Windows cursor suppression; four custom font files per page; read-only native bitmap font reconstruction; custom station logos; explicit export installation dialog. Import original fonts from your own GTA installation. Exact vanilla appearance remains unfinished. Map renderer unchanged. Existing workspaces remain supported.

# Hudimizer v0.18

See [UPDATE_v18.md](UPDATE_v18.md): single native foreground cursor on replaced menus, direct radio logo selection, and clipped glyph rendering. Compatible with existing v0.17 workspaces; no asset re-export necessary.

# v0.16 — brief and content text roles

See UPDATE_v16.md. Four separately editable brief message blocks, scoped role styling for stats/map/key bindings, and expanded token handling. Both editor and ASI use the private text atlas. Export a new workspace for new records; original game assets are read-only.

# Hudimizer v0.14

Customizable GTA San Andreas classic PC Hoodlum frontend. See [UPDATE_v14.md](UPDATE_v14.md), [AGENTS.md](AGENTS.md) and [RUNTIME.md](RUNTIME.md). Earlier updates are historical.

## Install and edit
Back up your existing workspace. Copy compiled `Hudimizer.asi` and complete `hudimizer/` beside `gta_sa.exe` with ASI loader. Editor lives at `hudimizer/HudimizerEditor.exe`, automatically provisions portable Chromium. Import vanilla read-only or reopen a Hudimizer workspace, customize, and export to a separate directory. Replace the workspace only after successful export. No original game file writeback. F9 switches native/custom; `LiveRows=0` disables live-row replacement, `NativeContentBackgrounds=0` (default) disables background-only mode. Use a new workspace for v0.14 widget sidecars.

## Current scope
17 static and 24 live-row candidates (40 distinct, Options shared), plus 2 experimental special viewport paths. Dynamic Options navigation entries and mission pack availability are read from the live table. Live native text and slider data, editable row typography and placement, radio strip, stats/brief panels, three presets. Original rendering retained when capture is incomplete or unsupported. Map and key bindings have experimental dedicated viewport capture/input paths; gameplay testing and individual control customization remain pending. Native action bindings remain immutable. Full original visual fidelity not established.

## Build
`./Build-Linux.sh` tests and cross-compiles actual Win32 ASI using clang/LLD. Editor: `cd desktop && GOOS=windows GOARCH=amd64 CGO_ENABLED=0 go build -trimpath -ldflags='-s -w -H windowsgui' -o ../dist/HudimizerEditor.exe .` Copy editor to hudimizer/. Windows alternative builder not tested here. No Actions required. Validation logs in validation/.


## v0.15 text atlas
See [UPDATE_v15.md](UPDATE_v15.md) for current implementation and constraints. Use the matching editor and ASI with schema-6 export; optional `LiveTextAtlas=0` restores native text.

### v0.17
The Redefine Controls editor has separate foot/vehicle row presentation, and the global cursor inspector accepts optional custom art, size and hotspot. Default cursor is the original game cursor, not a Hudimizer-generated duplicate. See UPDATE_v17.md for validation and limitations.
