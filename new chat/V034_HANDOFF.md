# v0.34 local candidate

GitHub main contains v0.32 (7737c18145d4c09aee98843e9f5c718a4e182f4b) and v0.33 (a26228a9a1bda198f10c842380d0e2fcefe3375f). The v0.34 patch targets v0.33. No private maps or binaries belong in source control.

## Use
Back up your install, close GTA and the editor and update both binaries. For an existing workspace enable GPS and Zoom and distance in page 05 map settings, apply, then export. Fresh Nightshift and named presets use five-pixel routes with distinct colours. Keep ExperimentalMapWidget=1 and NativeMap=0. Use GTA's normal target control. RoadRouting=0 restores the legacy straight guide. No INI edit is required for the default road search.

## Visual and navigation changes
The distinction between direct and road distance follows the visual study of TrueMenuSA. The map readout includes a scale bar, zoom, R for the length of the vehicle-node polyline in metres, or D for direct metres. Snapped road endpoints can differ from the exact pin. The editor shows a fixed street example aligned for the supplied stock-world artwork. Use Player, Waypoint and Recenter to inspect the view. Click a target for a direct sample, Shift-click to sketch bends and undo individual bends. S denotes sketch length. Custom images may differ. The editor never calls GTA.

## Runtime limits
The pause map calls the game's existing vehicle search on the game thread. This differs from GPS Redux's expanded search storage and background calculation. The ASI changes no global path capacity. Results cache by target and player displacement (8 m). Failed searches retry after 2.5 seconds. Reject unverified entry bytes, unavailable nodes, paths of fewer than two or at least 1024 nodes, and invalid IDs. Unloaded roads, long trips, interiors, islands, stock search limits or another mod can prevent routing. There is no invented straight route on search failure. Known external GPS modules own routing to avoid competing searches. Map projection conflicts still yield to native rendering. This release covers the frontend, with no driving HUD or voice guidance.

## Validation
The development archive includes local build, browser, fixture and sanitizer logs. The editor screenshot is a sample. The ASI was cross-compiled and its call site inspected. No live GTA, Windows or hardware D3D9Ex session was available. See SMOKE_TEST.md before claiming gameplay success.
