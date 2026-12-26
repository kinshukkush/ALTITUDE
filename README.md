# ALTITUDE

![ALTITUDE gameplay loop](docs/pictures/background.gif)

High-altitude flight. Zero room for error.

A realistic macOS flight game built with Unreal Engine 5.8. Fly a delta-wing drone (and a hovering gun drone in the Dark Ruins) between floating mountains as small moons smash into the peaks.

*Animated preview cut from the 50-second in-game title film (`Content/Movies/title.mp4`, generated with `Tools/film.sh`). GitHub strips `<video>` tags pointing to local files, so a looping GIF is used here.*

## Play
Open the DMG and drag `ALTITUDE.app` to Applications. Build the DMG locally with `BUILD=1 Tools/dmg.sh`. Details and Windows scripts: [docs/installers.md](docs/installers.md).

- **Controls:** mouse/trackpad or keyboard/gamepad — every control is rebindable in-game on the **Controls** page. Full table and macOS `Ctrl`+arrow note: [docs/controls.md](docs/controls.md).
- **Content:** free flight + 6 missions, two drones, 5 weather modes, floating archipelago with a fly-through tunnel (`L_Archipelago3`), Dark Ruins, Saira menus with a seamless title film, in-flight hints (`H`), and 5 earned drone parts.

## Build and test
Needs macOS, Unreal Engine 5.8 (`UE_ROOT` or `.ue_root`), and Xcode. Fab assets are not in Git — run `Tools/fab.sh check` to list missing files.

```bash
Tools/build.sh
Tools/test.sh
Tools/ui.sh
Tools/keys.sh
```

More: [ASSETS.md](ASSETS.md) · [TESTING.md](TESTING.md) · [KNOWN_ISSUES.md](KNOWN_ISSUES.md) · [CHANGELOG.md](CHANGELOG.md) · [docs/ui-brief.md](docs/ui-brief.md)
