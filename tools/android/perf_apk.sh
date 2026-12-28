#!/bin/zsh
# perf_apk.sh TREE SUFFIX [OUT.apk]: build TREE's Android release APK as its own package,
# io.github.itsendymion.skieseternal.perf<SUFFIX> ("Skies PERF <SUFFIX>"), and install it beside
# the player's, for tools/android/opening_bench.py (docs/perf.md, "On Android"). The package
# edits are undone in TREE afterwards. A new package gets disc.rvz and font_western.bin copied
# on the device from the player's install. ANDROID_SERIAL picks the device. With
# PERF_APK_LABEL names it otherwise on the home screen (a build for the player to try). With
# PERF_APK_NO_INSTALL=1 it only builds (and copies to OUT), so a timing run on the device is left alone.
set -e
TREE=${1:A}; SUF=$2; OUT=${3:+${3:A}}
B=io.github.itsendymion.skieseternal
ADB=${ADB:-$(command -v adb || echo /opt/homebrew/share/android-commandlinetools/platform-tools/adb)}
source ~/projects/android-tools/env.sh
cd $TREE
[ -f build/android-arm64-release/build.ninja ] || nice -n 10 cmake --preset android-arm64-release > build-android-config.log 2>&1
nice -n 10 cmake --build --preset android-arm64-release > build-android.log 2>&1
python3 tools/android/pipeline_seed.py install --build build/android-arm64-release > /dev/null
sed -i '' "s/applicationId = \"$B\"/applicationId = \"$B.perf$SUF\"/" platforms/android/app/build.gradle.kts
sed -i '' "s/android:label=\"Skies Eternal\"/android:label=\"${PERF_APK_LABEL:-Skies PERF $SUF}\"/" platforms/android/app/src/main/AndroidManifest.xml
{ gradle -q -p platforms/android assembleDebug -PskiesNativeBuildDir=$TREE/build/android-arm64-release 2>&1 | grep -iE 'error|fail' } || true
git checkout -- platforms/android/app/build.gradle.kts platforms/android/app/src/main/AndroidManifest.xml
APK=platforms/android/app/build/outputs/apk/debug/app-debug.apk
[ -n "$OUT" ] && cp $APK $OUT && APK=$OUT
[ "${PERF_APK_NO_INSTALL:-0}" = 1 ] && { echo "built $APK"; exit 0; }
$ADB install -r $APK | tail -1
D=/sdcard/Android/data
$ADB shell "[ -f $D/$B.perf$SUF/files/disc.rvz ] || { mkdir -p $D/$B.perf$SUF/files && cp '$D/$B/files/Skies of Arcadia Legends (USA).rvz' $D/$B.perf$SUF/files/disc.rvz && cp $D/$B/files/font_western.bin $D/$B.perf$SUF/files/; }"
echo "perf$SUF installed"
