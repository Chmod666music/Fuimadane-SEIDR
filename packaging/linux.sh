#!/bin/bash
set -euo pipefail
export DEBIAN_FRONTEND=noninteractive
apt-get update -qq
apt-get install -y --no-install-recommends xdotool file desktop-file-utils squashfs-tools fonts-dejavu-core build-essential cmake ninja-build pkg-config libasound2-dev libfreetype-dev libfontconfig1-dev libx11-dev libxcomposite-dev libxcursor-dev libxext-dev libxinerama-dev libxrandr-dev libxrender-dev libgl1-mesa-dev libxkbcommon-dev libjack-jackd2-dev zlib1g-dev ca-certificates python3 git xvfb xauth libx11-xcb1
mkdir -p /tmp/project
cp -r /src/. /tmp/project/
cd /tmp/project
export CMAKE_BUILD_PARALLEL_LEVEL=2
g++ -std=c++20 packaging/test_guard.cpp -o /tmp/test_guard
/tmp/test_guard
g++ -std=c++20 packaging/test_native.cpp Source/FxNativeWindow.cpp -lX11 -o /tmp/test_native
xvfb-run -a /tmp/test_native
echo "X11 native 8x34 -> 1068x814 OK"
python3 packaging/linux.py tools
for tool in file desktop-file-validate mksquashfs xvfb-run xauth objdump ldd timeout; do
    command -v "$tool"
done
# Catch packaging errors before committing to a full JUCE compile.
mkdir -p probe.AppDir/usr/bin
cp /bin/true probe.AppDir/usr/bin/probe
cp /bin/true probe.AppDir/AppRun
cp Source/SeidrIcon.png probe.AppDir/probe.png
printf '[Desktop Entry]\nType=Application\nName=Probe\nExec=probe\nIcon=probe\nCategories=AudioVideo;Audio;\n' > probe.AppDir/probe.desktop
ARCH=x86_64 APPIMAGE_EXTRACT_AND_RUN=1 /tmp/appimagetool-x86_64.AppImage --runtime-file /tmp/runtime-x86_64 probe.AppDir /tmp/probe.AppImage
/tmp/probe.AppImage --appimage-extract >/dev/null
./squashfs-root/AppRun
echo "AppImage packaging probe OK"
if [[ -f /out/compiled.tar ]]; then
    echo "Restoring compiled binaries"
    tar -xf /out/compiled.tar
else
cmake -G Ninja -B build -S . -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 2 --target GranularLab_VST3 GranularLab_Standalone GranularSynthLab_VST3 GranularLab_CLAP GranularSynthLab_CLAP GranularSynthLab_Standalone seidr_clap_test
tar -cf /out/compiled.tar.tmp build/Granular{Lab,SynthLab}_artefacts/Release/{Standalone,VST3,CLAP} build/checks/Release/seidr_clap_test
mv /out/compiled.tar.tmp /out/compiled.tar
echo "Compiled binaries saved"
fi
python3 packaging/linux.py pack
