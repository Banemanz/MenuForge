# Hudimizer 0.23

Close GTA and the old editor. For an existing installation extract Update into the game directory. It contains Hudimizer.asi and hudimizer/HudimizerEditor.exe only. Install includes a sample workspace and is for a fresh installation. Preserve your existing INI and custom themes. The editor requires a supported Chromium browser to compile.

## Working with elements

* Select page 03 Audio Settings and Radio stations under Elements. Drag the box to move or the bottom right handle to resize. The twelve stations reflow into square cells. Try Right grid followed by Fit rows to left. That second action changes audio row geometry and can be undone separately. Bottom strip only resets the radio rectangle. Double-click a cell to edit its artwork. Numbered placeholders stand for the game logos.
* On 05 Map, select Map viewport. Position the box, scale around its center or fit the inner frame with Fit 16:9. The editor uses a 16:9 preview. The game fits its live view to the screen aspect ratio. The grid shows the frame when no map reference is imported. Keep Back clear. ExperimentalMapWidget=1 is required. Map symbols, legend and zoom behavior remain game-owned.
* Statistics, Brief, extension rows, bindings and supported control hints also have numeric element controls. Binding rows have a relative height from 50 to 250, normalized within the panel. Display order and native action identity remain separate.
* Animated background supports zoom and horizontal, vertical or diagonal motion on eligible pages. New preset applications include motion on pages 34 and 41. Save or export to bake it. Foreground labels and click targets stay in place.

## Saving

Open workspace or complete Export workspace once. Save workspace or Ctrl+S recompiles all 44 pages at the bound workspace resolution. Check the confirmation path and close GTA first. Use Export workspace to change resolution or create another copy. Loading a theme into the current editor changes what will be saved to that path.

Keep free space for a complete new workspace and previous backups. A sibling hudimizer-backup-* folder holds the prior generated files, including full numbered folders and references. Preserve custom additions inside these directories separately. Root INI, editor, browser and unrelated root files remain in place. To restore, close the game and editor, move the replacement generated items aside and copy the backup contents back. Backups are retained until manually removed.
