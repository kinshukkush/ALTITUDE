# ALTITUDE

High-altitude flight. Zero room for error.

![Floating mountains above a sea of cloud](docs/pictures/world.jpg)

A realistic flight game for Mac. You fly a delta-wing drone between mountains that float above a sea of cloud. Small moons drift in and smash into the peaks. Dodge the rock, use the wind, watch the battery and the radio, and get home in one piece.

## Play
Open the DMG and drag ALTITUDE to Applications. To make the DMG, run `BUILD=1 Tools/dmg.sh`. For Windows and other details see [docs/installers.md](docs/installers.md).

| | Keyboard | Gamepad |
| --- | --- | --- |
| Roll, pitch (S is nose up) | A D, W S | right stick |
| Rudder | Q E | left stick |
| Throttle | Shift, Ctrl | left stick |
| Camera: chase, nose, cinematic | C | Y |
| Assisted or manual | M | X |
| Release pod | F | B |
| Pause, restart, skip replay | Esc, R, Space | Start, Back, A |

Gun drone, near the Dark Ruins or chosen in the menu:

| | Keyboard and mouse | Gamepad |
| --- | --- | --- |
| Move | W A S D | left stick |
| Up, down | Space or Shift, X | right, left shoulder |
| Aim | mouse, arrows, Q E | right stick |
| Guns | left button or J | right trigger |
| Rocket | right button, K or F | A |
| Zoom | Z | left trigger |
| Night vision, torch | N, L | pad up, pad down |
| Change aircraft | Tab | pad left |

## What is in it
- Free flight and six missions: ring run, scan the ruin, sensor pod, rescue beacon, collapsing peak, night raid.
- A tunnel through a mountain, a peak with a hole in it, and floating stones to weave through.
- A gun drone that takes over at the Dark Ruins, with guns, rockets and night vision.
- Clear, fog, snowstorm, dusk and night.
- Near-miss points, crash replay, best times, and five drone parts earned by flying. Nothing costs money.

## Build it yourself
Needs a Mac, Unreal Engine 5.8 and Xcode. Set `UE_ROOT` to the engine folder, or write that path in a file called `.ue_root`. Then see [TESTING.md](TESTING.md) for the commands.

The Fab files are not in this repository, because they are not ours to pass on. Without them the game does not look or run as it should. `Tools/fab.sh check` lists what is missing, and [docs/installers.md](docs/installers.md) says how to carry them to another computer.

More: [ASSETS.md](ASSETS.md), [TESTING.md](TESTING.md), [KNOWN_ISSUES.md](KNOWN_ISSUES.md).
