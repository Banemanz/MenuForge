package main

const workspaceInstall = `HUDIMIZER — INSTALLING AN EXPORTED WORKSPACE

1. Close GTA San Andreas and HudimizerEditor.exe.
2. Ensure the matching Hudimizer.asi is beside gta_sa.exe (ASI loader required).
3. In the game directory, rename any existing hudimizer folder to hudimizer-backup.
4. Copy the ENTIRE exported hudimizer folder into the game directory.
   Correct: GTA San Andreas/hudimizer/manifest.json
   Wrong:   GTA San Andreas/hudimizer/hudimizer/manifest.json
5. Launch GTA. F9 switches between custom and original menus.
6. To edit again, run HudimizerEditor.exe inside the installed workspace and
   choose Open Hudimizer workspace. Export to a new empty parent directory.

Do not merge an old workspace with a new one. This is an export, not a patch to
GTA's original files. No original game TXD, GXT, fonts.dat or EXE is changed.
To undo, close the game, rename/remove only the new hudimizer folder, and
restore your backup. The exported theme alone does not install the ASI.
`
