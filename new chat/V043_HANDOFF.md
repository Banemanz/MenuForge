# MenuForge v0.43 release candidate

Close GTA and the editor. Back up the ASI and workspace. Use Full for a clean install or Update to replace both binaries without replacing the INI, workspace, or artwork. Never run MenuForge and Hudimizer together.

## Stock radar

Set a waypoint outdoors, get in a vehicle and drive. The existing stock radar overlay uses native road nodes. It needs no radar mod or custom pause map. A missing DrivingGPS entry now defaults to 2. Existing INI values are honored.

| DrivingGPS | Behavior |
| --- | --- |
| 2 | Driving line independent of pause GPS, the new default |
| 1 | Follow the GPS checkbox on page 05, the previous default |
| 0 | Off |

Keep RoadRouting=1 and SharedRadarOverlay=0 on stock GTA. In the editor open page 05 and choose Configure map and preview. The radar sample assumes mode 2. Set Radar px to 0 to inherit width. Hide driving route suppresses the radar line independently. Zero opacity hides both routes. Export changes before playing. External GPS providers, modified hooks, interiors and missing road paths can suppress the overlay.

The overlay clears inherited scissor clipping for its own draw and restores the captured D3D state. A missed turn can now request a search after 8 m of travel and 8 m of deviation from the first road segments. A 10 m height change also qualifies. Both require at least 500 ms since the last search. No additional search is requested for an unchanged, valid stationary route. Radar state diagnostics are logged once per code per session. See V042_HANDOFF.md for meanings.

## Stock import and QA

Mission pack entries use the centered native first-choice anchor and type 9 spacing. The prompt and GTA-supplied mission names keep their existing identities. Compare with a real populated mission pack before publication. Stock import remains an approximation.

Local validation uses Chromium, synthetic GTA data, ASan/UBSan and mock D3D. Run SMOKE_TEST.md on target hardware, including real driving, before treating this candidate as gameplay verified.
