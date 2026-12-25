> Current scope: [active handoff](new%20chat/HANDOFF.md). Historical version statements below are retained as technical evidence.

# First gameplay smoke test (precompiled v0.6b)

Use a backup Hoodlum 1.0 US installation with an ASI loader; initially disable other frontend replacements. Use the supplied dist/MenuForge.asi; no build is needed. The older Build-MenuForge.cmd is optional. Copy ASI and bundled menuforge folder beside gta_sa.exe. Enabled=1, ToggleVK=120 (F9). Test with 16:9 resolution first.

1. Main menu should show sample artwork. Move mouse, hover, press/release outside an item, navigate keyboard/controller. Verify correct highlight. F9 should switch back to vanilla and back to custom.
2. Enter Options (custom) and then its submenus (vanilla). Back should restore custom options, then main. Test Escape/back and click outside. Do not alter saves or select destructive actions in first test.
3. Start a new session only in disposable test install. Open pause menu; resume; inspect native map/brief/stats, back to custom. All other screens deliberately vanilla.
4. Alt-tab, test focus and F9. Change resolution through native options only after basic success; no resource should remain across Reset, but actual compatibility unverified. Later test SkyGfx, SAD3D9Ex and SAFrameGen separately.
5. Inspect menuforge/MenuForge.log for 'Hoodlum smoke hooks installed' and 'page 34: custom page rendered'. If it reports a mismatch or D3D failure, native retained. Pure devices are now attempted; send the new diagnostic and flags if rendering fails. If crash, incorrect selection, black screen or device state corruption: quit, disable via Enabled=0 or remove ASI. Send log and screenshot; no original assets were altered.

This is an integration smoke test, NOT readiness for full visual or feature testing. Build itself and native game hooks have not been tested in Windows. If compilation fails, capture compiler diagnostics. Do not hot unload the ASI. A prebuilt ASI is now included; it was cross-compiled on Linux, not executed on Windows. See CROSS_BUILD.md.

## v0.10 suggested sequence
Use complete v0.10 folder, backup previous theme. First confirm startup/pause/options, Mod Loader entry. Then check Audio, Display/Advanced, Mouse, Controls, Stats, Save/load (do not overwrite important saves). Try native font/tint and slider styling via editor; export to new folder and restart. For map, first verify unmodified native behavior. Opt in to viewport only in map page editor and test keyboard/controller zoom/pan; mouse mode should retain full-size map. F9 toggles original comparison, reloads style metadata. New map hook is experimental. If render breaks, disable ExperimentalMapWidget and LiveNativeStyles in INI, or disable mod, and keep log. Never assume new runtime positions for sliders/toggles/save slots.

## v0.30 manual acceptance in Hoodlum 1.0 US

1. Keep one ASI enabled. Confirm default menu, mouse, controller, Mod Loader options, save/load, radio and pause. Toggle F9 and return. Check for stale hit regions.
2. In the editor, select page 05 Map viewport. Keep Back clear. Set radar opacity 50%, override ID 41 to 150% size and 100% opacity, tint the legend separately, and hide a known positive legend ID. Save, reopen and confirm values. Compare with an unmodified theme in the same save. Verify the legend preference, wanted/negative symbols and gameplay minimap remain native.
3. Set a waypoint, pan and zoom. Hold the left mouse button outside the viewport and cross in. Start inside, leave and return while held. Neither should restart map dragging until a fresh press. Check the wheel, right-click and controller, then click Back and use the pause preview to return.
4. Place moving text and a fixed shape behind a button on a static page. Verify animation without hit-area drift, then turn off motion and check both layers remain. Repeat with a shared layer on a live page.
5. Test user PNG and native preview with 100%, zoomed and corner crops. Check seams after device reset, Alt-Tab and F9. Compare pure classic and Ex CPU time, GPU upload bytes and page-change latency. Record device, wrapper, resolution and logs. A dirty rectangle is a hint, so measure before making performance claims.

## v0.31 game checks still required

- Compare page 05 at 50%, 100% and 175% legend scale. Check title clearance, all corners, both orientations, special shapes, long localized labels and visibility toggles. Verify native fallback when another mod owns a call.
- Give ID 41 a transparent PNG. Set different map and legend tints, place and remove a waypoint, check discovery and overlap and confirm gameplay radar is unchanged. Restore the native sprite, save and reopen.
- Add two foreground decorations with different periods. Check the midpoint, full loop, page change, Back, F9, cursor input and repeated device loss. Compare frame time and transfers with a project without animation. Check classic and Ex.

## v0.32 live checks still required

1. On Windows test a cold editor start, missing browser fallback, cancelled file dialogs and an unsuccessful export. Confirm the launch notice clears. Exercise Ctrl+K, focus mode, right-click, Shift+F10, clipboard, undo, Ctrl+S and backup restore with a disposable workspace.
2. Compare F9 on native and custom page 05 at 4:3, 16:9, 21:9 and after a resolution change. Test both framed and fullscreen. Check all four corners with RMB, T, drag, wheel, overview, legend and Esc/controller Back. Clicking the old Back region must no longer exit in fullscreen. Check cursor alignment and any widescreen fix.
3. Compare a known full-world PNG to native landmarks at both zoom levels. Exercise fog, gangs, water, custom icons, tall legends and reveal masks. Verify the GPS line follows a set, moved and cleared target and disappears on invalid player state. Check occlusion and cropping.
4. Bind focus and mouse-hold timelines to two separate native buttons. Check simultaneous loops, edge crossings, mouse release outside, keyboard/controller, page return, sliders and F9. Verify the same slots activate exactly once.
5. Measure classic D3D9 and Ex uploads, CPU time, VRAM and frame time on map entry, deep zoom and repeated page changes. Alt-tab and reset during animation. Verify fallback after texture failure and compare with the previous build.

## v0.33 pending in game
Test stock, GPS Redux in each load order, and FusionFix with the map module enabled and disabled. Record versions, INI and log. Check NativeMap=1, SharedRadarOverlay=1 and defaults separately. Compare cursor against waypoints in corners and centre at 4:3, 16:9 and 21:9, pan and zoom, switch legend, cancel target, exit and re-enter. Check for duplicate routes, hidden overlays, incorrect distance near edges, modified gang visibility, leaked controls and broken keybinding pages. Repeat after device reset. Check mixed-case TXD/GXT files in a real multilingual install and reopen an upgraded project.

## v0.34 pending Windows / Hoodlum checks
Use a clean game first. Enable GPS and information in Map and export. Place an outdoor waypoint around two street corners. Verify R and bends against the actual streets, one-way travel direction, bridge crossings and divided roads. Test a distant city and an unloaded or unreachable island. Confirm D when only direct distance is available. Move or clear the target, change player position, reopen and check stale lines. Test legend, extreme zoom, ultrawide fullscreen, keyboard and controller. Repeat with RoadRouting=0, an external provider and a map replacement. Record frame time on first search and idle, reset and reopen. Synthetic tests cannot validate the native search, driver or game input.

## v0.35 driving tests awaiting a GTA installation
Start with a stock Hoodlum game. Set a waypoint around a bend, then drive past the turn. Check that the route updates as the car moves, remains inside the circular radar through rotation and zoom, and does not obscure blips. Retarget while stopped, clear, leave the vehicle, enter an interior, return outdoors, and test a long intercity route. Check the pause legend and mouse/controller targeting. Compare DrivingGPS=0, the theme visibility toggle and widths 1/3/10. Repeat after a device reset and with each GPS provider and radar replacement in both load orders. Record the first-search and steady-state frame times. Check original cursor hotspot, 12 station identities, translated text overflow and button hit regions against a real install. These checks remain open.

## v0.36 runtime checks still open
Use page 41 and add Vital signs. Verify health and armour after damage and pickups, no player, zero armour, and a nonstandard maximum. Test night activation around 06:00 and 20:00, a missing waypoint, threshold crossings, changing native selection and mouse press/release. Check controller Back, F9, menu re-entry, device reset, old MFQ1/2 content, and a parent with two nested levels. Test a mixed-language installation with missing translations and compare background placement at 4:3, 16:9 and ultrawide. Check short road segments and overlapping roads after passing a junction. Synthetic results are separate from these checks.

## v0.37 outstanding live checks

1. Hide a discovered shop only on Map. Confirm the legend and driving radar retain it. Reverse the two columns, test a replacement icon, then restore all. Check native legend toggle, zoom, mouse placement, gamepad and Back.
2. Drive away from a route and cross a streaming boundary. Check rerouting, target removal, 0/50/100 percent opacity, zero and five pixel edges, and overlapping strokes. Repeat on D3D9 and Ex after a reset. Inspect the following HUD draws for leaked blending.
3. Compare a bound meter at empty, half and full health against all four editor fill directions. Move the parent and verify child alignment. Reopen a v0.36 workspace without edits and compare its original appearance.

## v0.38 pending gameplay

1. Compare a clock panel against GTA at 00:00, 09:05, 12:00 and 23:59. Check zero and full health, opacity, movement, device reset and F9 fallback.
2. Place two aliases for one menu command away from the native slot. Release across them, the original slot and outside the viewport. Only a matching click should activate. Repeat after focus loss and with keyboard/controller navigation. Check Back and Resume.
3. Hide first and consecutive rows across a legend column boundary. Toggle compaction, panel scale and position. Check special negative IDs and native panel restoration.
4. Reimport stock data and compare Brief and populated file rows against native 4:3 and widescreen captures. Verify prompts, dates, buttons and hit boxes.
5. Test a waypoint near a streaming boundary while parked, driving, turning away, clearing and replacing it. Confirm road recovery and no second route when an external GPS provider is active.

## v0.39 live checks still required

1. Export a live label containing a literal brace, accented word, health, armour, time and elapsed seconds. Check clipping at 4:3 and widescreen, fade, parent motion, focus and device reset. Compare to game values.
2. Try an alias for Subtitles on Display. Verify a matching click changes it once if native Enter supports it. Drag onto the native row and confirm cancellation. Retest keyboard, controller, disabled slots and a modified options table.
3. Compare imported pages 03, 04 and 27 with the same stock installation at 640 by 448. Inspect slider/value spacing, station icons and Back. Verify no writes to GTA source assets.
4. Pause after driving partway along a cached road. Compare the remaining distance before and after rerouting and waypoint removal. Test near parallel roads and overpasses.

## v0.40 pending in-game checks

1. Compare an existing MFQ5 caption to a four-line MFQ6 panel with a blank line, long values, each alignment and an active page fade. Resize and test D3D9Ex reset.
2. Try EQ, retune and controller aliases with native Enter, mouse, keyboard and gamepad. Cancel a drag over the original slot. Confirm the settings screens remain usable with a modified menu table.
3. Compare imported user track, mouse and joypad screens at 4:3 and widescreen. Check prompts, right-hand values and Back hit zones.
4. Cross 1 km on a road route, compare the readout with the driving radar and change position by over 60 m. Verify no double drawing or continuous searches when stopped.

## v0.41 pending live checks

1. Place numbered buttons targeting different slots and press Up, Down and Confirm with keyboard and gamepad. Check wrap, repeat, focus loss, Back, mouse switch, duplicate targets and disabled entries. Hide the numbered layers and verify native direction handling.
2. Compare a mixed-tint, bold percentage and normal clock across four lines. Check reset, clipping, scale, device reset, page fades and legacy MFQ5/6 labels.
3. Compare populated Stats against stock at 4:3 and widescreen. Check the first and last list rows, Back and right-side detail text.
4. Pause after passing a junction. Check that the road starts near the car and follows the same upcoming turn as the radar. Repeat at a crossing, on a bridge and after rerouting.

## v0.42 pre-release

- Drive outdoors on stock Hoodlum. Set a waypoint across several turns, miss one, change the target and clear it. Compare radar and pause route, check the line stays visible after leaving the vehicle and disappears when clearing the waypoint. Repeat with ExperimentalMapWidget=0, then DrivingGPS=2 on an older theme. Verify off, hide, zero opacity, shared overlay and third-party GPS suppression.
- Arrange spatial buttons in two columns. Test arrows, D-pad, disabled rows, held directions, native sliders, Back, confirm, window focus loss and mouse takeover.
- Check combined italic, bold, accent and dim around a live value at both screen edges. Save and reopen. Compare stock page 33 with Mod Loader enabled and disabled. Check reset and alt-tab on both D3D9 paths.

## v0.43

- With the stock radar and clean INI, disable pause GPS, export, place a waypoint and drive. Confirm a visible road line, try a missed turn, a bridge, a cleared waypoint and a replacement target. Repeat after a device reset.
- Compare mode 1 and mode 0 with the release guide. Check hidden and zero-opacity routes. Confirm Cancel leaves the project unchanged and the radar sample reports inherited width.
- Import a local installation with multiple mission packs. Verify the prompt, first and last rows, selection and launching. Reopen and repeat.

## v0.44

- Import stock assets into a new project. Compare load, delete and save footers to GTA with a full slot list. Check Back without deleting any files.
- Focus the preview canvas. Pan with arrows, zoom with plus and minus, use Home, drag, cancel and reopen. Confirm keyboard edits in the inspector still work.
- Drive a long straight and several switchbacks with dashed then solid radar styling. Check the route stays clipped and distance drops with progress. Repeat after changing resolution and resetting the device.
