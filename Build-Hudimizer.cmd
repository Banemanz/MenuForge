@echo off
setlocal
cd /d "%~dp0"
where clang-cl >nul 2>nul || goto missing
where lld-link >nul 2>nul || goto missing
where python >nul 2>nul || goto missing
if not exist build\win32 mkdir build\win32
if not exist dist mkdir dist
clang-cl --target=i686-pc-windows-msvc /nologo /c /O2 /GS- /GR- /EHs-c- /Zl /std:c++17 /clang:-ffreestanding /clang:-fno-builtin /Fo:build\win32\runtime.obj runtime\freestanding\runtime.cpp || goto failed
for %%L in (kernel32 user32) do (
 lld-link /lib /def:runtime\freestanding\%%L.def /machine:x86 /out:build\win32\%%L.lib || goto failed
)
python runtime\freestanding\undecorate_imports.py build\win32\kernel32.lib build\win32\user32.lib || goto failed
lld-link /dll /machine:x86 /nodefaultlib /entry:DllMain@12 /out:build\win32\Hudimizer.asi build\win32\runtime.obj build\win32\kernel32.lib build\win32\user32.lib /dynamicbase /nxcompat /safeseh:no /timestamp:0 || goto failed
copy /y build\win32\Hudimizer.asi dist\Hudimizer.asi >nul || goto failed
echo Built dist\Hudimizer.asi using the same source as the supplied DLL.
pause
exit /b 0
:missing
echo clang-cl, lld-link and Python must be on PATH. Or use the prebuilt ASI.
:failed
echo Build failed. No changes to GTA.
pause
exit /b 1
