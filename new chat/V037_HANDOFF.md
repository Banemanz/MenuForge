# MenuForge v0.37

Install both binaries together. Close GTA and the editor, back up the workspace and INI, then extract Update over the existing installation or Full into a clean installation. Export edited pages before playing. Public source omits the two private HD images. Use Development for the exact packaged assets.

## Editing

On Map (05), open **Filter map and legend**. Search by name or sprite ID, narrow by category, then use the Map and Legend checkboxes separately. Column toggles affect the filtered results. Restore all clears both sets. Apply commits one undo step. The editor stores sprite IDs, so changing sort order cannot change an export. GTA decides which markers exist. Showing a marker removes the suppression. Hiding a marker retains any replacement image and has no effect on the gameplay radar, overview dots, target handle or path selection. Native legend spacing can leave gaps. Shape entries and blips outside the intercepted sprite calls may still appear.

In the map preview enable GPS, adjust outline width and colour, and set opacity. A zero edge skips the outline pass. At zero opacity the route disappears and the driving overlay skips path lookup. The optional map readout remains independent. Translucent strokes blend per triangle, so joins can look darker. The editor shows an illustrative street path. Real routing still depends on loaded vehicle nodes, a valid waypoint and the configured native route hooks. See V035_HANDOFF.md for compatibility switches.

In the layer inspector add Vital signs and select a child. Choose a response such as Fill from bottom, make the layer tall, and preview a simulated percentage. Fill clips artwork and destination together without scaling the remaining image. Parent motion is inherited using the full box. See V036_HANDOFF.md for binding sources and activation.

## Verification boundary

Local tests exercise Chromium, exported records, geometry, mock rendering and sanitizers. No live Hoodlum gameplay, real road network, Windows launch or physical D3D9/Ex device was exercised. Follow SMOKE_TEST.md before treating this as gameplay verified.
