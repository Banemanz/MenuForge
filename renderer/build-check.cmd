@echo off
cd /d "%~dp0"
where cl >nul 2>nul || (echo Run in x86 Native Tools Command Prompt for VS & exit /b 1)
cl /nologo /std:c++17 /EHsc /W4 /c windows_compile_check.cpp /Fo:"%TEMP%\safs_d3d9.obj"
exit /b %errorlevel%
