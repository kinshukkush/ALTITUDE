# Resume here

**State on 2026-12-26, version 0.3.0:** the owner's Phase 1, rock and mountains, is built. The Mac DMG works. The Windows installer scripts are ready but have never packed the real game. Everything except the Fab files is in a private GitHub repository.

**New since the last note**
- New level `L_Archipelago3`: Megascans cliffs and boulders from the owner's Dark Ruins sample, layered rock, snow that lies on stones, wet rock near the waterfall, a mountain with a tunnel to fly through, a peak with a hole, a table mountain, floating stones.
- [Installers](docs/installers.md) for Mac and Windows, an app icon, and checks that run on every push.

**Waiting for the owner:** feedback on the look of the rock. Do not start Phase 2 (trees) before it.

**Asked for next**
1. Phases 2 to 7 of the owner's list: trees, water, sky and weather, planets, game feel, polish. One at a time, with pictures before and after.
2. The Windows EXE: needs a Windows PC, see [docs/installers.md](docs/installers.md).

**Start with**
```bash
Tools/build.sh
Tools/test.sh
Tools/logic.sh fly flow tunnel
MAP=L_Archipelago2 Tools/play.sh   # the level before the new rock, kept until the owner approves the new one
```
Problems are in [KNOWN_ISSUES.md](KNOWN_ISSUES.md).
