# Rules for anyone working on ALTITUDE

## Read first, in this order
1. [RESUME.md](RESUME.md)
2. [HANDOFF.md](HANDOFF.md)
3. [KNOWN_ISSUES.md](KNOWN_ISSUES.md)

Then check `git status`.

## Never change or delete
- `UAV_DeltaWing.glb`: the owner's original model. Work on copies only. SHA-256 starts `f1275c43dcb88456`.
- `Claude-Code-Game-Studios-1.3.0/`: the studio template as downloaded. The parts in use are copies in `.claude/` and `docs/`.
- The owner's saved results (Unreal keeps them outside this folder).

## Ask the owner first
Commits, pushes, releases, deploys, uploads (including every Kaggle job), purchases, paid services or credits, cloud resources, large installs, and making the repository public.

The owner has said to work through all build steps and make design decisions without stopping. That does not cover the list above.

## Git
- The owner approved making the repository and the first push on 2026-12-26. Ask again for later ones. The remote is private.
- Commit messages say in detail what changed and why.
- Run `Tools/repo_check.sh` before every commit.
- Never add passwords, tokens, account details or local absolute paths.
- No AI author or co-author lines in commit messages.
- No Fab or Quixel files. That is the owner's rule. Other binary art goes through Git LFS.

## Reporting
- Tests are PASSED, FAILED, BLOCKED or NOT TESTED.
- Never invent results, screenshots or speed figures. Give the date and the exact command.
- If something was not checked, write OPEN.

## Working
- Small changes that can be undone. Do routine work without asking.
- Plain English, short sentences.
- Unreal scripts: use the tools in `Tools/`. They have time limits, so nothing hangs.
- After each big step update RESUME.md, HANDOFF.md and CHANGELOG.md. Keep each fact in one file and link to it.
- Every asset gets a line in [ASSETS.md](ASSETS.md) with its licence.
