# This fork: Android changes on top of PR #91

`s-shekhar/gtav-android` is a fork of [`andrewnakas/gtav-recomp`](https://github.com/andrewnakas/gtav-recomp).
Its `main` is **PR #91** (branch `pr-91`) plus the Android work below. It is **source only**: no APK, no
game library, no game data. For released packages, see the upstream
[Releases](https://github.com/andrewnakas/gtav-recomp/releases). The upstream README's
[rules for forks](../README.md#keeping-it-clean-rules-for-forks-and-downstream-releases) apply here unchanged.

**Tested on a Samsung Galaxy S25 Ultra (Snapdragon 8 Elite), where it works flawlessly:** widescreen, the
render scale and upscaler, the menu with touch and controller, every cheat in the trainer, and installing an
update over the game without a rebuild. That is the only device it has been tested on. The changes were written
and built on a Mac, so other phones, and the Windows, Linux, macOS and iPhone builds with the new menu, have not
been tried.

## What changed

**Android defaults**

| Change | Where |
|---|---|
| Widescreen on, using the phone's own aspect ratio (it was Apple-only before) | `GameActivity.java` passes `--gtav_widescreen=true --gtav_widescreen_aspect=<long/short side>` before `args.txt`, which can still turn it off |
| Render scale 13/16 by default, GSR 1 upscaler by default; typed render scales snap to sixteenths (aligned with the game's 16x16 lighting tiles) | `gtav/src/native/backend.cpp`, `renderer.cpp` |
| Capture gestures (L3 + R3, four-finger tap) off on Android: they fired by accident and each capture writes hundreds of MB. `logs/capture_request` still works | `GTAV_CAPTURE_GESTURES` in `renderer.h` |
| Pipeline wait is 40 ms off Apple again (3 ms was tuned for a Mac and made patches of the world flicker on Android) | `gtav/src/native/backend.cpp` |
| App name "GTA V" and a launcher icon (see [the icon](#the-launcher-icon)) | `tools/android/app/` |

**Menu** (`gtav/src/native/`, shared by every platform)

- A new look: embedded Roboto font, dark panels with a green accent, switch rows instead of checkboxes,
  *Settings* and *Trainer* as tabs of one window, and a bright focus outline for controller navigation
  (`menu_style.{h,cpp}`, `menu_font.h`).
- On Android: **LB + L3** opens the settings and **RB + R3** the trainer. Elsewhere: RB + Back for the
  settings and LB + Back for the trainer (`menu.h`, `renderer.cpp`).
- A **trainer** page: see [`ANDROID_TRAINER.md`](ANDROID_TRAINER.md).

**Updates install without rebuilding the game.** The setup screen used to compare the hash of the whole
`libgtav_fast.so`, so every update rebuilt the game library on the phone (30 to 60 minutes). It now compares a
recipe hash and rebuilds only when the game library's own inputs change. See the section at the end of
[`ANDROID_STATUS.md`](ANDROID_STATUS.md), `tools/android/make_kit.sh`, and `GameFit.java` (host test:
`tools/android/test/GameFitTest.java`).

**Building**

- The Android cross build works from a Mac host (`tools/android/build_game.sh`, `make_kit.sh`, `build_xr.sh`,
  `tools/game_dll/gen_interface.py`).
- The native renderer builds on Android and other non-Apple targets (it needed some Apple-only types hoisted).
- `tools/android/build_apk.sh` takes the launcher icon from `tools/android/app/res/mipmap-*/ic_launcher.png`
  when present.

## Building this fork's APK

```
source ~/android-tools/env.sh
GAME_DLL=1 bash tools/android/build_game.sh build      # the shell: build/android-dll/libgtav_fast.so
RELEASE=1 bash tools/android/build_apk.sh              # build/android/apk/gtav-recomp-release.apk
```

Needs the Android SDK/NDK, the phone tools (`build_llvm.sh`, `build_dxc.sh`, `build_xr.sh`) and the SDK
(`build_sdk.sh`); see [`HANDOFF_ANDROID_PC_BUILD.md`](HANDOFF_ANDROID_PC_BUILD.md). **Read the whole build log**:
`build_apk.sh` runs `javac` with `|| true`, so a Java compile error does not stop it. Before you share the
APK, run the taint scan from the upstream rules (`tools/release/scan_release.sh`).

## Checking the menu without a phone

`tools/menu_preview/` builds two host tools from the real menu code and Dear ImGui:

- `preview` rasterizes a menu page to an image at any resolution (the phone layout included), to look at the
  design.
- `navtest` presses Up/Down/Enter on a test window and prints what takes the focus, to check controller
  navigation.

```
tools/menu_preview/build.sh
build/menu_preview/preview 3120 1440 1 trainer /tmp/trainer.ppm      # a Galaxy S25 Ultra's screen
build/menu_preview/navtest
```

## The launcher icon

`tools/android/app/res/mipmap-*/ic_launcher.png` is the Grand Theft Auto V logo, supplied by the fork's
owner for their own phone. It is Take-Two / Rockstar Games' trademark and artwork, **not** part of this
project and **not** covered by its GPL license. If you reuse this fork for builds you share, remove it (with
no icon files `build_apk.sh` builds an app with the default icon) or replace it with your own artwork.

## Third-party additions

- **Roboto Medium** (a Latin subset, `gtav/src/native/menu_font.h`): Copyright 2011 Google Inc., Apache
  License 2.0, taken from Dear ImGui's `misc/fonts`.
