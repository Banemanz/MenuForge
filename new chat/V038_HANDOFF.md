# MenuForge v0.38

Back up the workspace and INI. Exit the editor and GTA before extracting Update over an existing installation. Use Full for a clean installation. Replace both binaries together. Export edits to generate new records. Development includes the private starter art omitted from GitHub.

## Try it

1. On Main Menu (34) create a front panel away from the native buttons. Enable animation, set both travel fields to zero, scale and opacity to 100, and set a dark background. Use the Response menu to choose Text · percentage with a source like Player health or Text · game clock. Preview widgets uses the simulated slider. A clock value of 42 percent displays 10:04. In game the clock uses hours and minutes regardless of the selected source.
2. Choose Click action and select a native menu entry. The UI shows the original zero-based slot alongside its label. The saved click_slot adds one to reserve zero for disabled. This creates an extra mouse target for the existing command. Native buttons and the pause preview have priority. Keyboard and controller retain the original focus order. If two aliases overlap, the later animated layer wins. One click requires a matching press and release on the same layer. The hit region is the transformed rectangle, including transparent corners. Avoid placing controls on invisible artwork.
3. Open Map → Filter map and legend. Hide several Legend results, check Close legend gaps and Apply. IDs keep native order. Subsequent visible rows take earlier native positions across column breaks. This preserves the panel size, native discovery, map icons and special row order. Disable for original spacing.
4. Reimport a clean stock install to see explicit Brief and file slot anchors on pages 02, 09, 10 and 16. Existing themes are left alone. Anchors use the 640 by 448 native coordinate system. Font size and width remain estimates.
5. The driving route retries a failed search after 750 ms if the vehicle has moved at least 30 metres from the last attempt. Stationary misses retain 2.5 seconds. Valid routes retain the 12 metre and 500 ms thresholds. No extra search runs solely to draw an invisible line.

## Boundaries

The ASI draws white block digits after animated sprites and before replayed native rows. Keep room around the digits. The editor approximates them in monospace. Readouts reuse the route mesh scratch buffer and submit at most one additional draw for all readouts on a page. Supported actions are native Back, menu navigation and Resume on eligible animation pages. Changes to native slot identity disable aliases. No theme-defined code or arbitrary calls.

Local verification covers export/reopen, records, input sequences, geometry and browser interactions. Actual game timing, menu transitions, save slot alignment, loaded road nodes and GPU state still need Windows and Hoodlum testing. See SMOKE_TEST.md.
