#!/bin/bash
# Runs after the installer has put a new part in place, and takes away other copies of that same part, so that only the new one is left.
# A copy counts as Konfekte by its bundle id, whatever its file is called. Saved kits, settings, sounds and other plugins are never touched.
# build-mac.sh fills in the next line for each part.
EXT=@EXT@; PLACE=@PLACE@; ID=lv.konfekte.drums
DISK="${3%/}"; NEW="$DISK$PLACE/Konfekte.$EXT"
[ -d "$NEW" ] || exit 0                                                # nothing new there, so keep what the person has
for base in "$DISK" "$DISK"/Users/* "${HOME:-/var/root}"; do
  [ -d "$base$PLACE" ] || continue
  # the slash at the end follows a folder that is a link; -prune stays out of the bundles
  find "$base$PLACE/" -maxdepth 4 -iname "*.$EXT" -prune -print0 2>/dev/null | while IFS= read -r -d '' old; do
    [ "$(/usr/libexec/PlistBuddy -c 'Print :CFBundleIdentifier' "$old/Contents/Info.plist" 2>/dev/null)" = "$ID" ] || continue
    if [ "$old" -ef "$NEW" ] && [ ! -L "$old" ]; then continue; fi     # the new one itself, also when a person's folder is a link to the shared one
    echo "Konfekte: removing the old copy $old"; rm -rf "$old" || echo "Konfekte: could not remove $old"
  done
done
exit 0
