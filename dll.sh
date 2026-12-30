#!/bin/bash
# Builds build-dll/lines_power.dll with the Visual Studio 2022 Build Tools, from WSL
set -e; cd "$(dirname "$0")"
TEMP_WIN=$(cd /mnt/c && cmd.exe /c 'echo %TEMP%' 2>/dev/null | tr -d '\r'); W="$(wslpath "$TEMP_WIN")/dirt_town_$(basename "$PWD")_build"
rm -rf "$W"; mkdir -p "$W"; cp -r src third_party "$W/"
cat > "$W/b.bat" <<'B'
@echo off
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1
cd /d "%~dp0"
set FLAGS=/nologo /MP /O2 /MT /EHsc /std:c++20 /utf-8 /W4 /DNDEBUG /DNOMINMAX /DWIN32_LEAN_AND_MEAN /DUNICODE /D_UNICODE /external:W0 /external:I third_party\modloader
mkdir o m
cl %FLAGS% /c /Fom\ src\base\*.cpp src\line\*.cpp src\net\*.cpp || exit /b 1
cl %FLAGS% /Foo\ src\*.cpp src\game\*.cpp m\*.obj /LD /Fe:lines_power.dll /link /Brepro user32.lib || exit /b 1
B
sed -i 's/$/\r/' "$W/b.bat"; (cd "$W" && cmd.exe /c b.bat) || { echo "the build failed"; exit 1; }
mkdir -p build-dll; cp "$W/lines_power.dll" build-dll/; rm -rf "$W"; echo "built build-dll/lines_power.dll"
