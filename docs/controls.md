# Controls

One table in `Source/Altitude/AltInput.cpp` holds every control. Both drones, the list in the menu and the key test read it, so they cannot disagree. Change keys and buttons on the Controls page of the menu. Every change is saved.

| Delta wing | Keyboard, mouse, trackpad | Gamepad |
| --- | --- | --- |
| Steer | mouse or trackpad, A D W S, arrows | right stick, back is nose up |
| Rudder | Q E | left stick, sideways |
| Throttle | Shift more, Ctrl less | left stick, forward and back |
| Release pod | F | B |

| Gun drone | Keyboard, mouse, trackpad | Gamepad |
| --- | --- | --- |
| Move | W S A D | left stick |
| Aim | mouse or trackpad, arrows, Q E | right stick |
| Go up, go down | Space, X or Ctrl | RB, LB |
| Guns | left click or J | RT |
| Rocket | right click or K | A |
| Zoom | Z | LT |

| Both | Keyboard | Gamepad |
| --- | --- | --- |
| Camera | C | Y |
| Assist on or off | M | X |
| Night vision, lamp | N, L | D-pad up, D-pad down |
| Change drone, free flight only | Tab | D-pad left |
| Show or hide the key hints | H | D-pad right |
| Restart | R | View |
| Pause, resume, one page back | Esc or P | Menu, and B in menus |
| Skip the replay | Space | A |

**How the wing follows the mouse.** With assist on, swiping moves an amber ring and the wing flies to it and levels out by itself. With assist off, the mouse is a stick that returns to the middle. Any key or stick takes over at once.

**Ctrl and the arrow keys on a Mac: a real conflict.** macOS uses Ctrl with an arrow to change desktops, and it does so before the game hears of it. On the owner's Mac those shortcuts are switched on for left and right, and at their standard, which is on, for up and down. So holding Ctrl to go down (gun drone) or to slow down (wing) while steering with the arrows leaves the game. This was read from the macOS settings, not tried by hand. Nothing was changed yet; the owner decides. Suggested: only X for going down, and Z for less throttle on the wing. Until then: use X, or steer with the mouse. The Controls page says so too.

## Test of version 0.3.1, 2026-12-26
Newer results are in [TESTING.md](../TESTING.md).

`Tools/keys.sh app` presses every key, button and stick in the packaged game, on both drones, in all seven missions, and looks at what the drone does. The events go in where the keyboard and gamepad drivers put them.

| What | Result |
| --- | --- |
| Every control above, wing in six missions, gun drone in two | PASSED, 450 of 450 checks |
| Esc, P and Menu pause and resume in flight, during a crash and during the replay | PASSED in every mission |
| Esc after a click beside the menu; Esc and B from the hangar; Esc from the results | PASSED |
| Going down at 35 open places along the Night Raid, with X, X and W, X and Shift, Ctrl | PASSED, 140 of 140 |
| Changing keys, saving and resetting them, sensitivity and inverted pitch in the saved file | PASSED as rule tests |
| A real trackpad, a real mouse, a real gamepad, by hand | NOT TESTED |
