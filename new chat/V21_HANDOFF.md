# v21 continuation

Read UPDATE_v21.md, AGENTS.md and V20_HANDOFF.md. User wants visual freedom across the entire frontend. Windows cursor suppression confirmed working. No Actions or original game file writeback.

desktop/web/layers.js handles composition presets, shared scope, editing, drag/rotated resize and marker previews. It loads after studio.js and before editor.js and is included in main.go's loopback allowlist. Layer and shared_layers are optional theme JSON extensions. Theme.page in stock_fonts.go filters shared layers and prepends them without mutating source pages. layers.go validates ranges, colors, images and fonts, escapes captions and emits positioned markup. Only native buttons receive data-slot. Existing Chromium raster pass bakes the decorations into both normal and live TXDs. No extra runtime texture per static layer. Keep Go and JS rendering in sync. project.go fixes the old stock width lookup for extended characters.

HST1 offset 12 stores fade milliseconds in bits 0–15, curve in bits 16–17 and marker in bits 18–20. live.hpp validates and separates fields before fadeAlpha. runtime.cpp passes marker to d3d.hpp on regular pages. Mock D3D tests exercise all six draw paths. Dedicated map and controls composition retains native selection handling.

Run Build-Linux.sh with the usual local toolchain. Run go test ./... in desktop. For the three-layout roundtrip, export HUDIMIZER_BROWSER and HUDIMIZER_TEST_DIR pointing to Chromium and an empty writable directory. Run python tools/test_editor_ui_v21.py from root then go test -count=1 -run TestCompositions -v in desktop with the same environment. Inspect test PNGs against editor captures. 1280x720 page 41 raster checks seven regions. Full roundtrips use 640x360. Leak detection disabled in the ptrace sandbox, ASan and UBSan enabled. No live GTA verification.

Next consider keyframed layer transforms through a separate cached atlas, movable live widget groups with inverse hit tests, per-binding typography and extended live character mapping. Preserve original action identities and restoration on render failure.
