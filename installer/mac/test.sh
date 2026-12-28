#!/usr/bin/env bash
# Tries the Mac installer out on a build machine: for one user, over an older version, and for everybody.
#   installer/mac/test.sh 0.1.0          (beside Vaskikas-0.1.0-Mac and its installer)
# This is for a machine that is thrown away afterwards, not for your own.
set -uo pipefail
version="$1"; package="$PWD/Vaskikas-$version-Mac"; installer="$package-Installer.pkg"
if [ -z "${GITHUB_ACTIONS:-}" ]; then echo "Only for a build machine on GitHub."; exit 1; fi
failed=0
check() { local what="$1"; shift; if "$@"; then echo "  [PASS] $what"; else echo "  [FAIL] $what"; failed=$((failed + 1)); fi; }
same()  { diff -r "$1" "$2" > /dev/null; }
guided() { [ ! -f "$package/Vaskikas Users Guide.pdf" ] || same "$1/Applications/Vaskikas/Vaskikas Users Guide.pdf" "$package/Vaskikas Users Guide.pdf"; }
gone()  { [ ! -e "$1" ]; }
everything() {     # root: all of it is there as it is in the package
  same "$1/Library/Audio/Plug-Ins/VST3/Vaskikas.vst3" "$package/VST3/Vaskikas.vst3" && same "$1/Library/Audio/Plug-Ins/Components/Vaskikas.component" "$package/AU/Vaskikas.component" \
    && same "$1/Applications/Vaskikas/Vaskikas.app" "$package/Standalone/Vaskikas.app" && same "$1/Applications/Vaskikas/LICENSE.txt" "$package/LICENSE.txt" \
    && guided "$1"
}
unmarked() { ! xattr -r "$@" 2> /dev/null | grep -q com.apple.quarantine; }
signed()   { local b; for b in "$@"; do codesign --verify --deep --strict "$b" || return 1; done; }
mine=("$HOME/Library/Audio/Plug-Ins/VST3/Vaskikas.vst3" "$HOME/Library/Audio/Plug-Ins/Components/Vaskikas.component" "$HOME/Applications/Vaskikas/Vaskikas.app")

echo "For one user, without a password"
xattr -w com.apple.quarantine "0081;$(printf %x "$(date +%s)");Safari;" "$installer"            # (as a browser marks what it downloads)
check "the installer says that all went well" installer -pkg "$installer" -target CurrentUserHomeDirectory
check "both plugins, the app, the guide and the licence are in their places" everything "$HOME"
check "macOS will not ask about them: they do not carry the mark of a download" unmarked "${mine[@]}"
check "their signatures are whole" signed "${mine[@]}"

echo "Over an older version"
for b in "${mine[@]}"; do plutil -replace CFBundleShortVersionString -string 0.0.1 "$b/Contents/Info.plist"; touch "$b/Contents/left over.txt"; done
mkdir -p "$HOME/Documents/Vaskikas/Presets"; echo "from before" > "$HOME/Documents/Vaskikas/Presets/Mine.preset"
check "the installer says that all went well" installer -pkg "$installer" -target CurrentUserHomeDirectory
check "nothing of the older version is left" everything "$HOME"
check "one's own presets are still there" test -f "$HOME/Documents/Vaskikas/Presets/Mine.preset"

echo "What was put in"
killall -9 AudioComponentRegistrar 2> /dev/null; sleep 1
if auval -v aumu Vsk1 Vask > auval.txt 2>&1; then valid=0; else valid=1; tail -n 40 auval.txt; fi
check "Apple's own test accepts the Audio Unit" test "$valid" = 0
"${mine[2]}/Contents/MacOS/Vaskikas" > /dev/null 2>&1 & app=$!
sleep 6
check "the app opens and stays open" kill -0 "$app"
kill "$app" 2> /dev/null; wait "$app" 2> /dev/null

echo "For everybody, and only the VST3 plugin"
rm -rf "${mine[0]}" "${mine[1]}" "$HOME/Applications/Vaskikas"
cat > choices.plist <<'PLIST'
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0"><array>
<dict><key>choiceIdentifier</key><string>au</string><key>choiceAttribute</key><string>selected</string><key>attributeSetting</key><integer>0</integer></dict>
<dict><key>choiceIdentifier</key><string>app</string><key>choiceAttribute</key><string>selected</string><key>attributeSetting</key><integer>0</integer></dict>
</array></plist>
PLIST
check "the installer says that all went well" sudo installer -pkg "$installer" -target / -applyChoiceChangesXML choices.plist
check "the VST3 plugin is where every program looks for it" same "/Library/Audio/Plug-Ins/VST3/Vaskikas.vst3" "$package/VST3/Vaskikas.vst3"
check "the licence is in Applications" same "/Applications/Vaskikas/LICENSE.txt" "$package/LICENSE.txt"
check "and the guide, where the package has one" guided ""
check "there is no Audio Unit" gone "/Library/Audio/Plug-Ins/Components/Vaskikas.component"
check "there is no app" gone "/Applications/Vaskikas/Vaskikas.app"
check "it did not come back to the one user" gone "${mine[0]}"

xattr -d com.apple.quarantine "$installer"
if [ "$failed" -gt 0 ]; then echo "$failed of the checks failed."; tail -n 60 /var/log/install.log; exit 1; fi
echo "The installer does what it should."
