<div align="center">

<img src="https://capsule-render.vercel.app/api?type=waving&color=0:121519,45:233040,80:8c5e24,100:ffb547&height=200&section=header&text=CONTRIBUTING&fontSize=60&fontAlignY=40&animation=twinkling&fontColor=ECE9E2&desc=Help%20Build%20ALTITUDE%20%7C%20Code%2C%20Physics%2C%20UI%2C%20Docs%20and%20Testing&descSize=18&descAlignY=63" width="100%" alt="Contributing Header" />

<br/>

[![PRs Welcome](https://img.shields.io/badge/PRs-Welcome-FFB547?style=for-the-badge)](https://github.com/kinshukkush/ALTITUDE/pulls)
[![Issues](https://img.shields.io/badge/Issues-Report%20a%20Bug-9FC0D8?style=for-the-badge)](https://github.com/kinshukkush/ALTITUDE/issues)
[![Tests](https://img.shields.io/badge/Checks-Build%20%26%20Repo%20Guard-3DDC84?style=for-the-badge)](TESTING.md)
[![License](https://img.shields.io/badge/Code%20License-MIT-ECE9E2?style=for-the-badge)](LICENSE.md)

</div>

---

Thanks for your interest in contributing to **ALTITUDE**. Every bug report, test run, doc fix, and pull request helps make the game sharper.

## Read First

Before making changes, read these files in order:

1. [RESUME.md](RESUME.md) — current state and active priorities
2. [HANDOFF.md](HANDOFF.md) — architecture, file map, and design decisions
3. [KNOWN_ISSUES.md](KNOWN_ISSUES.md) — open bugs and engine traps
4. [AGENTS.md](AGENTS.md) — repository rules that apply to all contributors

## Ways to Contribute

- **Bug reports & playtesting:** especially real trackpad, mouse, gamepad, and audio feedback on macOS.
- **Windows builds & testing:** running and verifying `Tools/Windows/package.ps1` and `altitude.iss` on a Windows PC with Unreal Engine 5.8.
- **Flight physics & HUD:** aerodynamics tuning, camera feel, instrumentation, and mission flow.
- **UI & accessibility:** layout polish across `1280×720`, `1920×1080`, and notched Mac full-screen sizes, plus readable contrast and hints.
- **Documentation & tests:** clearer guides, regression tests in `AltFlightTests.cpp` / `AltKeyTest.cpp`, and honest test reports.

## Local Setup

### Prerequisites
- macOS 14+ (Apple Silicon) with **Xcode** and **Unreal Engine 5.8**
- **Git LFS** (`git lfs install`)
- Python 3 + `ffmpeg` (only needed for art/film scripts)

### Steps
1. Fork and clone the repository:
   ```bash
   git clone https://github.com/kinshukkush/ALTITUDE.git
   cd ALTITUDE
   git lfs pull
   ```
2. Point the scripts to your Unreal Engine 5.8 folder via `UE_ROOT` or a local `.ue_root` file (git-ignored):
   ```bash
   echo "/path/to/UE_5.8" > .ue_root
   ```
3. Check for external Fab assets (not distributed in Git):
   ```bash
   Tools/fab.sh check
   ```
4. Build and run the core checks:
   ```bash
   Tools/build.sh
   Tools/test.sh
   Tools/ui.sh
   Tools/keys.sh
   ```

## Hard Rules

- **Never overwrite originals:** do not modify `UAV_DeltaWing.glb`, `gundrone/`, `DarkRuinsMegascansSample/`, or `Claude-Code-Game-Studios-1.3.0/`.
- **No Fab or Quixel files in Git.** Only commit assets whose licence permits redistribution, use Git LFS for binary art, and record every new asset in [ASSETS.md](ASSETS.md) with its licence.
- **No secrets or local paths:** never commit tokens, credentials, account details, or paths containing your home directory.
- **No AI author or co-author lines** in commit messages.
- **Keep the code style:** the module compiles non-unity (`bUseUnity = false`) with `-Wshadow` enabled. Never put a `//` comment in the middle of a multi-statement line.
- **Report tests honestly:** label every check `PASSED`, `FAILED`, `BLOCKED`, or `NOT TESTED` with the date and exact command. Never fabricate screenshots or frame rates.

## Pull Request Checklist

1. Create a small, focused branch from `main`.
2. Keep changes minimal and reversible; avoid unrelated refactors.
3. Update [CHANGELOG.md](CHANGELOG.md), [TESTING.md](TESTING.md), and [KNOWN_ISSUES.md](KNOWN_ISSUES.md) when behavior or test results change.
4. Run the required checks:
   ```bash
   Tools/build.sh
   Tools/test.sh
   Tools/repo_check.sh
   ```
   If you touched UI, HUD, or input, also run `Tools/ui.sh` and `Tools/keys.sh` and attach screenshots.
5. Write a detailed commit message explaining **what** changed and **why**.
6. Open a pull request describing the fix, how you tested it, and any remaining `OPEN` / `NOT TESTED` items.

## Code of Conduct

Be respectful, direct, and constructive. Focus reviews on the code, physics, and player experience. Security issues must be reported privately via [SECURITY.md](SECURITY.md) rather than public issues.

---

<div align="center">
<img src="https://capsule-render.vercel.app/api?type=waving&color=0:121519,45:233040,80:8c5e24,100:ffb547&height=120&section=footer" width="100%" alt="ALTITUDE Footer" />
</div>
