# v0.12 — Live widget expansion

Background-only replacement is not a completed menu and is disabled by default (`NativeContentBackgrounds=0`). Unsupported pages and incomplete captures retain the original game presentation and input. Use a fresh workspace or change this setting in older INIs. No game files are written.

## Runtime and editor
- 17 existing static full-page candidates + 19 live-row candidates = 36 distinct conventional menu slots with full replacement paths. Live pages: 0,2,3,4,8,9,10,11,12,16,17,20,21,26,27,31,36,39,40. The Options extension path still preserves native entries if Mod Loader changes the table.
- New full replacement candidates: statistics, mission brief, mission pack confirmation, load/delete confirmations, save overwrite confirmation, game saved/loaded messages, save write failure. Runtime draws original live data rather than placeholder strings; coverage remains conditional on complete capture.
- Every page exports a validated HWR2 widget layout (496 bytes: 16-byte header plus fifteen 32-byte entries). Slots 0–11 style native rows; title/info geometry and radio/content panels occupy the remaining entries. Per-row bitmap style, scale and color; editable title and content placement. Runtime understands historical HWR1 records. Workspace schema 4, reopen verifies HWR2 bytes. Native action IDs remain immutable.
- Radio strip replays 12 original native sprite draws into an aspect-preserving movable/resizable panel. Station selection still uses native row actions; clicking relocated individual logos is not implemented. No original TXD changes.
- Statistics and brief capture native font draw calls, stat bars and brief indicators, then replay within movable/resizable content panels. Native scroll/state retained. Panel transform is approximate, not individually editable per statistic, and is not clipped yet.
- Strict capture checks reject incomplete live rows, missing required info, incomplete radio strips and empty stats capture; empty mission brief is legitimate. Fallback is original game, not a background-only replacement, by default.

## Remaining
Six conventional slots without full replacement: map (5; earlier experimental keyboard/controller-only viewport), conditional mission pack selection (7), native processing screens (13,14,18), key binding editor (38). 42/43 are sentinel slots. Mod Loader's modified Options page retains original entries and dispatch. Custom live TTF/OTF, stock bitmap atlas extraction and exact vanilla pixel reconstruction, independent individual stat layout, map mouse transformation, custom radio icons and full animation system are unfinished. No v0.11/0.12 in-game results available; latest provided log was v0.10. Do not interpret offline mock tests as GTA validation.

## Validation
Linux ASan/UBSan tests and freestanding PE32 build passed; x64 editor cross-compiled. 19 Go top-level tests and 16 Python tests passed. All 44 compiled page pixel/region comparisons, 2,860 malformed cases, 19 live layout pairs and 44 HWR2 records passed. All three presets and the imported workspace passed live/widget loader checks. Real Chromium UI test exercised drag/resize of stats, brief and radio widgets with persistence and no JS errors. See validation/ logs and previews/v12-editor-*.png. No Actions or remote Git publishing in this pass.
