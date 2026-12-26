# Known issues

## Open
- **Trackpad, mouse and gamepad were only tested by injected events,** never by hand. The strength of the mouse on the wing is a first guess.
- **Sensitivity, inverted pitch and changed keys have no page yet.** They work and are saved, but only the code can set them.
- **Explosions still dip.** On High the slowest 1% of frames run at 47 to 53 fps. The fort under constant fire is right at 60 on average, with nothing to spare.
- **Large rubble passes through the added cliffs** and lands on the mountain behind them. That is on purpose, see [HANDOFF.md](HANDOFF.md).
- **Some cliff bands look too straight** from close by, above all on the Massif's middle slope.
- **The Windows version has never been built.** The scripts are ready, but this Mac cannot make an EXE.
- **The DMG is signed for this Mac only.** Other Macs warn on the first start until the owner has an Apple Developer ID.
- **Only two rooms of the Dark Ruins are used:** the corridor and the first cave.
- **Only the nearest fire throws shadows.** More of them cost 1.5 ms each.
- **No person has flown it.** Every flight so far was by script or autopilot, so feel, difficulty and gamepad are unproven.
- **The autopilot can hit rock when boxed in.** It also flies the drone home when the signal is lost. It crashed in some Mission 4 flights. It now looks along its turns, and the beacon is only placed where there is room to circle. After that it passed 16 of 16, but tight spots elsewhere could still catch it.
- **The trees are stand-ins,** made here. Megaplants are BLOCKED until the owner downloads the asset in [HANDOFF.md](HANDOFF.md).
- **Snow and moss are mixed from textures,** not scanned snow and moss.
- **Grass is a texture.** It looks smooth from close up. There are no grass blades yet.
- **Trees grow on one island only,** as asked. 700 of them cost about 5 fps.
- **Clouds show some grain** on High when seen close and still.
- **Four waterfalls are still the old white columns.** Only the one on the Massif was rebuilt.
- **Fog and snowstorm hide most of the new clouds.**
- **The radio voice is the Mac's built-in speech.** Whether it may be shared in a game is OPEN. Replace it before giving the game to anyone.
- **The app is 3.2 GB,** the DMG 2.7 GB. Nobody has tried to shrink them.
- **A fresh copy from GitHub does not run by itself.** The Fab files are missing on purpose. `Tools/fab.sh check` lists them.
- **No Blueprint layer.** All wiring is in C++.
- `project.yaml` came from the studio template and is not set up for this project.

## Traps for developers
- Unreal hands over the right stick with its up and down swapped. Read sticks only through `AltInput::Stick`.
- Key presses are lost without a real window: with `-nullrhi` the viewport has no size. `Tools/keys.sh` uses a hidden window.
- Unreal gives keys to the focused widget, and a click can leave none. Keys that must always work go through `AAltGameMode::Key`.
- A level cannot be deleted and made again in one Unreal session. Use `Tools/world3.sh`, which removes the old file first.
- Unreal writes the full path of the source file into every imported picture. Run `Tools/Unreal/clean_paths.py` before a commit; `Tools/repo_check.sh` finds the rest.
- `dmgbuild` ignores a full disk image. Keep the spare size in `Tools/Mac/dmg_settings.py`, and do not hide the `.app` ending: that breaks the signature.
- Many small collision shapes plus dozens of moving rocks can stop physics for seconds. Test with `-AltTest=impact` and `stat dumphitches`.
- A new Niagara system comes with a sample emitter called "Fountain" that sprays grey dots. `NewSystem` in `AltFxBuilder` removes it; `Tools/Unreal/fx_strip.py` checks old ones. `-AltListFx` prints what each effect draws, `-AltNoFx=NS_Fire` hides one.
- A light that casts shadows must stand still. Moving it by a centimetre redraws its whole shadow.
- The Dark Ruins textures are virtual textures, so `r.VirtualTextures` must stay on.
- Never save anything inside `DarkRuinsMegascansSample/` or `gundrone/`. The game works on copies.
- A cloud material needs the "used with volumetric cloud" flag. Without it the engine skips the clouds and the whole world renders black.
- `T_CloudMap` must stay uncompressed and not streamed.
- Unreal hangs if a script deletes and remakes a Niagara effect in one session. Use `Tools/fx.sh`, which removes the old files first.
- Many C++ lines hold several statements. Never add a `//` comment in the middle of one. That once switched off the crash check.
- Meshes, effects and sounds are loaded by name. New folders must be added to the always-cook list in `Config/DefaultGame.ini`, or they will be missing from the app.
- Unreal ignores the asked window size on this screen. Use `-RenderOffscreen -ForceRes` for a true 1080p speed test.
