# ALTITUDE

Follow [AGENTS.md](AGENTS.md).

```bash
Tools/build.sh            # compile the editor build
Tools/play.sh             # play from source
Tools/test.sh             # rule and physics tests, no window
Tools/logic.sh fly flow mission1   # scripted flights, no graphics (mission1 to mission6, ruins, guns, zone)
Tools/world3.sh           # build the level again from its scripts
Tools/views.sh name       # ten pictures from fixed places, for before and after
Tools/keys.sh             # every key and button on both drones; add "app" for the packaged game
Tools/ui.sh               # open every menu page at three sizes, find cut-off text, take pictures
Tools/film.sh             # make the title film and menu pictures again
Tools/package.sh          # make Packaged/Development/ALTITUDE.app
Tools/perf.sh "label|"    # measure the packaged app at 1080p, with nothing else running
BUILD=1 Tools/dmg.sh      # Shipping build and Mac DMG; Windows is in docs/installers.md
Tools/repo_check.sh       # before every commit: no Fab files, secrets or computer paths
```

Set `UE_ROOT`, or put the engine path in `.ue_root` (not in Git). More in [TESTING.md](TESTING.md).

The studio's helper agents and skills are in `.claude/`. Its hooks and settings were left out on purpose: they ask before every file edit.
