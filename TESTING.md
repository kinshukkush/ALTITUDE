# Testing

Words used: PASSED, FAILED, BLOCKED, NOT TESTED. A scripted test that never prints `ALTTEST done` counts as FAILED, and the tools say so.

## Commands
```bash
Tools/test.sh                                   # 14 rule and physics tests
Tools/logic.sh fly flow                         # flight, crash, replay, pause, results, lost signal
Tools/logic.sh mission1 mission2 mission3          # then mission4 mission5 mission6; at most three at once
Tools/logic.sh ruins ruinsnight zone                # Dark Ruins by day and night, the automatic change of aircraft
Tools/logic.sh guns gunsnight                       # gun drone at the stone fort
Tools/logic.sh tunnel                               # autopilot through the hole in the Crag
Tools/keys.sh                                       # every key, button and stick, both drones, all missions; "Tools/keys.sh app" in the packaged game
Tools/ui.sh                                         # every menu page at three sizes: cut-off or overlapping text, pictures; APP=1 for the packaged game
Tools/play.sh -RenderOffscreen -ForceRes -nosound -AltTest=loop   # is there a stop or jump where the title film starts again
Tools/play.sh -AltTest=window                       # window, full screen, resolution, frame limit on the real screen; it changes the saved window settings
Tools/play.sh -RenderOffscreen -ForceRes -AltTest=sound           # records the game's sound; read it with Tools/Art/listen.py
Tools/play.sh -RenderOffscreen -ForceRes -AltTest=sink   # going down along the Night Raid with four key combinations
Tools/perf.sh "label|"                              # speed at true 1080p; T=perfgun for the fort, T=perfruins for the cave, Q=1 for Medium
Tools/play.sh -AltTest=crash                    # one crash in seven pictures
Tools/play.sh -AltTest=impact                   # moon strike, broken shard, falling peak, with pictures
Tools/play.sh -AltTest=menu                     # title and hangar pictures
LIMIT=70 Tools/app.sh -RenderOffscreen -ForceRes -AltTest=perf -AltQuality=1 -NoVSync "-ExecCmds=t.MaxFPS 0"
```
Pictures go to `Saved/AltTests`. Fly a mission several times with `TAG=_a`, `TAG=_b` and so on: gusts and the beacon's place are random, so one pass proves little. Run speed tests alone.

## Results, 2026-12-26, new menus, not released
"Packaged" is the Development app from `Tools/package.sh Development`. The last change after the full key test only softened the shading behind the name; pages, menu keys, `flow` and speed were tested again after it.

| Check | Result |
| --- | --- |
| Every control on both drones in all missions, and every menu page by keys, gamepad and mouse, packaged | PASSED, 542 of 542 |
| Menu pages by keys, gamepad and mouse, packaged, final build | PASSED, 77 of 77 |
| Cut-off, overlapping or too wide text, packaged, at 1280x720, 1920x1080 and 3024x1898 | PASSED, no faults |
| Fonts, font licence, pictures and film inside the packaged app | PASSED. The film shows 0.15 to 0.17 s after the menu opens |
| Title film starting again, two rounds, from source | PASSED: no black frame, no jump, longest stop 2 frames of a 60 fps screen, which is normal for a 30 fps film |
| Contrast of the name and links over the film, first 16 s of the menu | PASSED: worst 8.9 and 6.1 to 1. Before the fix it was calculated at 2.2 and 1.0 |
| Window sizes, full screen, coarser picture, frame limit of 30, VSync, on the real screen, from source | PASSED, 7 of 7. The first run FAILED twice: it offered a size that changed nothing, now fixed, and the test expected too large a screen |
| Menu speed with VSync, on the real screen | 120 fps |
| Each volume slider, measured from the recorded sound, from source | PASSED: music, effects and "everything" each go silent or quieter alone. The warning voice was NOT TESTED |
| Rule and physics tests | PASSED, 14 of 14 |
| `fly`, `tunnel`, missions 1 to 6, `ruins`, `ruinsnight`, `zone`, `guns`, `gunsnight`, from source | PASSED |
| `flow`, packaged | PASSED, 14 of 14 |
| Speed on High, packaged, 1920x1080 | flight 64 and 65 fps, slowest 1% at 49; ruins 62 fps, slowest 1% at 44 |
| Ctrl with the arrow keys on macOS | conflict, read from the system settings, see [docs/controls.md](docs/controls.md) |

## Results, 2026-12-26, disabled options, mouse sensitivity and audit fixes (source)
| Check | Result |
| --- | --- |
| Build (`Tools/build.sh`) | PASSED (5.3 s final incremental build) |
| Unit tests (`Tools/test.sh`, incl. sensitivity clamping) | PASSED, 14 of 14 |
| Full key/mouse/stick/menu suite (`Tools/keys.sh`, all missions 0–6, 0g, menus, locked wing click) | PASSED, 543 of 543 |
| Menu layout & visual check (`Tools/ui.sh 720 1280 720 1080 1920 1080 mac 3024 1898`) | PASSED, 0 faults across all 30 page checks |
| Repository check (`Tools/repo_check.sh`) | PASSED, 1374 files |
| Real trackpad / mouse / gamepad feel (low/high speed, chase/nose, zoomed) | NOT TESTED (simulated input does not count) |
| Packaged app rebuild (`Packaged/Development/ALTITUDE.app`) | NOT TESTED |
| Trackpad, mouse, gamepad, sound by ear, by a person | NOT TESTED |
| The three links on the home page opening a browser | NOT TESTED, so that no page opens by itself |
| Shipping build, DMG, Windows with the new menus | NOT TESTED |

## Results, 2026-12-26, version 0.3.1, controls
| Check | Result |
| --- | --- |
| Every control in the packaged game | PASSED, 450 of 450, details in [docs/controls.md](docs/controls.md) |
| Rule and physics tests | PASSED, 13 of 13 |
| `fly`, `tunnel`, missions 1 to 6 on autopilot | PASSED |
| `flow`, `ruins`, `ruinsnight`, `guns`, `gunsnight`, `zone` | PASSED: 14, 9, 9, 11, 11 and 4 steps, none failed |
| Speed on High in flight, one run | 67 fps on average, slowest 1% at 50. The other levels are NOT TESTED again since 0.3.0 |
| DMG in two parts | PASSED: opened as one, signature intact, the game started from it and drew its menu |
| Title menu at 1280x720, 1920x1080 and 1512x949 | looked at: nothing cut off |
| Trackpad, mouse, gamepad, sound and difficulty, by a person | NOT TESTED |

## Results, 2026-12-26, version 0.3.0, new rock
| Check | Result |
| --- | --- |
| Rule and physics tests | PASSED, 12 of 12 |
| `flow`, from source | PASSED, 14 of 14 steps |
| `fly` and missions 1 to 6 on autopilot, one flight each | PASSED |
| `tunnel` | PASSED: under rock for 27% of the way, nearest wall 15 m, 43 m/s |
| `guns`, `gunsnight` | PASSED, 11 of 11 each |
| `ruins`, `ruinsnight` | PASSED, 9 of 9 each |
| `zone` | PASSED, 4 of 4 |
| `flow`, `tunnel` and `ruinsnight` in the packaged app | PASSED: 14 of 14, 1 of 1, 9 of 9. `flow` needs `LIMIT=330` there |
| Ten fixed views before and after, fog, dusk, night, a moon strike | looked at |
| Fresh copy from GitHub | PASSED: 1,364 files, three large files compared and identical. The game itself was not built from it |
| Shipping build and DMG | PASSED: all files and the signature match, and the game started from the DMG and drew its menu |
| DMG on another Mac, notarising | NOT TESTED |
| Windows EXE of the real game | BLOCKED: needs a Windows PC with Unreal |
| Windows packer with a stand-in game, on a GitHub Windows computer | PASSED: ZIP and installer made, installed with identical data, removed again. Runs on every push |
| Keyboard, mouse, gamepad, sound and difficulty, by a person | NOT TESTED |

### Speed, version 0.3.0
Packaged Development app, Apple M5 Pro, 1920x1080, `Tools/perf.sh`.

| Test | Average | Slowest 1% | Drawn at |
| --- | --- | --- | --- |
| High, wing flight with moons striking, two runs | 67 fps | 53 fps | 72% |
| High, inside the ruins, guns and rockets firing | 64 fps | 47 fps | 67% |
| High, stone fort under constant fire | 60 fps | 52 fps | 65% |
| Medium, wing flight | 91 fps | 45 fps | 64% |
| Medium, inside the ruins | 83 fps | 52 fps | 64% |
| Low, wing flight | 114 fps | 53 fps | 55% |

One run each unless noted. Before the rubble fix, High flight fell to 35 to 62 fps with freezes of over a second.

## Earlier results, with the gun drone and the Dark Ruins
| Check | Result |
| --- | --- |
| Rule and physics tests | PASSED, 12 of 12 |
| `flow`, from source and in the packaged app | PASSED, 14 of 14 steps |
| `fly` and missions 1 to 6 on autopilot | PASSED |
| `guns` and `gunsnight` at the fort | PASSED, 11 of 11 each |
| `zone`: changes aircraft at the fort, brakes, changes back | PASSED, 4 of 4. It failed first: the test waited too short a time |
| `ruins` and `ruinsnight`, from source; `ruinsnight` in the packaged app | PASSED, 9 of 9 |
| 60 rocks and 5 explosions on the gun drone | PASSED: 0.1 to 0.2 m from its place. The old code FAILED this at 6 m |
| Pictures of the ruins, the effects and six outdoor views | looked at; grey dots found, fixed and checked again |
| Keyboard, mouse, gamepad, sound and difficulty, by a person | NOT TESTED |
| Shipping build, notarising, another Mac | NOT TESTED |

### Speed then
Packaged Development app, Apple M5 Pro, 1920x1080, two or more runs each. The picture is drawn smaller and scaled up; on High the game picks 58 to 72% by itself.

| Test | Average | Slowest 1% | Drawn at |
| --- | --- | --- | --- |
| High, wing flight with moons striking | 64 to 66 fps | 35 to 54 fps | 63% |
| High, same, size held at 72% | 60 fps | 49 fps | 72% |
| High, inside the ruins, guns and rockets firing | 61 to 63 fps, first version 23 | 43 to 48 fps, first version 2.5 | 60% |
| High, stone fort under constant fire | 56 to 58 fps | 44 to 47 fps | 58% |
| Medium, wing flight, one run | 75 fps | 56 fps | 64% |
| Medium, inside the ruins, one run | 72 fps | 30 fps | 64% |
| Low | NOT TESTED since the new light | | |

Memory: 7.5 GB in flight on High.

## Earlier results, Phase 1
| Check | Result |
| --- | --- |
| Rule and physics tests | PASSED, 9 of 9 |
| `fly`: turns, climb, crash, replay, restart | PASSED |
| `flow`, from source and in the packaged app | PASSED, 14 of 14 steps |
| Return home from 4 headings (90 to 179 degrees off) | PASSED: faced home in 5 to 9 s, flew 1.3 to 1.4 km back, link returned |
| Missions 1 to 5 on autopilot in the new world | PASSED, two flights each |
| Crash, `impact`, title and hangar in the packaged app | PASSED, judged from pictures |
| No debug text in the app | PASSED, in every picture looked at |
| Four weathers | looked at in pictures |
| Landing page at 1600 and 375 wide, lightbox, demo pop-up | PASSED in the built-in browser; Safari NOT TESTED |
| Return home around obstacles close to rock | NOT TESTED |
| Keyboard, gamepad, manual mode, sound, difficulty, by a person | NOT TESTED |
| Shipping build, notarising, another Mac | NOT TESTED |

### Speed in Phase 1
Packaged Development app, Apple M5 Pro, 1920x1080, clear weather, 26 seconds of low flight with moons striking. One run each; expect 1 to 2 fps of difference between runs.

| Level | Before: average, slowest 1% | Now: average, slowest 1% | Memory now | Drawn at |
| --- | --- | --- | --- | --- |
| High | 65.5, 47.3 fps | 70.1, 61.6 fps | 6.2 GB | 72% then upscaled |
| High, trees hidden | none | 75.1, 59.5 fps | 6.2 GB | 72% |
| High, snowstorm | not in this set | 70.1, 62.8 fps | 6.2 GB | 72% |
| Medium, the default | 94.5, 63.7 fps | 93.9, 79.0 fps | 5.8 GB | 64% |
| Low | 114.3, 74.3 fps | 117.6, 97.8 fps | 5.1 GB | 55% |

Middle frame time on High: 14.94 ms before, 14.31 ms now. Full 1080p without upscaling is NOT TESTED.
