> **Current v0.10:** See UPDATE_v10.md and AGENTS.md first; this document also contains historical stage information.

> **Current v0.8:** Read [UPDATE_v08.md](UPDATE_v08.md) first. It supersedes the older browser, texture lifetime, optional page scope and validation descriptions.

> **v0.7 update:** Read UPDATE_v07.md first. It supersedes earlier pure-device rejection, browser discovery, and test status. Use the freestanding compiled ASI; the legacy SDK runtime is historical.

# First gameplay smoke test (precompiled v0.6b)

Use a backup Hoodlum 1.0 US installation with an ASI loader; initially disable other frontend replacements. Use the supplied dist/Hudimizer.asi; no build is needed. The older Build-Hudimizer.cmd is optional. Copy ASI and bundled hudimizer folder beside gta_sa.exe. Enabled=1, ToggleVK=120 (F9). Test with 16:9 resolution first.

1. Main menu should show sample artwork. Move mouse, hover, press/release outside an item, navigate keyboard/controller. Verify correct highlight. F9 should switch back to vanilla and back to custom.
2. Enter Options (custom) and then its submenus (vanilla). Back should restore custom options, then main. Test Escape/back and click outside. Do not alter saves or select destructive actions in first test.
3. Start a new session only in disposable test install. Open pause menu; resume; inspect native map/brief/stats, back to custom. All other screens deliberately vanilla.
4. Alt-tab, test focus and F9. Change resolution through native options only after basic success; no resource should remain across Reset, but actual compatibility unverified. Later test SkyGfx, SAD3D9Ex and SAFrameGen separately.
5. Inspect hudimizer/Hudimizer.log for 'Hoodlum smoke hooks installed' and 'page 34: custom page rendered'. If it reports a mismatch or D3D failure, native retained. Pure devices are now attempted; send the new diagnostic and flags if rendering fails. If crash, incorrect selection, black screen or device state corruption: quit, disable via Enabled=0 or remove ASI. Send log and screenshot; no original assets were altered.

This is an integration smoke test, NOT readiness for full visual or feature testing. Build itself and native game hooks have not been tested in Windows. If compilation fails, capture compiler diagnostics. Do not hot unload the ASI. A prebuilt ASI is now included; it was cross-compiled on Linux, not executed on Windows. See CROSS_BUILD.md.

## v0.10 suggested sequence
Use complete v0.10 folder, backup previous theme. First confirm startup/pause/options, Mod Loader entry. Then check Audio, Display/Advanced, Mouse, Controls, Stats, Save/load (do not overwrite important saves). Try native font/tint and slider styling via editor; export to new folder and restart. For map, first verify unmodified native behavior. Opt in to viewport only in map page editor and test keyboard/controller zoom/pan; mouse mode should retain full-size map. F9 toggles original comparison, reloads style metadata. New map hook is experimental. If render breaks, disable ExperimentalMapWidget and LiveNativeStyles in INI, or disable mod, and keep log. Never assume new runtime positions for sliders/toggles/save slots. 
