# MenuForge v0.35

Back up the game directory and close GTA and the editor. Install both binaries together. The update leaves themes and the INI intact. A fresh install includes the new defaults. Existing workspaces can enable GPS in the page 05 world map dialog, leave Hide driving route unchecked and save or export. Radar px 0 inherits the map route width. The new theme defaults use 5 pixels for the pause route and 3 for the radar. The inset is an editor sample.

## Driving

The HUD and pause map share the existing native vehicle solver and route cache. A changed destination requests a new search. Movement of 12 metres or more triggers recalculation after at least 500 ms. An unsuccessful search retries after 2.5 seconds. This is periodic position-based rerouting. There is no independent global graph, turn speech or forced streaming. The stock search can miss distant or unreachable targets. A route uses the current radar transform and circular clipping before a single triangle draw. No new device or Present hook is used.

Under [MenuForge], DrivingGPS=0 disables the HUD hook. DrivingGPSWidth=1 through 10 overrides theme width, with 0 following the theme. RoadRouting=0 restores the legacy direct pause guide and disables HUD routing. Existing overlay ownership, SharedRadarOverlay=1 and known GPS modules can suppress the hook. Do not combine competing search providers. A mod loaded after checks can change behavior.

## Authoring and import

Ctrl+K accepts localized button names, GXT keys, action IDs, slots and targets. Selecting a result focuses its native element without executing the action. Vanilla import applies available navigation anchors, black canvas, light blue unfilled labels, a white selection and the original cursor and station artwork when available. Missing font data no longer prevents the navigation layout pass. The summary counts page backgrounds and radio slots. Cursor scale, fonts, dynamic positions, background overlays and exact pixel parity require real game comparison. Existing workspaces are not silently restyled.

## Verification

See validation/v035 in the private development ZIP. Local tests use a Linux editor and Chromium, mock D3D devices, synthetic TXD inputs, real exported data and sanitizers. Windows x86 ASI and x64 editor builds are cross-compiled locally. No GTA gameplay, Windows launch, real driver timing or live third-party coexistence has been verified. Read SMOKE_TEST.md and FINISHING_QUEUE.md for open work.
