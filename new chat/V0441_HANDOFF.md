# MenuForge v0.44.1 radar hotfix

Close GTA and back up MenuForge.asi outside the game directory. Replace that file only, next to gta_sa.exe. Keep the v0.44 editor, workspace and INI. No re-export is needed.

The old HUD path returned whenever the game reported no vehicle. The HUD now uses the pause map's valid player and waypoint checks both on foot and in a vehicle. It still follows roads, not pedestrian paths.

For stock radar use RoadRouting=1, DrivingGPS=2 and SharedRadarOverlay=0. Keep Hide driving route unchecked and route opacity above zero. Set an outdoor waypoint around two corners. Check visibility before entering a car, while driving and after exiting. Clear the target and confirm the line disappears.

If the line is missing, close GTA and inspect menuforge/MenuForge.log. Look for radar GPS messages in the latest session. Each distinct result logs once. Waiting for waypoint is expected at startup. Draw submitted confirms the device accepted the draw, not final visibility. A provider conflict or unavailable hook leaves other mods in control. Include the log and INI when reporting a failure.

Verified with synthetic radar geometry and mock D3D. Actual in-game visibility needs confirmation.
