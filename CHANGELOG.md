# Changelog

## Unreleased, 2026-12-26, new menus
Not committed yet.
- All menus are new, after the approved mockup: missions, briefing with choice of drone and weather, drones, settings, controls, pause, aircraft lost, mission complete. The font is Saira, with its licence in the game.
- The title has a moving background: a 50-second film from the real game with both drones, guns, rockets, explosions, two moon strikes and a falling peak. It starts again without a stop.
- Menu music, sounds for moving and choosing, and far-off sound for the film. All made here.
- Settings page: quality, resolution, window or full screen, VSync, frame limit, motion on or off, four volumes, two sensitivities, inverted pitch, flight assist, key hints. All of it is saved.
- Controls page: every key and gamepad button can be changed.
- In flight: a bar with the keys for this drone, hidden with H or D-pad right. It shows gamepad buttons once a gamepad is used. A panel with the goal, and an amber marker that points to it.
- The home page names the maker, with links to email, LinkedIn and GitHub.
- `Tools/ui.sh` opens every page and looks for cut-off or overlapping text. `Tools/film.sh` makes the film again.

Fixed:
- Up from "Play" jumped to the links in the corner, and the links could not be reached with Right.
- Bright moments of the film made the name and links unreadable.
- Disabled options on the briefing and Drones pages (locked drone, locked weather on Night Raid, unaffordable parts) now render clearly faded, show a default cursor instead of a hand, play the denied sound (`S_UiBack`), shake/pulse briefly, and show a fading red error message instead of silently playing the confirm sound.
- Disabled Drone part cards check affordability live on press so stale previous-frame state cannot block a purchase right after earning points.
- Turned off Unreal mouse smoothing and FOV scaling in `Config/DefaultInput.ini` so mouse/trackpad steering follows the sensitivity slider linearly without lag, speed-based drift, or double scaling when zoomed on the gun drone.
- Made X/Y mouse sensitivity symmetric on both drones, fixed Delta Wing pitch initialization clamp (`±0.60` instead of `±0.30`), clamped saved sensitivity values to `[0.2, 2.0]` in `AltInput::Load`, fixed Settings slider arrow step increments, aligned `AltSave.h` comment with the slider range, focused the game viewport when entering flight, and added a subtle guide line on the Delta Wing mouse steering ring.
- Fixed Gun Drone hovering heading bug on the HUD (compass, wind arrow, and objective pointer now follow `AimYaw` instead of near-zero velocity).
- Removed hardcoded `(F)` from the Sensor Pod objective text, removed a redundant double ground raycast in `AltMission.cpp`, skipped muted one-shot 2D sounds in `AltAudio.cpp`, and called `Debris->Preload()` after `AAltDirector::Clear()`.
- Updated `README.md` with a looping gameplay GIF (`docs/pictures/background.gif`, `960×540`, 9.0 s, 8.6 MB) right after `# ALTITUDE`, tightened the README to link out to the other notes.
- Clamped the Delta Wing mouse steering ring on-screen and replaced the thick black-bordered guide line with a subtle amber hairline only when cleanly on screen.
- Locked menu option error messages now use high-contrast off-white text on a tinted pill with a red accent bar (not just red text) and explain both why an option is locked and how to unlock or switch to it.

## 0.3.1, 2026-12-26, controls
- The delta wing can be steered with mouse or trackpad: swipe, and it flies to an amber ring.
- Esc pauses and resumes everywhere, also during a crash and its replay, and goes one page back in menus. P does the same. On a gamepad Menu does it, and B goes back in menus.
- Ctrl also makes the gun drone go down. On a Mac, Ctrl and a click no longer counts as a right click in the game.
- All controls are in one table, with changed keys, sensitivity and inverted pitch in the saved file. The settings page for them is still to come.
- `Tools/keys.sh` presses every key and button on both drones in every mission.
- The DMG can be cut in two for GitHub: `SPLIT=1 Tools/dmg.sh`.

Fixed:
- Gun drone: X did nothing while Shift was held, because Shift secretly also meant "up". Shift no longer does anything there.
- The right stick was upside down on both drones, because Unreal turns it over. Pushing up aimed down.
- After a click beside the menu, Esc and the arrow keys did nothing.
- The title menu was taller than the window, so Hangar and Quit could not be seen.
- F no longer fires rockets on the gun drone. It was never listed; use right click or K.

## 0.3.0, 2026-12-26, rock and mountains
The level before this is kept as `L_Archipelago2`.
- Cliffs, ledges and boulders from Megascans scans on every island: 2,675 cliffs, 461 outcrops, 4,340 boulders, tinted to match the stone they stand on.
- Rock is layered: bedded stone on steep faces, gravel, soil, grass and moss where it is flatter, lichen, snow that breaks up around stones, dark wet rock beside the waterfall.
- Five new shapes: the Crag with a tunnel wide enough to fly through, the Horn with a hole in its peak, a table mountain, two shards. Repeated islands were swapped for them.
- 631 small stones float in ribbons between the islands. More hanging blocks and roots.
- Mac DMG: `Tools/dmg.sh`. It opens the finished DMG again and compares every file and the signature.
- Windows EXE, ZIP and installer: `Tools/Windows/package.ps1`, for a Windows PC.
- App icon. Checks on GitHub for every push.

Fixed:
- A moon breaking up over the new cliffs stopped the game for up to 1.5 seconds. Large rubble now falls on the mountains but no longer tests itself against each cliff. The drone, bullets and wreckage still hit them.
- Rock materials were looked up on disk at the moment of an impact. They are now loaded at the start.
- The first DMG missed one library, because the packing tool ran out of room without saying so.
- 15 imported pictures carried the full path of a folder on this Mac.

## 2026-12-26, gun drone and Dark Ruins
- Second aircraft, from the owner's `gundrone` model: hovering flight, two guns with heat, eight rockets that reload, spent cases, recoil.
- Breakable things: a stone fort on one island, and pillars, crates, barrels and power cores in the ruins. Fire spreads, fuel explodes, loose parts fall with real physics.
- Dark Ruins from the owner's Fab sample, built into the Massif: 2,320 pieces, 703 of them breakable.
- The wing changes into the gun drone near the ruins and the fort, early enough to brake, and back when it leaves.
- Night weather with moon and stars, a torch, and night vision.
- Mission 6, Night raid. The aircraft can also be chosen in the menu.
- Light: warmer low sun, thin mist with light shafts, a rim light on the drone, cloth flags that glow with the sun behind them, finer ground relief.
- Drawing size adjusts itself to hold 60 fps (`-AltFixedSize` turns that off). Reflections are drawn at half size.

Fixed:
- Every effect carried Unreal's sample emitter and sprayed grey dots. It is gone from all 15 effects, and so are the long stutters while shooting.
- Rubble falling on the gun drone could push it through the floor. It now stays in the room under 60 rocks and 5 explosions.
- The cave ran at 23 fps. Its fire lights redrew their shadows every frame, the sun was drawn where it cannot reach, and tall columns fell in one piece.
- Explosions no longer play twice. Indoors they no longer blind the camera.

## 2026-12-26, Phase 1
Refinement, Phase 1. The first world is kept as `L_Archipelago`.
- Islands rebuilt: broken tapered undersides, hanging chunks, roots, falling pebbles. The lake look is gone.
- Clouds: billowing layers with gaps, a cloud floor below, and soft island shadows on them.
- Rock without melted ridges or stripes. Snow lies on ledges. Grass fades into soil and rock.
- Lighter shadows and undersides, haze with distance, snow that keeps its detail.
- 700 spruces on one island. One waterfall rebuilt with flowing water, spray and mist.
- Crash: the airframe breaks into nine parts, with sparks, rock chips, smoke and a camera shake. New crash camera and a closer replay camera.
- Larger outlined text on dark plates. A clear SIGNAL LOST banner that says whether return-home is flying.
- No engine debug messages on screen, in play or in the app.
- The orange "exhaust" was the wooden propeller blurred by motion. It is painted dark in the game; the model file is untouched.
- High now stays near 60 fps in its slowest frames.
- Landing page in `Website/`.

## 2026-12-25
First playable version. All seven build steps have a working result.
- Drone: own flight model with lift, drag, stall, thin air, damage; assisted and manual modes; three cameras.
- World: floating mountains, shards, ruin, home pad, ten waterfalls, four kinds of weather.
- Danger: moons that crash, throw debris and push the drone; breaking shards; a collapsing peak.
- Systems: wind and updrafts, battery, radio signal with fly-home, near-miss points.
- Game: free flight, five missions, menus, hangar with five parts, best times, crash replay.
- Sound: engine, wind, impacts, warnings, radio voice.
- Mac app and test tools.

Fixed the same day:
- Radio was lost behind a single mountain; it is now noisy there.
- Ring-run gates could sit too near rock; each now gets clear air.
- Rescue beacon could sit against a wall; it now needs room to circle.
- Cloud shadows left the whole world dark; the sun now reaches the ground.
- Game stalled for up to 0.4 seconds at impacts; the pieces are now loaded at the start.
- Replay camera was too far away. HUD labels were too faint.
- The flight test had silently skipped its crash check. Tools now fail a test that does not finish.
