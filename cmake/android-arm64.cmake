# Initial cache for the Android arm64-v8a build:  cmake -C cmake/android-arm64.cmake ...
# Desktop-only backends/plugins are turned OFF rather than silently dropped.
set(WANT_QT6 ON CACHE BOOL "")
foreach(opt ALSA JACK WEAKJACK PULSEAUDIO PORTAUDIO SNDIO SDL
            VST VST_32 VST_64 CARLA SUIL LV2 GIG STK
            CALF CAPS CMT SWH TAP)
	set(WANT_${opt} OFF CACHE BOOL "")
endforeach()
set(WANT_OBOE ON CACHE BOOL "")
set(WANT_SF2 ON CACHE BOOL "")
set(WANT_MP3LAME ON CACHE BOOL "")
set(WANT_OGGVORBIS ON CACHE BOOL "")
set(WANT_SID ON CACHE BOOL "")
set(BUILD_TESTING OFF CACHE BOOL "")
