# Hudimizer v0.21

## Try a design

Close GTA and the editor. Back up the current ASI and editor. Extract the update beside gta_sa.exe. This replaces only Hudimizer.asi and hudimizer/HudimizerEditor.exe. The full installation is for a clean setup. Keep your INI and workspace when updating.

1. Launch the editor and open your workspace. Save a project JSON before experimenting.
2. Choose Metro, Badlands or Signal in Pause layouts. Apply to pause replaces page 41 appearance and uses English labels on its seven original actions. Undo restores the previous edit.
3. Style submenus is separate. It updates colors, fades, markers and shared trim on pages 0–40 except Map. It keeps positions, fonts, images and labels. Existing opaque artwork can hide background changes. Reapplying replaces shared layers named with the reserved prefix “Preset trim / ”.
4. Edit layers opens the inspector. Pick a stack entry, drag its outlined box or resize from the bottom right. Use numeric fields for precise placement. Use Back and Forward within each stacking group. Hide, lock, duplicate, copy, paste and undo are supported. Finish layers returns to native button editing.
5. Shared layers appear on every page by default. Enter comma-separated page IDs to restrict them. Page layers can use imported font slots. Shared captions use the three built-in families. Each stack holds up to 64 decorations. Keep image sizes modest because project requests are limited to 128 MiB.
6. Under Advanced page styling choose outline, underline, top bar, left bar, corners or hidden. Export to a separate directory and install the exported folder as a unit with the matching ASI. F9 returns to vanilla.

## Limits

Decorations are static. The foreground option covers baked controls. Native live text, selection marks and captured viewports draw later. Artwork never adds actions or blocks clicks. Keyboard traversal follows native action order. Avoid covering active controls. Map behavior, Mod Loader pages and Windows pointer suppression remain unchanged. The three designs are independent examples. Their skyline, mesas and abstract shapes are editable. Starter JSON files are complete example projects and replace the current project in the editor when imported.

The Linux test suite checked page exports, native layouts, marker drawing and state restoration. In-game Windows testing is pending. Check navigation, scaling and themed live rows. Freeform key row Y positions, binding-specific fonts, extended live glyphs, animated layers and exact vanilla parity remain open.
