#!/usr/bin/env bash
# Makes the Mac installer, on a Mac:
#   installer/mac/build.sh 0.1.0
# It takes the folder Vaskikas-<version>-Mac that the build puts together (.github/workflows/build.yml) and packs it into
# Vaskikas-<version>-Mac-Installer.pkg. Four parts to choose from: the VST3 plugin, the Audio Unit, the app, and the guide
# that always comes along. It goes to the places every Mac music program looks in, of everybody or of one user.
# installer/mac/test.sh tries it out.
#
# The package is not signed: that takes a paid account with Apple. So macOS wants to be asked twice before it opens it
# (docs/INSTALL-MAC.txt says how). What it has put in then runs without another question.
set -euo pipefail
version="$1"
cd "$(dirname "$0")/../.."
package="Vaskikas-$version-Mac"; out="$package-Installer.pkg"
work=$(mktemp -d); trap 'rm -rf "$work"' EXIT
mkdir -p "$work/vst3" "$work/au" "$work/app/Vaskikas" "$work/guide/Vaskikas" "$work/pages" "$work/parts"
ditto "$package/VST3/Vaskikas.vst3" "$work/vst3/Vaskikas.vst3"
ditto "$package/AU/Vaskikas.component" "$work/au/Vaskikas.component"
ditto "$package/Standalone/Vaskikas.app" "$work/app/Vaskikas/Vaskikas.app"
cp "$package/LICENSE.txt" "$work/guide/Vaskikas/"
if [ -f "$package/Vaskikas Users Guide.pdf" ]; then cp "$package/Vaskikas Users Guide.pdf" "$work/guide/Vaskikas/"; fi

part() {     # name, where it goes, whether there is a plugin or an app in it
  local more=()
  if [ "$3" = bundle ]; then
    pkgbuild --quiet --analyze --root "$work/$1" "$work/$1.plist"
    # Always to its own place (not to wherever another copy lies, a folder of downloads for instance), and over any version.
    plutil -replace 0.BundleIsRelocatable -bool NO "$work/$1.plist"
    plutil -replace 0.BundleIsVersionChecked -bool NO "$work/$1.plist"
    plutil -replace 0.BundleOverwriteAction -string upgrade "$work/$1.plist"
    more=(--component-plist "$work/$1.plist")
  fi
  pkgbuild --quiet --root "$work/$1" ${more[@]+"${more[@]}"} --identifier "fi.vaskikas.synth.$1" --version "$version" --install-location "$2" "$work/parts/$1.pkg"
}
part vst3  /Library/Audio/Plug-Ins/VST3       bundle
part au    /Library/Audio/Plug-Ins/Components bundle
part app   /Applications                      bundle
part guide /Applications                      files

cp installer/mac/welcome.html installer/mac/conclusion.html installer/pictures/mac-light.png installer/pictures/mac-dark.png "$work/pages/"
sed "s/@VERSION@/$version/g" installer/mac/Vaskikas.xml > "$work/Vaskikas.xml"
productbuild --quiet --distribution "$work/Vaskikas.xml" --resources "$work/pages" --package-path "$work/parts" "$out"
ls -l "$out"
