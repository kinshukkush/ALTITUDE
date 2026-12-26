# Resume here

**State on 2026-12-26, version 0.3.1:** the owner's Phase 1, rock and mountains, is built. The control bugs are fixed. The new menus wait for the owner's yes to a mockup. The Mac DMG works and is in the GitHub release. The Windows installer scripts are ready but have never packed the real game. Everything except the Fab files is in a private GitHub repository.

**New since the last note**
- New level `L_Archipelago3`: Megascans cliffs and boulders from the owner's Dark Ruins sample, layered rock, snow that lies on stones, wet rock near the waterfall, a mountain with a tunnel to fly through, a peak with a hole, a table mountain, floating stones.
- [Installers](docs/installers.md) for Mac and Windows, an app icon, and checks that run on every push.

- All controls in one table, every one tested in the packaged game: [docs/controls.md](docs/controls.md).

**Waiting for the owner**
- Yes or changes to the [home screen mockup](docs/ui-mockup/home.html), including its font, Saira. Build no other new screen before that.
- Trackpad and gamepad tried by hand.
- Feedback on the look of the rock. Do not start Phase 2 (trees) before it.

**Asked for next**
1. The rest of the UI polish: [docs/ui-brief.md](docs/ui-brief.md).
2. Phases 2 to 7 of the owner's list: trees, water, sky and weather, planets, game feel, polish. One at a time, with pictures before and after.
3. The Windows EXE: needs a Windows PC, see [docs/installers.md](docs/installers.md).

**Start with**
```bash
Tools/build.sh
Tools/test.sh
Tools/logic.sh fly flow tunnel
Tools/keys.sh             # every key and button on both drones, two minutes
MAP=L_Archipelago2 Tools/play.sh   # the level before the new rock, kept until the owner approves the new one
```
Problems are in [KNOWN_ISSUES.md](KNOWN_ISSUES.md).
