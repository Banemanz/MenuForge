# v20 continuation

Start with UPDATE_v20.md. Windows cursor suppression confirmed. Preserve original game files and native actions. Leave map and Mod Loader internals alone. No Actions. Keep generated workspaces and game dumps out of GitHub.

Page 38 HAT1 uses the existing 110 extras. For native row i, extra 4+2i stores one-based destination slot (zero means identity) and label X. The next record carries four column offsets. X encoding is zero for unchanged or 128 plus signed units. Validate unique slots within each group in Go and C++. Hoodlum 57F91F through 57F97x compares pointer Y against StretchY(69+ordinal*step). KeyOrder compacts inactive rows, coalesces consecutive texture bands and inverts moved bands for capture and 57EF50 input. Inspect seams and native hover on Windows. 57EA88 and 57EBB7 provide 260 and 75 for binding positions. Text fallback can retain native X. Review key_rows.hpp, d3d.hpp, runtime.cpp, text_atlas.hpp, desktop/styles.go, text_atlas.go and web/studio.js together.

Hoodlum GxtCharToAscii 69F810 onward supplies the non-wrapping ranges 80–AE hex. Raw bytes retained. Additional glyphs occupy indices 96–142. Live atlas generation crops to three rows for existing HAT compatibility. HST1 fade low word is milliseconds, high word curve 0–3. Rebuild both binaries together.

Run Build-Linux.sh, desktop go test ./..., tools/test_editor_ui_v20.py with HUDIMIZER_BROWSER. For full tests set HUDIMIZER_INTEGRATION=1 and separate empty HUDIMIZER_V17_EXPORT and HUDIMIZER_V19_STOCK_EXPORT parents. Run test_text on the former exported hudimizer directory. Synthetic export acceptance does not establish stock appearance.
