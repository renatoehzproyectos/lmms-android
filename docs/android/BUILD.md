# LMMS Android (arm64-v8a) — Build infrastructure (Phase 2)

**STATUS: scaffolding only. Nothing here has been compiled or run.** The authoring
environment had no CMake/NDK/Qt-for-Android, so every item is a first draft that
the first CI run will validate or break.

## Changes to upstream files (all small, grep `LMMS_BUILD_ANDROID`)
| File | Change |
|---|---|
| `cmake/modules/DetectMachine.cmake` | `ANDROID` -> `LMMS_BUILD_ANDROID` (was misdetected as Linux) |
| `src/lmmsconfig.h.in` | `#cmakedefine LMMS_BUILD_ANDROID` |
| `CMakeLists.txt` | Threads check includes Android; includes `android/AndroidPackaging` after `plugins/` |
| `src/CMakeLists.txt` | Android uses `qt_add_executable(lmms ...)` (shared lib + `apk` target); requires `WANT_QT6=ON` |
| `src/core/PluginFactory.cpp` | Android plugin search path = app (native lib) dir |

## New files
`cmake/android-arm64.cmake` (initial cache), `cmake/modules/android/AndroidPackaging.cmake`,
`android/package/AndroidManifest.xml`, `android/vcpkg.json`, `scripts/android/fetch-submodules.sh`,
`.github/workflows/android.yml`.

## Build (CI)
Push to a GitHub repo, branch `android`, run workflow `android`. Output artifact:
`LMMS-Android-arm64-debug.apk`. Submodules must be present: push a real
`git clone --recurse-submodules` of upstream; the fallback script clones HEAD (not reproducible).

## Choices that are guesses, to verify on first CI run
- Qt 6.8.3 + NDK r26.1.10909125 pairing; minSdk 28; targetSdk 35 (API 37 not assumed to be supported by Qt tooling; the app runs on newer Android regardless).
- `QT_ANDROID_EXTRA_LIBS` accepting generator expressions.
- vcpkg + Qt toolchain chaining; LMMS `Find*.cmake` modules (FFTW, Samplerate, SndFile, FluidSynth, Lame, OggVorbis) may not locate vcpkg packages and will likely need patches.
- (Resolved by reading `BuildPlugin.cmake`: plugins already `target_link_libraries(... lmms)`, so they link the shared lib on Android. Still unverified at runtime.)
- `applicationDirPath()` equals the native library directory on Android.

## Known blockers NOT yet addressed (from Phase 1)
`SharedMemory`/`SystemSemaphore` (shm_open/sem_open unsupported by Bionic) and `RemotePlugin`;
x86 intrinsics guards; no Oboe audio backend; no Android MIDI backend. These are Phase 3+ work
and the app is not expected to link/run correctly until they are done.

## Not supported (so far)
VST, Carla, ZynAddSubFx (RemotePlugin + FLTK), LV2 UIs, JACK/ALSA/Pulse, LADSPA bundles (off in preset).

---
# Phase 3 — Audio engine (UNTESTED: not compiled, not run on a device)

## Implemented (code written, never built)
- `include/AudioOboe.h`, `src/core/audio/AudioOboe.cpp`: Oboe output backend (float, stereo, LowLatency,
  Exclusive->Shared fallback, requests the engine's rate 44.1/48 kHz with Oboe resampling, fixed
  callback size = LMMS buffer size, reopen on `ErrorDisconnected`). Registered in `AudioEngine.cpp`
  (tried first on Android), `SetupDialog.cpp`, `src/core/CMakeLists.txt`, option `WANT_OBOE`
  (fetched via `find_package(oboe)` or FetchContent tag 1.9.3 as fallback).
- `SharedMemory.cpp` / `SystemSemaphore.cpp`: `LMMS_BUILD_ANDROID` branch using a **process-local**
  registry (no cross-process sharing). Fine for in-process plugins; `RemotePlugin`-based plugins
  (ZynAddSubFx, VST, ...) remain unsupported.
- Checked by reading: `Hardware.h` has ARM64 paths; `SlewDistortion` and `HilbertTransform` have
  non-SSE fallbacks. `lmms_math.h` fast-log has an `__SSE2__` guard (fallback not inspected in detail).

## NOT done
- Audio input/recording (Oboe input stream), background playback (foreground service + media session),
  automatic buffer tuning on underruns, MIDI backend (AMidi), measured latency, glitch testing.
- Correction to the Phase 1 report: "Bionic lacks shm_open/sem_open" came from my knowledge of Bionic,
  not from inspecting an NDK sysroot. The Android branch avoids relying on either.

---
# Phases 4-6 — Features, touch UI, storage (UNTESTED: nothing compiled or run)

## Phase 4 — feature isolation
- Upstream CMake already skips plugins whose dependency is absent (Vestige/VstBase/VstEffect need `LMMS_HAVE_VST`,
  ZynAddSubFx needs FLTK, Lv2*/Stk/Gig/Ladspa bundles need their `LMMS_HAVE_*`). `cmake/android-arm64.cmake`
  turns those options OFF, so unsupported plugins are omitted, not stubbed. Songs using them will load
  without those instruments (upstream behaviour for missing plugins; not verified on Android).
- Song Editor, Piano Roll, Beat/Bassline (Pattern) Editor, Mixer, Automation, effects and in-process
  instruments are the unmodified LMMS code; compile status unknown.
- SoundFont: Sf2Player builds only if FluidSynth is found (`android/vcpkg.json` requests it). Unverified.
- MIDI: **not implemented** (no Android MIDI backend). Piano Roll/keyboard input and MIDI *file* import/export
  use existing LMMS code; USB/BLE MIDI devices do not work.

## Phase 5 — touch UI
- `src/gui/AndroidSupport.cpp::prepareEnvironment()`: default `QT_SCALE_FACTOR=0.75` (a ~6.7" phone at
  Android density 3.0 would otherwise expose only ~900x400 logical px, too small for LMMS). Change it by writing
  a number (0.3-3.0) to `<app files dir>/ui-scale.txt` or setting `QT_SCALE_FACTOR`. No in-app setting yet.
- Landscape locked in the manifest. External keyboard uses Qt's normal key events (untested).
- Single-finger touch uses Qt's default touch->mouse synthesis (works for knobs, buttons, note drawing in theory).
- **Experimental** `TouchGestureFilter` (off by default; enable with `LMMS_TOUCH_GESTURES=1` or an empty file
  `<app files dir>/touch-gestures`): two-finger pan and pinch-zoom in Piano Roll, Automation Editor, Song Editor,
  by turning them into wheel events. Because Qt stops synthesizing mouse events for widgets that accept touches,
  the filter re-creates mouse events for single-finger input; this is the riskiest code in the port.
- NOT done: larger hit targets, touch-friendly resize handles for editor panels, on-screen piano, context menu on
  long-press, a dedicated phone layout. The desktop LMMS layout is kept as is.

## Phase 6 — storage
- LMMS works inside app-private storage (`AppDataLocation/lmms/`), so no storage permission is requested.
- Bundled `data/` (48 MB: presets, samples, themes) is packed as APK assets and extracted at first launch
  (and after each new build) to `AppDataLocation/lmms-data`; `LMMS_DATA_DIR` points there. Excluded: `locale/`
  (UI stays English) and dot-files such as ZynAddSubFX `.bankdir` (aapt drops them; Zyn is unsupported anyway).
- SAF bridge (File menu, Android only): *Import samples / SoundFonts / project from device...* copy picked files
  into the workspace; *Export file to device...* copies any workspace file out; after a WAV render finishes the
  save-as picker opens automatically. Relies on Qt's native Android file dialog returning `content://` URLs that
  `QFile` can read/write, and on `QFileInfo` giving the display name. Unverified assumptions.
- LMMS's own Open/Save dialogs still browse the app-private workspace; they do not reach shared storage.

## Unsupported / not implemented (current list)
VST/VSTi, Carla, ZynAddSubFx, LV2 (+UIs), LADSPA bundles, GIG player, STK, JACK/ALSA/Pulse/PortAudio/SDL backends,
MIDI devices, audio input/recording, background playback, in-app UI scale setting, translations, desktop file
manager integration ("show in folder"), 32-bit ABIs.
