# Hudimizer v0.20

Close the game and editor. Back up your current ASI and editor. The update contains only Hudimizer.asi beside gta_sa.exe and hudimizer/HudimizerEditor.exe. Keep your workspace and INI. Open your existing workspace and export to a separate directory to compile new settings. Install the exported folder as a unit. Reimport your own game fonts for extended bitmap glyphs. F9 returns to vanilla.

## Changes

* On page 38, enable individual row overrides. Select a native action and choose Display position. Moving an action shifts intervening rows. Foot and vehicle lists are separate. Keyboard shows 22 foot rows, joystick 28, vehicle 25. Restore native order keeps styling. Reset this row keeps its position. Native action IDs and keyboard traversal remain unchanged.
* Label X and four binding X offsets use 640-wide reference units. These adjust themed text. The game owns bindings and prompts. The editor shows placeholders. Extreme offsets can crowd adjacent text.
* Read-only GXT import decodes 47 additional byte values. Extended bitmap sheets support preview and baked labels. Old 95-glyph sheets remain valid. Dynamic glyph atlases remain ASCII with native fallback. Do not use non-ASCII native label overrides.
* Added stock anchors on controls, mouse and joystick settings and centered choices on 14 confirmation or message pages. Existing user layouts stay intact. Full-page fades accept smooth step, ease in and ease out. Live rows and special viewport composition retain their existing timing.
* Windows pointer suppression confirmed working by user. No cursor or map behavior changes intended.

## Verification and limits

Linux ASan and UBSan suite with leak detection disabled under ptrace. Go tests, Chromium editor interaction and two 44-page export/reopen tests passed with synthetic font and control fixtures. Native decoder passed on the reordered export. Cross-built PE32 ASI and Windows x64 GUI. No GTA session here. Test pointer hover and rebind across moved rows, verify joystick-only rows, check fade timing and inspect scaled edges. Pixel parity needs actual fonts, GXT and matched game screenshots. Freeform Y placement, per-column font and color, complete live character coverage and broader transitions remain open.
