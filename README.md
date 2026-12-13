# Hudimizer

Customizable GTA San Andreas classic PC Hoodlum frontend. Edit all 44 page models with the desktop visual editor; actual native support varies by page. Existing game actions and dynamic values remain game-owned.

## Install and use
Close GTA, back up the existing workspace, and copy matching Hudimizer.asi beside gta_sa.exe with an ASI loader. Copy the full hudimizer folder beside it. HudimizerEditor.exe belongs inside that workspace. Open an existing workspace or import vanilla assets read-only. Export to a fresh parent outside the game, or use Save workspace/Ctrl+S on a bound workspace. Save recompiles 44 pages and retains a sibling backup. F9 compares native/custom. Never overwrite original GTA files.

## AI-assisted themes
Share the theme JSON and [For AI HTML guide](desktop/web/For%20AI%20HTML/README.md), or a complete workspace with its guide folder. The editable model is theme.json; numbered HTML/CSS are generated previews, not executable game menus. AI should return a separate edited JSON, which is imported and compiled in the editor. New exports include the guide automatically.

## Current capabilities
Static and live-row page candidates, native fallback, editable typography and decorative layers, individual radio artwork, adaptive radio grid, movable map/content panels, relative control-row heights, custom fonts and Latin text atlas, animated background presets, hover/press/selection styles and workspace saves. Native map capture, keybinding interactions, localized glyphs and exact vanilla appearance require actual game validation. Cursor suppression was confirmed by the user. See the [active handoff](new%20chat/HANDOFF.md) for boundaries.

## Build and development
Run ./Build-Linux.sh for freestanding Win32 ASI and native tests. In desktop: go test ./... and GOOS=windows GOARCH=amd64 CGO_ENABLED=0 go build -trimpath -ldflags='-s -w -H windowsgui' -o ../dist/HudimizerEditor.exe . . See [AGENTS.md](AGENTS.md), [CROSS_BUILD.md](CROSS_BUILD.md) and the [consolidated changelog](new%20chat/CHANGELOG.md). No Actions. Source-only repository; proprietary game assets not included.
