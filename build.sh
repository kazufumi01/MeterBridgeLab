#!/bin/bash
set -e
cd "$(dirname "$0")"
if [ -d "/Applications/Xcode.app/Contents/Developer" ]; then export DEVELOPER_DIR="/Applications/Xcode.app/Contents/Developer"; fi
cmake -B build -G "Unix Makefiles" -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_C_COMPILER=$(xcrun -f clang) -DCMAKE_CXX_COMPILER=$(xcrun -f clang++) \
  -DCMAKE_OSX_SYSROOT=$(xcrun --show-sdk-path) -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64" \
  -DJUCE_PATH=$HOME/Documents/jpkplugins/JUCE
cmake --build build --config Release -j
killall -9 AudioComponentRegistrar 2>/dev/null || true
auval -v aufx Ms10 Jpkl | tail -3

# standalone は未署名だと TCC が InvalidCode と判定しマイク許可が出ない。ad-hoc 署名する
for a in build/MeterBridge_artefacts/Release/Standalone/*.app; do codesign --force --deep -s - "$a"; done
