<div align="center">

<img src="https://capsule-render.vercel.app/api?type=waving&color=0:121519,45:233040,80:8c5e24,100:ffb547&height=220&section=header&text=ALTITUDE&fontSize=76&fontAlignY=38&animation=twinkling&fontColor=ECE9E2&desc=High-Altitude%20Flight.%20Zero%20Room%20for%20Error.&descSize=20&descAlignY=60" width="100%" alt="ALTITUDE Header" />

<br/>

![ALTITUDE gameplay loop — delta wing, moon strike, gun drone, explosions and mountain tunnel](docs/pictures/background.gif)

<br/>

[![Unreal Engine](https://img.shields.io/badge/Unreal%20Engine-5.8-0E1128?style=for-the-badge&logo=unrealengine&logoColor=white)](https://www.unrealengine.com)
[![C++](https://img.shields.io/badge/C++-20-00599C?style=for-the-badge&logo=cplusplus&logoColor=white)](https://isocpp.org)
[![Metal SM6](https://img.shields.io/badge/Graphics-Metal%20SM6%20%7C%20DX12-FFB547?style=for-the-badge)](Config/DefaultEngine.ini)
[![Version](https://img.shields.io/badge/Version-0.3.1-9FC0D8?style=for-the-badge)](CHANGELOG.md)

[![Platform](https://img.shields.io/badge/Platform-macOS%20%7C%20Windows%20(scripts)-3DDC84?style=for-the-badge&logo=apple&logoColor=white)](docs/installers.md)
[![License](https://img.shields.io/badge/Code%20License-MIT-ECE9E2?style=for-the-badge)](LICENSE.md)
[![PRs Welcome](https://img.shields.io/badge/PRs-Welcome-FFB547?style=for-the-badge)](CONTRIBUTING.md)
[![Security](https://img.shields.io/badge/Security-Policy-233040?style=for-the-badge)](SECURITY.md)

[![Star History](https://img.shields.io/badge/Star%20History-Private%20Repo%20%7C%20Unranked-233040?style=for-the-badge&logo=github&logoColor=FFB547)](https://www.star-history.com/kinshukkush/ALTITUDE)

</div>

---

## About

A realistic macOS flight game built with **Unreal Engine 5.8** and C++. Pilot a **delta-wing drone** — and a hovering **gun drone** inside the Dark Ruins — between floating mountains above a sea of cloud while small moons drift in and shatter against the peaks.

Dodge falling rock, ride ridge lift and gusts, watch your battery and radio link, and make it home in one piece.

## Features

- **Free flight + 6 missions:** Ring Run, Scan the Ruin, Deliver a Sensor Pod, Rescue Beacon, Collapsing Peak, and Night Raid.
- **Two distinct aircraft:** a fast delta wing with custom aerodynamics and a hovering quad-duct gun drone with twin guns, rockets, and night vision.
- **Living floating world (`L_Archipelago3`):** Megascans cliffs and boulders, layered rock with snow and moss, wet waterfall stone, a fly-through mountain tunnel, a holed peak, a table mountain, and floating debris.
- **Weather & scoring:** Clear, Fog, Snowstorm, Dusk, and Night; near-miss combos, automatic crash replay, best times, and 5 earned drone parts (nothing costs money).
- **Custom Slate UI:** Saira typography (SIL OFL 1.1), gapless 50-second cinematic title film, mission cards, locked-option fade with readable unlock hints, live key/gamepad rebinding, linear mouse/trackpad sensitivity, and in-flight key hints (`H`).

## Play

Open the release DMG and drag `ALTITUDE.app` into Applications. To build a DMG locally, run `BUILD=1 Tools/dmg.sh`. For Windows packaging scripts and split-DMG details, see [docs/installers.md](docs/installers.md).

Full key, mouse, trackpad, and gamepad table (plus the macOS `Ctrl`+arrow note): [docs/controls.md](docs/controls.md).

## Build & Test

Requires **macOS** (Apple Silicon, macOS 14+), **Unreal Engine 5.8** (`UE_ROOT` or `.ue_root`), and **Xcode**. Third-party Fab assets are excluded from Git — run `Tools/fab.sh check` to see what is missing.

```bash
Tools/build.sh            # compile the C++ module
Tools/test.sh             # run 14 unit and physics tests
Tools/ui.sh               # check every menu page at 1280x720, 1920x1080, 3024x1898
Tools/keys.sh             # test all keys, buttons, sticks, and menu flows
Tools/logic.sh fly flow tunnel
Tools/film.sh             # regenerate Content/Movies/title.mp4
```

## Skills

Workflow skills copied from [Claude Code Game Studios](https://github.com/Donchitos/Claude-Code-Game-Studios) (`1.3.0`, MIT licence in `.claude/STUDIO-LICENSE.txt`) and kept in `.claude/skills/`:

| Skill | Purpose |
| --- | --- |
| `balance-check` | Find balance outliers, broken progressions, and economy imbalances |
| `bug-report` | Structured bug reports with reproduction steps and severity |
| `code-review` | Architectural review for coding standards, testability, and performance |
| `perf-profile` | Profile bottlenecks against frame-time budgets and rank fixes |
| `playtest-report` | Turn playtest notes into structured, actionable feedback |
| `smoke-check` | Critical-path automated smoke gate before hand-off |

Agent roles in `.claude/agents/`: `gameplay-programmer`, `level-designer`, `performance-analyst`, `qa-tester`, `sound-designer`, `technical-artist`, `ue-blueprint-specialist`, `ue-umg-specialist`, and `unreal-specialist`.

## Open-Source Tools & References

### Used in ALTITUDE
- [Claude Code Game Studios](https://github.com/Donchitos/Claude-Code-Game-Studios) — studio agent roles, skills, and workflow templates
- [Google Fonts — Saira](https://github.com/google/fonts) — game UI typeface (SIL OFL 1.1)
- [Poly Haven](https://polyhaven.com/a/rock_face_03) — CC0 rock/terrain textures
- [FFmpeg](https://github.com/FFmpeg/FFmpeg) — title film cutting and README GIF generation
- [fontTools](https://github.com/fonttools/fonttools) — static font instancing for Slate UI
- [dmgbuild](https://github.com/dmgbuild/dmgbuild) — macOS DMG packaging
- [Inno Setup](https://github.com/jrsoftware/issrc) — Windows installer script (`Tools/Windows/altitude.iss`)
- [Git LFS](https://github.com/git-lfs/git-lfs) — binary art, audio, and asset tracking

### 5 AI Game-Dev Tools
*Note: only Claude Code Game Studios is used in ALTITUDE; the others are listed as open-source references.*

1. **[Claude Code Game Studios](https://github.com/Donchitos/Claude-Code-Game-Studios)** *(used)* — 49 AI agents structured like a real game studio. Describe a game in one line and build toward a playable version.
2. **[Godogen](https://github.com/htdt/godogen)** — AI agent toolkit that builds complete games in Godot or Three.js, including sprites, 3D models, and sound effects.
3. **[Sprite Gen](https://github.com/aldegad/sprite-gen)** — Give it one hero drawing and generate walking, running, and attack animations ready for a game.
4. **[Unity MCP](https://github.com/CoplayDev/unity-mcp)** — Lets Claude control Unity directly. Describe what you want in the scene and it appears in seconds.
5. **[Godot MCP](https://github.com/Coding-Solo/godot-mcp)** — Runs your Godot game, captures runtime errors, and lets Claude fix bugs iteratively.

### 10 Free Open-Source Game-Dev Repos
*Reference list — Unreal Engine 5.8 handles these natively in ALTITUDE. Check each repository's licence before using it in a paid project.*

1. **[Jolt Physics](https://github.com/jrouwe/JoltPhysics)** — Multi-threaded rigid-body physics for falling, crashing, bouncing, and collisions (used in *Horizon Forbidden West* and *Death Stranding 2*).
2. **[Terrain3D](https://github.com/TokisanGames/Terrain3D)** — Editable 3D terrain system for Godot 4 with sculpting, ground painting, and LODs across kilometers of landscape.
3. **[Effekseer](https://github.com/effekseer/Effekseer)** — Real-time particle effect editor and runtime for explosions, spells, and combat hits.
4. **[Voxel Tools for Godot](https://github.com/Zylann/godot_voxel)** — Dig into and destroy voxel worlds with procedural caves and tunnels.
5. **[Recast Navigation](https://github.com/recastnavigation/recastnavigation)** — Navigation-mesh toolkit for AI pathfinding and crowd avoidance.
6. **Textures — [Material Maker](https://github.com/RodZill4/material-maker)** — Procedural PBR texture authoring and 3D model painting tool.
7. **Character Animation — [ozz-animation](https://github.com/guillaumeblanc/ozz-animation)** — Open-source C++ skeletal animation runtime and tooling.
8. **Lighter 3D Models — [meshoptimizer](https://github.com/zeux/meshoptimizer)** — Optimizes 3D meshes to shrink file sizes and speed up GPU rendering.
9. **Self-generating Terrain — [FastNoiseLite](https://github.com/Auburn/FastNoiseLite)** — Portable noise library for procedural terrain and biomes.
10. **Your Own Engine — [Bevy](https://github.com/bevyengine/bevy) / [raylib](https://github.com/raysan5/raylib)** — Lightweight open-source frameworks for building custom games or engines.

### Polishing the Models

> <sub>Render in linear HDR, apply ACES filmic tone mapping once after bloom, then convert to sRGB. Expose `[sunlit sand]` at mid-grey so fire rolls off to soft white instead of flat yellow.</sub>

## Contributing

Contributions are welcome — flight tuning, UI polish, bug fixes, docs, and macOS/Windows testing all help. Read [CONTRIBUTING.md](CONTRIBUTING.md) to get started.

## Documentation

| Document | Description |
| --- | --- |
| [CONTRIBUTING.md](CONTRIBUTING.md) | How to set up, build, test, and submit pull requests |
| [LICENSE.md](LICENSE.md) | MIT licence for code, plus third-party asset notice |
| [SECURITY.md](SECURITY.md) | Private vulnerability reporting and repo security rules |
| [ASSETS.md](ASSETS.md) | Asset inventory and licences |
| [TESTING.md](TESTING.md) | Test commands and recorded results |
| [KNOWN_ISSUES.md](KNOWN_ISSUES.md) | Open issues and developer traps |
| [CHANGELOG.md](CHANGELOG.md) | Version history |
| [docs/controls.md](docs/controls.md) | Complete controls table and macOS `Ctrl` note |
| [docs/installers.md](docs/installers.md) | Mac DMG and Windows EXE packaging guides |
| [docs/ui-brief.md](docs/ui-brief.md) | Menu and HUD design brief |

---

## Developer

<img src="https://user-images.githubusercontent.com/73097560/115834477-dbab4500-a447-11eb-908a-139a6edaec5c.gif" width="100%" alt="Divider" />

<div align="center">

### **Kinshuk Saxena**

<img src="https://readme-typing-svg.demolab.com?font=Fira+Code&weight=500&size=18&pause=1000&color=FFB547&center=true&vCenter=true&width=520&lines=Game+%26+Full+Stack+Developer;Unreal+Engine+5.8+%2B+C%2B%2B;Building+ALTITUDE;Always+Learning" alt="Typing SVG" />

<br/>

[![GitHub](https://img.shields.io/badge/GitHub-kinshukkush-181717?style=for-the-badge&logo=github)](https://github.com/kinshukkush)
[![LinkedIn](https://img.shields.io/badge/LinkedIn-kinshuk--saxena-0077B5?style=for-the-badge&logo=linkedin)](https://www.linkedin.com/in/kinshuk-saxena-/)
[![Portfolio](https://img.shields.io/badge/Portfolio-Visit_Website-FFB547?style=for-the-badge&logo=google-chrome&logoColor=121519)](https://portfolio-frontend-mu-snowy.vercel.app/)
[![Email](https://img.shields.io/badge/Email-kinshuksaxena3%40gmail.com-D14836?style=for-the-badge&logo=gmail&logoColor=white)](mailto:kinshuksaxena3@gmail.com)

<br/>

**Built with care by Kinshuk Saxena**

**Star this repo if you found it helpful!**

<a href="https://github.com/kinshukkush">
  <img src="https://img.shields.io/github/followers/kinshukkush?style=social" alt="Followers" />
</a>

</div>

---

<div align="center">
<img src="https://capsule-render.vercel.app/api?type=waving&color=0:121519,45:233040,80:8c5e24,100:ffb547&height=120&section=footer" width="100%" alt="ALTITUDE Footer" />
</div>
