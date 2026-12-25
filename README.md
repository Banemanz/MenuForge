# MenuForge v0.44.1

The v0.44.1 ASI shows the same road route on foot and in vehicles. See [radar troubleshooting](new%20chat/V0441_HANDOFF.md).

See the [release guide](new%20chat/V044_HANDOFF.md) for radar changes, map keyboard controls and vanilla file screen alignment.

Formerly Hudimizer. MenuForge is a native GTA San Andreas classic frontend replacement and visual authoring tool, not an in-game browser. It targets the Hoodlum 1.0 US x86 executable and keeps GTA's native action and state machine while replacing presentation. The editor compiles HTML/CSS offline with Chromium; the ASI draws private textures and native live content on the existing D3D9 device.

## Install
- Back up old `Hudimizer.asi` and `hudimizer/`; disable/remove the old ASI before loading MenuForge. Never load both.
- Extract `MenuForge.asi` and `menuforge/` beside `gta_sa.exe` (ASI loader required). The full release has all 44 precompiled pages, Nightshift defaults and native map fallback when private art is absent. No export required.
- Open `menuforge/MenuForgeEditor.exe` to edit. Open workspace, modify, Save workspace (Ctrl+S) with GTA closed. The editor uses an existing Chromium-based browser or a per-user shared portable browser if needed. F9 toggles native/custom.
- To migrate a previous workspace losslessly, run `Compact-Workspace.cmd` beside the editor, select old workspace and existing output parent outside GTA. It copies generated components, preserves theme and decoded texture bytes, translates the old INI section, and validates the new workspace before publishing. Original stays untouched. See [STORAGE.md](STORAGE.md).

## Build (source, no Actions)
- Linux: `bash Build-Linux.sh` (clang-cl, lld-link, clang++, Python 3, Go 1.23+). `bash Build-ASI-Linux.sh` builds only the freestanding Win32 ASI. Windows: `Build-MenuForge.cmd` with the same compiler/linker/Go on PATH.
- Set `MENUFORGE_BROWSER=/path/to/chromium`; for an isolated root Linux test container only, `MENUFORGE_NO_SANDBOX=1`. Do not disable browser sandbox on normal machines.
- Optional supplied 2048-square starter PNGs are local only. `python tools/prepare_starter_maps.py waterless.webp watered.webp` before building; source-only clones fall back to native map.
- Real 44-page export/reopen: `cd desktop && MENUFORGE_STARTER_EXPORT=/existing/empty/parent go test -run TestStarterInstall -v`. See [STORAGE.md](STORAGE.md) and [new chat/CURRENT.md](new%20chat/CURRENT.md).

## Development handoff
Read [AGENTS.md](AGENTS.md), [new chat/CURRENT.md](new%20chat/CURRENT.md), [new chat/FINISHING_QUEUE.md](new%20chat/FINISHING_QUEUE.md), [STORAGE.md](STORAGE.md), [HOODLUM_EVIDENCE.md](HOODLUM_EVIDENCE.md), and `desktop/web/For AI HTML/`. Historical sections of other docs may refer to missing older update files; current handoff supersedes them. Runtime `runtime/freestanding/runtime.cpp` is shipping source, not legacy `runtime/menuforge.cpp`. Original native data, addresses and record identifiers are unchanged by rebrand. No new native hooks in v0.29.

Runtime supports authored static menu geometry, live native rows/text, special map/key views, radio, stats/brief, cursor, independent preview maps with native/custom art and click-to-Map. Some pages still fall back to native and full visual parity is not complete. Actual GTA test of v0.32 is outstanding; offline validation is not gameplay validation. Do not ship game assets or binaries other than user-supplied release art; source only on GitHub.

## v0.30

Use the matching ASI and editor for page 05 sprite overrides, independent legend icons and moving artwork. Existing projects retain their defaults. The [handoff](new%20chat/V030_HANDOFF.md) covers the format, source-only build and test limits.

## v0.31

Independent foreground animation, proportional legend resizing and PNG radar art are available with the matching pair. See [the handoff](new%20chat/V031_HANDOFF.md) for limits and test instructions.

## v0.32 local candidate

See [the handoff](new%20chat/V032_HANDOFF.md) for timeline editing, native slot triggers, page 05 art, direct waypoint guidance, adaptive fullscreen and the editor controls. Ctrl+K opens search. Right-click the canvas for context actions. The preview uses illustrative positions. GTA and Windows testing is outstanding.
