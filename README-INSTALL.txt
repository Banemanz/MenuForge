HUDIMIZER v0.25 — COMPLETE DEFAULT INSTALL
For GTA San Andreas classic PC, Hoodlum 1.0 US. ASI loader required.

1. Close GTA and the editor. Extract this ZIP outside the game folder.
2. Back up existing Hudimizer.asi and the ENTIRE existing hudimizer directory.
   Do not merge old workspace files or overwrite your custom theme accidentally.
3. Copy Hudimizer.asi and the complete hudimizer directory beside gta_sa.exe.
   The correct paths are gta_sa.exe, Hudimizer.asi, hudimizer/manifest.json,
   and hudimizer/HudimizerEditor.exe. No editor export is required to play.
4. Start GTA; F9 toggles native/custom. No original GTA files are replaced.
5. For edits, run hudimizer/HudimizerEditor.exe, choose Open workspace, and
   select the installed hudimizer folder. Close GTA before Save workspace.
   The editor uses Chromium for authoring; the game runtime does not need it.

The default Nightshift theme is a complete 44-page, 1280x720 compiled workspace.
It includes an independent live pause map with proportional viewport, water
transparency and mild edge fades, and a wrapped native radio panel. The actual
map and live values are supplied by GTA; offline HTML/previews do not contain
live game state or original map artwork. Existing named presets are unchanged.
The shipped editor's new/reset theme matches this workspace. Import vanilla GTA
only if you want game-derived reference art/text and the original reference model.

Requirements: own compatible game installation and ASI loader (not bundled).
No original game executable, stock art/fonts, or Chromium binaries are included.
If replacing an old install, you may restore the backed-up ASI/workspace as a pair.
Read hudimizer/For AI HTML/README.md to redesign with AI.

Validation: native regression suite and Go tests passed; real Chromium exported
and reopened the full 44-page workspace. Windows binaries cross-compiled on
Linux. Actual GTA gameplay with this default theme remains unverified.


v0.26: Native preview water matte and 2x edge-aware upscaling are automatic.
To use your own transparent map PNG, select Live map preview in the editor,
Use custom map PNG in game, then Save workspace. Use a square full-world
north-up map <=2048x2048; authored alpha overrides color key. No map art bundled.
Set PreviewUpscale=0 in [Hudimizer] to turn off cached 2x scaling.

v0.27: Cleaner native map matte and improved 2x reconstruction automatically
apply to existing workspaces. Use Sample water from reference for a modified
map palette. No HD map or TXD replacement required. Actual in-game quality
may vary with source compression and color palette.


v0.28: Default Nightshift preview uses your supplied transparent 2048x2048
map. Select Live map preview in the editor to choose the watered HD map,
restore native map artwork (for modded maps), or import your own PNG.
Click the visible pause map to open Map; Disable click to open Map makes it
read-only. The actual interactive Map page still uses GTA's original map.
Use the update ZIP to preserve existing themes. Choose the HD artwork and Save
workspace to update a custom theme, or install the full default workspace.
