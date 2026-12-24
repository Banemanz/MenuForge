#!/usr/bin/env bash
# Standalone runtime build: no Go, editor, game files, or generated workspace required.
set -euo pipefail
cd "$(dirname "$0")"
mkdir -p build/asi-only dist
b=build/asi-only
s=runtime/freestanding
clang-cl --target=i686-pc-windows-msvc /nologo /c /O2 /GS- /GR- /EHs-c- /Zl /std:c++17 /clang:-ffreestanding /clang:-fno-builtin /Fo:$b/runtime.obj "$s/runtime.cpp"
for lib in kernel32 user32; do
 lld-link /lib /def:$s/$lib.def /machine:x86 /out:$b/$lib.lib
done
python3 "$s/undecorate_imports.py" "$b/kernel32.lib" "$b/user32.lib"
lld-link /dll /machine:x86 /nodefaultlib /entry:DllMain@12 /out:$b/MenuForge.asi "$b/runtime.obj" "$b/kernel32.lib" "$b/user32.lib" /dynamicbase /nxcompat /safeseh:no /timestamp:0
objdump -p "$b/MenuForge.asi" > "$b/pe-imports.txt"
python3 - "$b/pe-imports.txt" <<'PY'
import re,sys,pathlib
s=pathlib.Path(sys.argv[1]).read_text()
assert 'pei-i386' in s and 'PE32' in s and 'DLL' in s
assert set(re.findall(r'DLL Name: (\S+)',s))=={'KERNEL32.dll','USER32.dll'}
expected=set()
for n in ('kernel32','user32'):
 expected.update(re.findall(r'^_(\w+)@\d+$',pathlib.Path(f'runtime/freestanding/{n}.def').read_text(),re.M))
actual=set(re.findall(r'<none>\s+[0-9a-f]+\s+(\S+)',s))
assert actual==expected,(actual-expected,expected-actual)
print(f'PE32 x86: {len(actual)} verified imports, no external CRT')
PY
cp "$b/MenuForge.asi" dist/MenuForge.asi
sha256sum dist/MenuForge.asi
