package main

const workspaceInstall = `MENUFORGE — INSTALLING AN EXPORTED WORKSPACE

1. Close GTA San Andreas and MenuForgeEditor.exe.
2. If upgrading Hudimizer, remove/disable Hudimizer.asi before loading MenuForge.
   Never run both ASIs; they patch the same native calls.
   Ensure the matching MenuForge.asi is beside gta_sa.exe (ASI loader required).
3. In the game directory, rename any existing menuforge folder to menuforge-backup.
4. Copy the ENTIRE exported menuforge folder into the game directory.
   Correct: GTA San Andreas/menuforge/manifest.json
   Wrong:   GTA San Andreas/menuforge/menuforge/manifest.json
5. Launch GTA. F9 switches between custom and original menus.
6. To edit again, run MenuForgeEditor.exe inside the installed workspace and
   choose Open MenuForge workspace. Save workspace/Ctrl+S retains a backup,
   or Export to a new empty parent directory.
7. For AI-assisted editing read For AI HTML/README.md. Import a separate
   edited JSON copy rather than hand-editing the generated HTML or theme.json.

MFC1 packed private textures require MenuForge v0.29 or newer.
Page 05 radar overrides, legend icons and moving decorative layers require v0.30 or later.
v0.44 defaults to DrivingGPS=2 for stock radar. Use 1 to follow pause GPS or 0 to disable. Existing INI settings are preserved on update.
Use v0.32 for timelines, interactive artwork, fullscreen maps and GPS.
Use at least v0.31 for independent motion, legend resizing and PNG radar icons.
To migrate an old workspace without rasterizing, use Compact-Workspace.cmd
next to the matching editor, or --compact-copy and --compact-destination.
Do not merge an old workspace with a new one. This is an export, not a patch to
GTA's original files. No original game TXD, GXT, fonts.dat or EXE is changed.
To undo, close the game, rename/remove only the new menuforge folder, and
restore your backup. The exported theme alone does not install the ASI.
`
