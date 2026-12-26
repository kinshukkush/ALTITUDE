# UI polish, the owner's brief of 2026-12-26

Improve the menu and HUD that exist. If `docs/ui-reference/index.html` appears, match it. Otherwise the style below, and one home screen mockup before anything else.

**State:** built on 2026-12-26 after the owner approved the [mockup](ui-mockup/home.html). Results are in [TESTING.md](../TESTING.md). Still OPEN: trackpad, gamepad and sound judged by the owner, and which key replaces Ctrl, see [controls.md](controls.md).

- **Style:** dark charcoal, off-white text, one amber accent, a little cool blue. Thin lines, soft panels, smooth transitions, hover and click sounds. The same fonts and spacing everywhere.
- **Home:** ALTITUDE, tagline, then Play, Drones, Settings, Controls, Quit. Play opens mission cards with picture, description and best score, then the choice of drone and weather. Nothing cut off. Check 1280x720, 1920x1080 and the owner's Mac in full screen, 3024x1964 with a notch.
- **Moving background:** a seamless loop of 30 to 60 seconds from the real game with both drones, gunfire, rockets, explosions, moon strikes and debris. Slow cuts, dark overlay, music and muffled sound, a setting to stop motion. As a video if that is lighter than a live scene. `-AltTest=poster` stages the first shot.
- **Settings:** graphics level, resolution, window mode, VSync, frame limit, volumes, sensitivity, inverted pitch. All of it is saved.
- **Controls page:** keyboard, mouse or trackpad and gamepad, with changing keys. `AltInput::Rebind` and the saved file are ready for it.
- **Pause, crash and mission-complete** in the same style.
- **Hints in flight:** the keys for this drone and mission at the start, a small bar at the bottom that H hides, keyboard or gamepad icons after the last input used (`bPadLast` knows), the goal and a marker toward it.
- **At the end:** pictures of every screen, every control as PASSED, FAILED, BLOCKED or NOT TESTED, and the owner checks trackpad and gamepad by hand.
