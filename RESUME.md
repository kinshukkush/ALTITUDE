# Resume here

**State on 2026-12-26:** version 0.3.1 is released. On top of it the new menus, the title film, key hints and markers are built and tested, but **not committed**: the owner said no commit, push or release until they say so. Rock and mountains (Phase 1) still wait for feedback. The Windows installer scripts have never packed the real game.

**New since the last note**
- New level `L_Archipelago3`: Megascans cliffs and boulders from the owner's Dark Ruins sample, layered rock, snow that lies on stones, wet rock near the waterfall, a mountain with a tunnel to fly through, a peak with a hole, a table mountain, floating stones.
- [Installers](docs/installers.md) for Mac and Windows, an app icon, and checks that run on every push.

- All controls in one table, every one tested in the packaged game: [docs/controls.md](docs/controls.md).
- Updated [README.md](README.md) with a `960×540` looping gameplay GIF (8.6 MB, 9.0 s) after `# ALTITUDE`, faded locked options with high-contrast readable error text explaining why locked & how to unlock, clamped mouse steering ring with subtle hairline guide, mouse/trackpad sensitivity fix (old/new values in [HANDOFF.md](HANDOFF.md)), and hovering Gun Drone compass/wind fix. Verified from source (`Tools/build.sh`, `Tools/test.sh`, `Tools/ui.sh`, full `Tools/keys.sh` 543/543, `Tools/repo_check.sh`); packaged app not rebuilt yet.

**Waiting for the owner**
- A yes to commit the new menus, and whether the 52 MB title film goes into Git LFS. It is ignored for now.
- Which key replaces Ctrl, see [docs/controls.md](docs/controls.md).
- Trackpad and gamepad tried by hand, and the music judged by ear.
- Feedback on the look of the rock. Do not start Phase 2 (trees) before it.

**Asked for next**
1. Anything the owner wants changed in the new menus: [docs/ui-brief.md](docs/ui-brief.md).
2. Phases 2 to 7 of the owner's list: trees, water, sky and weather, planets, game feel, polish. One at a time, with pictures before and after.
3. The Windows EXE: needs a Windows PC, see [docs/installers.md](docs/installers.md).

**Start with**
```bash
Tools/build.sh
Tools/test.sh
Tools/logic.sh fly flow tunnel
Tools/ui.sh               # every menu page at three sizes
Tools/keys.sh             # every key and button on both drones, two minutes
MAP=L_Archipelago2 Tools/play.sh   # the level before the new rock, kept until the owner approves the new one
```
Problems are in [KNOWN_ISSUES.md](KNOWN_ISSUES.md).
