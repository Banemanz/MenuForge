@echo off
setlocal
if not exist "%~dp0MenuForgeEditor.exe" (
 echo Put this script beside MenuForgeEditor.exe.
 pause
 exit /b 1
)
echo Close GTA and both editors before continuing.
echo This creates a NEW menuforge folder outside the game; original files remain unchanged.
set /p "source=Existing workspace folder (hudimizer or menuforge): "
set /p "dest=Existing output parent directory (outside GTA): "
if not defined source exit /b 1
if not defined dest exit /b 1
start "" /wait "%~dp0MenuForgeEditor.exe" --compact-copy "%source%" --compact-destination "%dest%"
if errorlevel 1 (
 echo Migration failed; source unchanged.
 pause
 exit /b 1
)
copy /y "%~dp0MenuForgeEditor.exe" "%dest%\menuforge\MenuForgeEditor.exe" >nul || exit /b 1
echo Ready: %dest%\menuforge
echo Back up the old ASI and workspace; install MenuForge.asi and the new folder as a pair.
pause
