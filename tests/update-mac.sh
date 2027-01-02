#!/bin/bash
# For a throwaway Mac, such as GitHub's: installs the last release, litters it with old copies, updates to the new installer and checks what is left.
# Usage: update-mac.sh <old.pkg> <new.pkg> <KonfekteHost>
set -uo pipefail
MAKER=$(sed -n 's/^set(KONFEKTE_MAKER "\(.*\)")$/\1/p' "$(dirname "$0")/../CMakeLists.txt")
OLD=$1 NEW=$2 HOST=$3 W=$(mktemp -d) BAD=0
SYS=/Library/Audio/Plug-Ins USR=$HOME/Library/Audio/Plug-Ins DATA="$HOME/Library/Application Support/Konfekte" SOUNDS=$HOME/Music/Konfekte/Sounds
[ -z "${CI:-}" ] && { echo "This removes plugins. Run it on a throwaway Mac with CI=1."; exit 2; }
ok() { local n=$1; shift; if "$@"; then echo "ok    $n"; else echo "FAIL  $n"; BAD=1; fi; }
id() { /usr/libexec/PlistBuddy -c 'Print :CFBundleIdentifier' "$1/Contents/Info.plist" 2>/dev/null; }
version() { /usr/libexec/PlistBuddy -c 'Print :CFBundleShortVersionString' "$1/Contents/Info.plist"; }
copies() { find "$SYS/" "$USR/" /Applications/ "$HOME/Applications/" /Users/Shared/Library/Audio/ \( -iname '*.vst3' -o -iname '*.component' -o -iname '*.app' \) -prune -print 2>/dev/null | while IFS= read -r f; do [ "$(id "$f")" = lv.konfekte.drums ] && echo "$f"; done | sort; }
mine() { (cd "$HOME" && find "$DATA" "$SOUNDS" -type f -exec shasum -a 256 {} + | sort -k2); }

echo "== The last release"; sudo installer -pkg "$OLD" -target / || exit 1
V=$(version "$SYS/VST3/Konfekte.vst3"); echo "version $V"; "$HOST" names "$SYS/VST3/Konfekte.vst3" | sed "s/^FAIL /old  /"
mkdir -p "$DATA" "$SOUNDS/Sparkle/Snare"
echo '<KITS><KIT name="my kit" kit="1 2 3 4 5 6 7 0 1 2" fx="0.1 0.2 0.3 0 0 0.4 0 0.5"/></KITS>' > "$DATA/My kits.xml"
echo '<?xml version="1.0" encoding="UTF-8"?><PROPERTIES><VALUE name="seenHelp" val="1"/><VALUE name="size" val="125"/><VALUE name="tempo" val="host"/></PROPERTIES>' > "$DATA/Konfekte.settings"
cp /System/Library/Sounds/Ping.aiff "$SOUNDS/Sparkle/Snare/mine.aiff"
ok "a song saved in the old VST3" "$HOST" save "$SYS/VST3/Konfekte.vst3" "$W/vst3"
killall -9 AudioComponentRegistrar 2>/dev/null; ok "a song saved in the old Audio Unit" "$HOST" save au "$W/au"

echo "== Old copies, and two plugins that only look like Konfekte"
mkdir -p "$USR/VST3/Dāvis" "$USR/Components" "$SYS/VST3/Dāvis" "$HOME/Applications" "$USR/VST3/Other" "$USR/Components/Other"
cp -R "$SYS/VST3/Konfekte.vst3" "$USR/VST3/"; cp -R "$SYS/VST3/Konfekte.vst3" "$USR/VST3/Dāvis/Konfekte old.vst3"; cp -R "$SYS/Components/Konfekte.component" "$USR/Components/"
sudo cp -R "$SYS/VST3/Konfekte.vst3" "$SYS/VST3/Dāvis/" 2>/dev/null || { sudo mkdir -p "$SYS/VST3/Dāvis"; sudo cp -R "$SYS/VST3/Konfekte.vst3" "$SYS/VST3/Dāvis/"; }
cp -R /Applications/Konfekte.app "$HOME/Applications/"
for o in VST3/Other/Konfekte.vst3 Components/Other/Konfekte.component; do cp -R "$SYS/${o/Other\//}" "$USR/$o"; /usr/libexec/PlistBuddy -c 'Set :CFBundleIdentifier lv.someone.else' "$USR/$o/Contents/Info.plist"; done
copies; ok "8 copies before the update" [ "$(copies | wc -l)" -eq 8 ]; mine > "$W/before"

echo "== The update"; sudo installer -pkg "$NEW" -target / || exit 1
grep "Konfekte: " /var/log/install.log | tail -8; copies
ok "only the three new parts are left" [ "$(copies)" = "$(printf '%s\n' /Applications/Konfekte.app "$SYS/Components/Konfekte.component" "$SYS/VST3/Konfekte.vst3" | sort)" ]
N=$(version "$SYS/VST3/Konfekte.vst3"); echo "version $N"; [ "$N" = "$V" ] && echo "(the same version as the last release)"
ok "the same version in all three" [ "$N$N" = "$(version "$SYS/Components/Konfekte.component")$(version /Applications/Konfekte.app)" ]
ok "other plugins are still there" [ -f "$USR/VST3/Other/Konfekte.vst3/Contents/MacOS/Konfekte" -a -f "$USR/Components/Other/Konfekte.component/Contents/MacOS/Konfekte" ]
ok "saved kits, settings and sounds are untouched" diff "$W/before" <(mine)
ok "the maker's name in the Audio Unit's own list" [ "$(/usr/libexec/PlistBuddy -c 'Print :AudioComponents:0:name' "$SYS/Components/Konfekte.component/Contents/Info.plist")" = "$MAKER: Konfekte" ]
ok "the maker's name inside the VST3" "$HOST" names "$SYS/VST3/Konfekte.vst3"
ok "the song opens in the new VST3" "$HOST" load "$SYS/VST3/Konfekte.vst3" "$W/vst3"
rm -rf "$USR/Components/Other"; killall -9 AudioComponentRegistrar 2>/dev/null; sleep 2
ok "the Mac knows one Audio Unit, by the right maker" "$HOST" list
ok "the song opens in the new Audio Unit" "$HOST" load au "$W/au"

echo "== The same version again, with the person's folder linked to the shared one"
rm -rf "$USR/VST3"; ln -s "$SYS/VST3" "$USR/VST3"; sudo installer -pkg "$NEW" -target / || exit 1
ok "the new one is still there" "$HOST" names "$SYS/VST3/Konfekte.vst3"; rm "$USR/VST3"
rm -rf "$DATA" "$HOME/Music/Konfekte"
[ $BAD = 0 ] && echo "ALL OK" || echo "FAILED"; exit $BAD
