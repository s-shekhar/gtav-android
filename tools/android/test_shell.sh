#!/bin/bash
# Phone test loop for shell-only changes (libgtav_fast.so, no game-code change): install a
# KEEP_DEBUGGABLE=1 RELEASE=1 APK over the installed game. The setup screen rebuilds the game only when the
# APK's recipe (assets/recipe.txt) differs from the one in files/game.txt, so a shell-only change needs no
# re-stamping; this stamps the APK's recipe anyway, for a phone whose game.txt predates recipes. Never for releases.
#   tools/android/test_shell.sh [APK]
set -e
source ~/android-tools/env.sh
APK=${1:-$(cd "$(dirname "$0")/../.." && pwd)/build/android/apk/gtav-recomp-release.apk}
adb shell am force-stop com.gtavrecomp.app
adb install -r "$APK" | tail -1
RECIPE=$(unzip -p "$APK" assets/recipe.txt | tr -d '\r\n')
adb shell "run-as com.gtavrecomp.app sh -c 'printf \"gtav-recomp android game 2\nrecipe $RECIPE\n\" > files/game.txt; cat files/game.txt'"
