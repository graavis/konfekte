#!/bin/bash
# Builds Konfekte for Mac and makes "Konfekte 0.1.0.pkg" in dist/. Needs the Command Line Tools (or Xcode), cmake and an internet connection the first time.
set -euo pipefail
cd "$(dirname "$0")/.."
V=$(sed -n 's/^project(Konfekte VERSION \([0-9.]*\).*/\1/p' CMakeLists.txt)
MAKER=$(sed -n 's/^set(KONFEKTE_MAKER "\(.*\)")$/\1/p' CMakeLists.txt); [ -n "$MAKER" ]
cmake -S . -B build-mac -DCMAKE_BUILD_TYPE=Release ${CMAKE_ARGS:-}
cmake --build build-mac --config Release --parallel "$(sysctl -n hw.ncpu)" --target Konfekte_All ${TARGETS:-}
A=build-mac/Konfekte_artefacts/Release
R=$(mktemp -d); S=$(mktemp -d); mkdir -p dist
for f in "$A/AU/Konfekte.component" "$A/VST3/Konfekte.vst3" "$A/Standalone/Konfekte.app"; do codesign --force --deep --sign - "$f"; codesign --verify --strict "$f"; done
part() { mkdir -p "$R/$1$3" "$S/$1"; E="${2##*.}"; sed "s|@EXT@|$E|; s|@PLACE@|$3|" installer/remove-old.sh > "$S/$1/postinstall"; chmod 755 "$S/$1/postinstall"; ditto "$2" "$R/$1$3/$(basename "$2")"; pkgbuild --quiet --analyze --root "$R/$1" "$R/$1.plist"; plutil -replace 0.BundleIsRelocatable -bool NO "$R/$1.plist"; pkgbuild --quiet --root "$R/$1" --component-plist "$R/$1.plist" --scripts "$S/$1" --identifier "lv.konfekte.drums.$1" --version "$V" --install-location / "$S/$1.pkg"; }
part au "$A/AU/Konfekte.component" /Library/Audio/Plug-Ins/Components
part vst3 "$A/VST3/Konfekte.vst3" /Library/Audio/Plug-Ins/VST3
part app "$A/Standalone/Konfekte.app" /Applications
mkdir -p "$S/res"; cp installer/CREDITS.txt "$S/res/"; sed "s|@MAKER@|$MAKER|" installer/welcome.txt > "$S/res/welcome.txt"
cat > "$S/dist.xml" <<X
<?xml version="1.0" encoding="utf-8"?>
<installer-gui-script minSpecVersion="1">
  <title>Konfekte $V</title>
  <options customize="allow" require-scripts="false" hostArchitectures="arm64,x86_64"/>
  <volume-check><allowed-os-versions><os-version min="11.0"/></allowed-os-versions></volume-check>
  <welcome file="welcome.txt"/><readme file="CREDITS.txt"/>
  <choices-outline><line choice="au"/><line choice="vst3"/><line choice="app"/></choices-outline>
  <choice id="au" title="Audio Unit" description="For Logic Pro and GarageBand"><pkg-ref id="lv.konfekte.drums.au"/></choice>
  <choice id="vst3" title="VST3" description="For Ableton Live, Bitwig, Cubase, Reason and others"><pkg-ref id="lv.konfekte.drums.vst3"/></choice>
  <choice id="app" title="Konfekte app" description="Plays Konfekte without a DAW"><pkg-ref id="lv.konfekte.drums.app"/></choice>
  <pkg-ref id="lv.konfekte.drums.au" version="$V">au.pkg</pkg-ref><pkg-ref id="lv.konfekte.drums.vst3" version="$V">vst3.pkg</pkg-ref><pkg-ref id="lv.konfekte.drums.app" version="$V">app.pkg</pkg-ref>
</installer-gui-script>
X
productbuild --distribution "$S/dist.xml" --resources "$S/res" --package-path "$S" "dist/Konfekte $V.pkg"
rm -rf "$R" "$S"; ls -la dist
