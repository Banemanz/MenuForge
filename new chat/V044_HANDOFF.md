# MenuForge v0.44 release candidate

Back up the ASI and workspace with GTA and the editor closed. Use Full for a clean install or Update to replace both binaries without touching projects or the INI. Never load Hudimizer and MenuForge together.

## Driving GPS

On an unmodified radar use RoadRouting=1, SharedRadarOverlay=0 and DrivingGPS=2. These are the clean installation defaults. Mode 1 follows pause GPS and mode 0 disables driving routes. Existing INI choices take precedence. Check Hide driving route and route opacity if the line is missing. See V043_HANDOFF.md for diagnostics and compatibility gates.

A long dashed road link now has several short dashes instead of a single gap covering 28% of the link. The fixed buffer reserves space for later links. Very dense routes may use fewer dashes. Off-radar segments outside the same bounding edge exit early. The casing and fill share their segment normals. The pause distance uses the same projected start as the line. No new hook, texture or per-frame heap allocation is needed.

## Map editor

Open Configure map and preview on page 05. Focus the canvas with Tab or a click. Arrow keys pan, plus and minus zoom, Home recenters. Click a target or Shift-click to add bends. A second pointer cannot hijack an active drag. Camera and sample points are temporary.

## Import

New stock imports use native centered footer positions on pages 09, 10 and 16. Existing saved layouts keep their coordinates. Use a separate workspace to compare a fresh import. Real save names, translated text, modded fonts and long labels require a visual comparison in GTA.

## Release gate

Follow SMOKE_TEST.md before publication. Local checks use synthetic data, mock D3D and Chromium. Actual GTA, physical controller input and driver resets remain unverified.
