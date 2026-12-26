# Controls

One table in `Source/Altitude/AltInput.cpp` holds every control. Both drones, the list in the menu and the key test read it, so they cannot disagree. Keys can already be changed and saved in the code; the page for it comes with the new menus.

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
| Restart | R | View |
| Pause, resume, one page back | Esc or P | Menu, and B in menus |
| Skip the replay | Space | A |

**How the wing follows the mouse.** With assist on, swiping moves an amber ring and the wing flies to it and levels out by itself. With assist off, the mouse is a stick that returns to the middle. Any key or stick takes over at once.

## Test, 2026-12-26
`Tools/keys.sh app` presses every key, button and stick in the packaged game, on both drones, in all seven missions, and looks at what the drone does. The events go in where the keyboard and gamepad drivers put them.

| What | Result |
| --- | --- |
| Every control above, wing in six missions, gun drone in two | PASSED, 450 of 450 checks |
| Esc, P and Menu pause and resume in flight, during a crash and during the replay | PASSED in every mission |
| Esc after a click beside the menu; Esc and B from the hangar; Esc from the results | PASSED |
| Going down at 35 open places along the Night Raid, with X, X and W, X and Shift, Ctrl | PASSED, 140 of 140 |
| Changing keys, saving and resetting them, sensitivity and inverted pitch in the saved file | PASSED as rule tests; there is no page for them yet |
| A real trackpad, a real mouse, a real gamepad, by hand | NOT TESTED |
