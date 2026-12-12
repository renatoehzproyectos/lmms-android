# Device testing report — Motorola Edge 50 Ultra (Android 17)

**No test has been run.** Every row is NOT TESTED until someone runs it on the device and fills it in.
Do not mark PASS without having done it.

| Area | Check | Result | Notes |
|---|---|---|---|
| Build | CI produces LMMS-Android-arm64-debug.apk | NOT TESTED | |
| Install | APK installs on Android 17 | NOT TESTED | |
| Launch | App starts, main window appears, no crash | NOT TESTED | first launch extracts ~48 MB |
| Audio | Sound out through speaker | NOT TESTED | |
| Audio | 44.1 kHz and 48 kHz | NOT TESTED | |
| Audio | Latency / underruns / glitches | NOT TESTED | check logcat for AudioOboe lines |
| Piano Roll | Draw/move notes by touch | NOT TESTED | |
| Piano Roll | Two-finger pan/zoom (experimental) | NOT TESTED | |
| Instruments | TripleOscillator, Monstro, ... play | NOT TESTED | |
| SoundFont | Import .sf2 and play | NOT TESTED | |
| Song | Song playback | NOT TESTED | |
| Projects | Save and reload .mmpz | NOT TESTED | |
| Projects | Import project from device (SAF) | NOT TESTED | |
| Export | WAV export + copy to device | NOT TESTED | |
| Memory | RSS during a medium project | NOT TESTED | |
| MIDI | External MIDI device | NOT SUPPORTED | no backend |
