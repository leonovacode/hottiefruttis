# Test checklist (to be run on Windows 11 + Ableton Live)

Mark each line yourself; nothing here has been run yet.

1. [ ] CI build is green; `engine_test.exe` prints ALL CHECKS PASSED on Windows too
2. [ ] Run the Setup.exe; files appear in `C:\Program Files\Common Files\VST3\Hottie Fruttie by U2U.vst3`
3. [ ] Listed in Settings > Apps > Installed apps
4. [ ] Ableton: Preferences > Plug-Ins > VST3 System Folders enabled, Rescan; plugin found under Plug-ins > VST3 (U2U)
5. [ ] Load on MIDI track, play notes: sound, no clicks; polyphony 1/8/16
6. [ ] GENERATE x 50 in each category: no silence/noise bursts; note anything harsh
7. [ ] REGENERATE / MUTATE / RANDOMIZE (with groups off/on) / UNDO behave as described
8. [ ] Macros audible, automatable in Ableton (Configure), no zipper noise
9. [ ] Save / load / rename / delete preset; folder under `%AppData%\U2U\HottieFruttie\Presets`
10. [ ] Save Live set, close, reopen: same sound, macros, level, voices, sample (if file still there)
11. [ ] Import WAV (kick, vocal, 10 s loop): all 5 modes; original file unchanged (compare checksum)
12. [ ] Buffer sizes 64 / 128 / 512 / 2048 at 44.1 and 48 kHz: no glitches
13. [ ] CPU: Ableton CPU meter + Task Manager, 8 held notes with PAD and with TEXTURE; note numbers here: ____
14. [ ] RAM: Task Manager "Ableton" before/after loading 1 and 8 instances: ____
15. [ ] Plugin file size: ____ MB; installer size: ____ MB
16. [ ] Uninstall via Installed apps: VST3 folder gone, question about presets works (Yes removes `%AppData%\U2U\HottieFruttie`, No keeps it), no leftover processes
17. [ ] Run Ableton's VST3 validation / `pluginval` (strictness 5) - optional but recommended
