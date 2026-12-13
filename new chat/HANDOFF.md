# Hudimizer — active handoff, post-v0.23

Read ../AGENTS.md first. Source is private Banemanz/hudimizer, main. The v0.23 baseline commit is 3481792a19bfbb20b01ced97bb31f8b82d2190ca. Prior release-specific Markdown is preserved in Git history at that commit, not scattered around the current checkout. The portable AI docs live in ../desktop/web/For AI HTML/ and are embedded into the Go editor and copied into each workspace. Theme authors should start there, not in native engineering files.

## Current changes
- Export writes the portable README and MODEL guide and links it from the offline page index. Save swaps the generated guide folder along with numbered pages; previous contents retained in the sibling backup. Existing workspaces remain compatible until next save/export; no schema change.
- Save acquires an exclusive .hudimizer-save.lock, revalidates the model after acquiring, then reopens the original after compiling. It rejects concurrent cooperating editors. A crash may leave a stale lock; verify backup/staging and close all editors before removing it manually. No power-loss atomicity or lock against GTA/third-party editors.
- Element numeric/drag coordinates and fit-audio-rows behavior tightened. Presets reserve a nonoverlapping right-hand radio grid for new Liberty/Frontier audio pages and a bottom strip for Los Santos; existing custom radio rectangles are preserved. Save reports unsaved edits made while compiling and retains staging when rollback itself fails. This is not completion of all frontend features.
- Cursor suppression is user-confirmed and closed. No Actions. Do not overwrite original game assets or alter game-owned map symbols/legend/zoom.

## Prior implementation context (v0.23 baseline)


* desktop/web/elements.js uses existing page rectangles. HWR2 box 13 controls audio. StationGrid in runtime/freestanding/widget_layout.hpp maximizes the square cell size for 12 stations and centers partial rows. replayRadio maps native sprite identity to cell, custom image and click rectangle even when the active station is drawn last. Page 5 uses the existing live capture, aspect fit and inverse pointer path. The map checkbox remains in Live map. Dragging or changing its rectangle enables the viewport.
* desktop/save.go binds the canonical hudimizer path, theme hash and page 41 resolution. The server compares the requested path, checks the original, stages and reopens before publication. Generated items move one by one with reverse rollback on errors. At v0.23 there was no interprocess lock; the new lock above addresses cooperating editors only. Use one editor at a time. Browser changes made after clicking Save require another save.
* desktop/motion.go exports HMO1, scene.txd and overlay.txd plus the usual fallback. Check workspace_import.go for hash verification and scene.hpp, d3d.hpp and runtime.cpp for playback. Extra surfaces cost memory. Only background motion is implemented. This is not a general timeline.
* HTA2 adds live Latin glyphs for native bytes 0x80 through 0xae. HTA1 remains readable. Atlas limits or older faces can reduce coverage. Native override labels still have restrictions. Key rows use a normalized height and inverse pointer transform in key_rows.hpp. Arbitrary Y coordinates and overlapping rows are outstanding.



## Validation checklist
New tests TestWorkspaceSaveLock and TestExportAIGuides, plus TestReplaceGenerated and TestSaveCopy. Run go test ./... from desktop, then Build-Linux.sh and cross-build the editor. Set HUDIMIZER_SAVE_FIXTURE to a disposable exported workspace and HUDIMIZER_BROWSER to Chromium for full save/export checks. Test old workspaces, new exports, Save and reopen, backup content, invalid JSON, and an interrupted replacement. Run tools/test_editor_ui_v23.py and all relevant older UI tests. These new changes have not been validated in the actual game or by a full repository build in the current pass. Prior validation remains historical, not a claim about this commit.

## Remaining
- Actual Hoodlum gameplay: 12-station wrapping and direct selection (first/middle/last), relative key row heights, bindings and inverse hit mapping; reposition stats/brief and hints; real localized Latin glyphs; animated scenes on transitions and reset; Windows save while editor runs.
- True freeform binding Y coordinates and layout/input agreement; arbitrary animation timeline and independently animated art layers; fidelity comparison against actual original game capture; unsupported or mod-added pages require evidence, not guessed hooks.
- User explicitly deferred map rendering/icons/legend and confirmed cursor suppression. Keep native fallback. No claims of pixel parity until tested.
- Improve preset designs, collision-aware layout, editor preview fidelity and AI documentation alongside new supported model fields. Avoid arbitrary HTML inverse import promises.

## Map overview widget pass
SkyUI main 8278de2c407526238e5f3eb69e5c6afbd8e569d7 source/Main.cpp lines 4526–4543 disables two half-size map key instructions and replaces controller legend handling. Its SA map is a native page, not a standalone arbitrary-page map widget. gta-reversed MenuManager_Draw.cpp saves/restores map origin/zoom around PrintMap on page 05. Do not transplant unverified patches or call PrintMap on unrelated pages. The stock 512x512 map sprite is confirmed by extracted/stock_txd_inventory.json (fronten2.txd). The editor now adds it as an ordinary image layer or a clickable static Map entry with explicit percent button height. No new native patches or asset redistribution. SFM generated from the full rectangle; native Map target is immutable. Page 05 retains existing live viewport and inverse pointer path, with quick sizing presets. The overview tile is static; live blips, independent legend/zoom and actual PS2 half-size branch restoration remain future work. Validate editor/export/reopen and actual Hoodlum interaction. No Actions.

## Native map appearance pass
New optional HST1 96-byte record for page 05 live capture only: flags at 80 (legend/blips/gangs), sprite scale 84 (50–200), RGB tint 88, ARGB capture clear color at 92 (0 = original). Scope around PrintMap, restore +0x4A legend preference. Three individually signature-gated callsite hooks for map blips, gang territories and textured radar sprite rectangle/tint. Native triangle/arrow/legend sprites unaffected. Clear color configurable through map_background without changing old widget records. See HOODLUM_EVIDENCE.md for actual new dump bytes and ABI. Prior overview tile is still static; native half-size flag writes have additional state effects and are not patched. New unit tests; full game verification required. Source only.

## Live overview player position
Pause page 41 slot 2 supports an optional live position diamond. Signature-gated FindPlayerCoors hidden output pointer and native ±2990 projection verified against part07; no PrintMap side effects or new binary hook. Guard player, interior and script flags; use square PNG, image box computed from SFM source region and existing label-image insets then transformed to viewport. New optional p41 HST 96 variant (flag 1 @80, marker size @84, RGB @88, border basis @92); native marker suppressed during fades. No arbitrary-page live terrain/other blips yet. Validate actual stock sprite calibration and gameplay. 
