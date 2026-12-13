# 0.23 handoff

Start with UPDATE_v23.md. Windows cursor suppression is confirmed by the user and closed. GitHub is source only. No Actions.

## Data paths

* desktop/web/elements.js uses existing page rectangles. HWR2 box 13 controls audio. StationGrid in runtime/freestanding/widget_layout.hpp maximizes the square cell size for 12 stations and centers partial rows. replayRadio maps native sprite identity to cell, custom image and click rectangle even when the active station is drawn last. Page 5 uses the existing live capture, aspect fit and inverse pointer path. The map checkbox remains in Live map. Dragging or changing its rectangle enables the viewport.
* desktop/save.go binds the canonical hudimizer path, theme hash and page 41 resolution. The server compares the requested path, checks the original, stages and reopens before publication. Generated items move one by one with reverse rollback on errors. There is no interprocess lock, power-loss transaction or detection of every external edit. Use one editor at a time. Browser changes made after clicking Save require another save.
* desktop/motion.go exports HMO1, scene.txd and overlay.txd plus the usual fallback. Check workspace_import.go for hash verification and scene.hpp, d3d.hpp and runtime.cpp for playback. Extra surfaces cost memory. Only background motion is implemented. This is not a general timeline.
* HTA2 adds live Latin glyphs for native bytes 0x80 through 0xae. HTA1 remains readable. Atlas limits or older faces can reduce coverage. Native override labels still have restrictions. Key rows use a normalized height and inverse pointer transform in key_rows.hpp. Arbitrary Y coordinates and overlapping rows are outstanding.

## Verification and remaining work

Linux build with Build-Linux.sh and Windows Go cross-build. See validation/v23-checks.txt in Development. Run go test ./... in desktop. Set HUDIMIZER_BROWSER to Chromium and run tools/test_editor_ui_v23.py with Playwright and Pillow. The frontend save test mocks the request. For real compilation set HUDIMIZER_SAVE_FIXTURE to a workspace folder and run go test -count=1 -run TestSaveCopy. TestReplaceGenerated injects a fourth-move failure. Tested both the prior sample and an animated Liberty workspace on temporary copies. Three themed 44-page export/reopen runs passed at 640x360. Native text and style readers accepted each. Static recomposition errors averaged below 0.22 per RGB channel on all six animated pages at rest.

Windows GTA SA 1.0 Hoodlum checks remain. Test retuning by clicking first, last and middle logos after wrapping, map pan and Back at different aspect ratios, row hover and rebinding, scene transitions and device reset, and saving while the Windows editor runs from the workspace. Verify Latin glyphs against real localized assets. Compare stock typography and navigation to original captures before claiming pixel parity.
