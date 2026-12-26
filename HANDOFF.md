# Handoff

## Where things are
| Path | What |
| --- | --- |
| `Source/Altitude/AltFlightModel` | flight physics, in metres |
| `Source/Altitude/AltDrone` | the drone: input, cameras, sensing, autopilot, replay |
| `Source/Altitude/AltPlanet` | moons, debris, escape-route rule, difficulty |
| `Source/Altitude/AltMission` | mission goals |
| `Source/Altitude/AltGameMode` | game flow, quality levels, scripted tests |
| `Source/Altitude/AltHUD`, `AltMenu`, `AltAudio`, `AltWeather`, `AltSave` | as named |
| `Source/Altitude/AltUi` | colours, fonts, the title film player and the drawing helper that all menus use |
| `Source/Altitude/AltFilm` | scripted scenes that film the title, take the menu pictures and test pages, window, sound and loop |
| `Content/UI`, `Content/Movies` | fonts with licence, menu pictures; the title film, not in Git |
| `Source/Altitude/AltArms`, `AltFort`, `AltRuins`, `AltFx` | weapons and fire, breakable fort and targets, the Dark Ruins, effects |
| `ArtSource/Ruins` | which sample pieces are used, and where the ruins stand |
| `DarkRuinsMegascansSample`, `gundrone` | the owner's originals. Read only |
| `Tools/Art` | makes mountains and sounds from scripts |
| `Tools/Unreal` | imports art and builds the level |
| `Content/Maps/L_Archipelago3` | the level in use, made by `Tools/world3.sh` from `L_Archipelago2`; edits by hand are lost when that runs |
| `Content/Maps/L_Archipelago2` | the level before the new rock, made by `map_world2.py`. The new one starts from it, so keep it |
| `Content/World3` | rock, cliff and snow materials of the new level, made by `world3.py` |
| `ArtSource/Cliffs` | which scans are used, their size, facing and colour, and the stone colour of each island |
| `Tools/dmg.sh`, `Tools/Mac`, `Tools/Windows`, `.github` | installers and checks, explained in [docs/installers.md](docs/installers.md) |
| `Content/Maps/L_Archipelago`, `Content/World` | the first world. Keep until the owner approves the new one |
| `Content/World2` | islands, materials, trees and clouds of the new world, made by `world2.py` |
| `Content/Fab` | downloaded Fab assets. Never commit |
| `Website` | landing page. Set the demo, trailer and hero video links at the top of its script |

## Rebuild the rock
```bash
Tools/ue_python.sh Tools/Unreal/world3.py   # materials
Tools/world3.sh                             # level, about a minute
Tools/views.sh mine                         # ten pictures from fixed places, in Saved/Rock/mine
```
New island shapes come from `Tools/Art/islands.py` and are imported by `world2.py`.

## Decisions made
- The title background is a video, not a live scene. A live scene with that much fire would take most of the graphics chip just for a menu. While the menu is open the 3D world is not drawn.
- All menus are one hand-drawn Slate widget in C++. That keeps one look, one way of moving with keys and gamepad, and lets a test see every word on every page.
- Resolution in full screen changes how finely the world is drawn; the text stays sharp. In a window it changes the window.
- The wing follows a ring in the sky under mouse or trackpad, not a virtual stick, because a swipe is short and a turn is long. With assist off it is a stick.
- Mouse/trackpad steering (2026-12-26): `bEnableMouseSmoothing` `True→False`, `bEnableFOVScaling` `True→False`; Wing/Gun scale `0.038/0.030→0.036` (before `AxisConfig=0.07`, i.e. `0.00252 rad/px`); Wing init clamp `±0.30→±0.60`; Manual stick `0.055→0.042` & decay `2.4→1.6`; Gun zoom `0.35` (double-scaled by FOV) `→0.45` (single scale); `AltInput::Load` clamps to `[0.2, 2.0]`; slider step `0.0556→0.05/1.8`. One setting (`Mouse and trackpad`) controls both drones.
- The DMG in the release is in two parts. GitHub allows 2 GB for a file, and cutting a quarter of the rock detail only for that was not worth it.
- The Megascans rock comes from the Dark Ruins sample the owner already has, so nothing new had to be downloaded. Moss and snow surfaces are mixed in the material, because the sample has none that fit.
- Cliffs are sunk half into the mountain and overlap. Standing free, they looked like boxes glued on.
- Cliffs are their own collision class, `ALT_CLIFF` in `AltScatter.h`. Rubble with a radius over 2.5 m ignores it.
- The repository is private: the licences of both drones and of the sample are still open, and only a private repository is safe with your own computers as runners.
- Unreal Engine 5.8 with C++. Own flight physics, because it is easier to tune and test than Chaos.
- Height zero in the level is 3200 m above sea level.
- The "lake" was two things: height fog that settled into a flat blue sheet, and undersides made with the same recipe as the peaks. Reflections were not involved.
- Cloud shape comes from `T_CloudMap`, where cover is an exact share of the sky. The engine's own noise is not evenly spread, which made cover settings useless.
- Finer cloud sampling (`-AltFine=3 -AltSelf=3 -AltReach=1.2`) looks smoother but costs 14 fps. Saved for an Ultra level.
- Of the owner's twelve rendering techniques: added are ground noise, relief, light through cloth, rim light, thin mist, and glow only from bright things. Unreal already did roughness, ambient occlusion, soft shadows and film-like colour. Left out are mirror reflections and water caustics, because there is no still water yet.
- Ruins are rebuilt in this order: `ruins_python.sh`, `ruins_copy.py`, `ruins.py`, `ruins_rock.py`, `map_ruins.py`. `map_ruins.py out` takes them away and puts the old mountain back.
- Medium stays the default until the owner has flown High.
- Kaggle was not used. The art takes seconds on this Mac, so nothing needed a GPU.
- Not used: godogen, Terrain3D, godot_voxel, unity-mcp, Jolt, Effekseer, recast, Audio2Face, sprite-gen. The brief rules most out, and Unreal covers the rest.

## Waiting for the owner
1. Look at the Fab page of the Dark Ruins sample and say which licence it shows.
2. Optional, for even better rock and for Phase 2. Add to the Fab library and download. They showed as free on 2026-12-25; check the price and licence on each page:
   - [Massive Nordic Coastal Cliff](https://www.fab.com/listings/08fc1d81-3d5b-463c-9110-bb95dfa6c53f), [Granite Cliff](https://www.fab.com/listings/9253e224-5522-4052-82e2-2447e62ff80f), [Mossy Rock Formation](https://www.fab.com/listings/191a7a1c-1876-40b4-b2b3-713a3f0a5aef)
   - [Tundra Rocky Ground](https://www.fab.com/listings/f6bdefde-4f51-48c1-b7b7-f6ba019dc504), [Snow Embankment](https://www.fab.com/listings/3d107ff1-74c8-47ae-82b5-c5e9e2146beb)
   - [Norway Spruce, Megaplants](https://www.fab.com/listings/f87364c9-10a2-4834-8566-a0291c717758), price not confirmed
3. Fly the game and give feedback.
4. For Windows: a PC with Unreal 5.8. For other people's Macs: an Apple Developer ID. Both in [docs/installers.md](docs/installers.md).
5. Say what licence covers `UAV_DeltaWing.glb` and the gun drone.
