# ALTITUDE

High-altitude flight. Zero room for error.

![Floating mountains above a sea of cloud](docs/pictures/world.jpg)

A realistic flight game for Mac. You fly a delta-wing drone between mountains that float above a sea of cloud. Small moons drift in and smash into the peaks. Dodge the rock, use the wind, watch the battery and the radio, and get home in one piece.

## Play
Open the DMG and drag ALTITUDE to Applications. To make the DMG, run `BUILD=1 Tools/dmg.sh`. For Windows and other details see [docs/installers.md](docs/installers.md).

| | Keyboard, mouse, trackpad | Gamepad |
| --- | --- | --- |
| Steer the wing | swipe, or A D and W S (S is nose up) | right stick |
| Throttle | Shift, Ctrl | left stick |
| Fly the gun drone | W A S D, Space up, X down | left stick, RB up, LB down |
| Aim, guns, rocket | swipe, left click, right click | right stick, RT, A |
| Pause, resume, back | Esc or P | Menu |

All of them: [docs/controls.md](docs/controls.md).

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
