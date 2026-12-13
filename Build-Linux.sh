#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
CXX=${CXX:-clang++}; CL=${CL:-clang-cl}; LINK=${LINK:-lld-link}
b=build/freestanding; mkdir -p "$b" dist validation
for t in "$CXX" "$CL" "$LINK" python3 objdump go; do command -v "$t" >/dev/null; done
if [[ ! -f hudimizer/menu_table.bin ]]; then
 command -v go >/dev/null
 tmp=$(mktemp -d)
 (cd desktop; HUDIMIZER_SMOKE_EXPORT="$tmp" go test -count=1 -run '^TestSmokeWorkspace$' -v)
 mv "$tmp/hudimizer" ./hudimizer
 rmdir "$tmp"
fi
for test in core d3d live rows widgets dynamic text key_rows map_components overview_blips overview_draw map_terrain overview_crop; do
 "$CXX" -std=c++17 -O1 -g -fsanitize=address,undefined "runtime/freestanding/test_$test.cpp" -o "$b/test_$test"
 "$b/test_$test" hudimizer
done
"$CL" --target=i686-pc-windows-msvc /nologo /c /O2 /GS- /GR- /EHs-c- /Zl /std:c++17 /clang:-ffreestanding /clang:-fno-builtin /Fo:"$b/runtime.obj" runtime/freestanding/runtime.cpp
for lib in kernel32 user32; do "$LINK" /lib /def:runtime/freestanding/$lib.def /machine:x86 /out:"$b/$lib.lib"; done
python3 runtime/freestanding/undecorate_imports.py "$b/kernel32.lib" "$b/user32.lib"
"$LINK" /dll /machine:x86 /nodefaultlib /entry:DllMain@12 /out:"$b/Hudimizer.asi" "$b/runtime.obj" "$b/kernel32.lib" "$b/user32.lib" /dynamicbase /nxcompat /safeseh:no /timestamp:0
objdump -p "$b/Hudimizer.asi" >validation/pe-imports.txt
python3 - <<'PY'
import re,pathlib
s=pathlib.Path('validation/pe-imports.txt').read_text()
assert 'pei-i386' in s and 'DLL' in s and 'PE32' in s
assert set(re.findall(r'DLL Name: (\S+)',s))=={'KERNEL32.dll','USER32.dll'}
expected=set()
for f in ('kernel32','user32'):
 expected.update(re.findall(r'^_(\w+)@\d+$',pathlib.Path(f'runtime/freestanding/{f}.def').read_text(),re.M))
actual=set(re.findall(r'<none>\s+[0-9a-f]+\s+(\S+)',s))
assert expected==actual,(expected,actual)
print('PE32 x86 DLL; all declared imports verified; no external CRT')
PY
cp "$b/Hudimizer.asi" dist/Hudimizer.asi
# Build both editor targets from the same checked-out sources, with no network dependencies.
(cd desktop
 go test -count=1 ./...
 GOOS=windows GOARCH=amd64 CGO_ENABLED=0 go build -trimpath -ldflags='-s -w -H windowsgui' -o ../dist/HudimizerEditor.exe .
 GOOS=linux GOARCH=amd64 CGO_ENABLED=0 go build -trimpath -ldflags='-s -w' -o ../dist/HudimizerEditor-linux .
)
sha256sum dist/Hudimizer.asi dist/HudimizerEditor.exe dist/HudimizerEditor-linux
