# Installers for Mac and Windows

| | Mac | Windows |
| --- | --- | --- |
| Command | `BUILD=1 Tools/dmg.sh` | `powershell -ExecutionPolicy Bypass -File Tools\Windows\package.ps1` |
| Makes | `Packaged/ALTITUDE-<version>-mac.dmg` | in `Packaged\Windows`: a folder with `ALTITUDE.exe`, a ZIP, and `...-setup.exe` with its `.bin` files |
| Checks itself | opens the DMG again, compares files and signature, writes a SHA-256 | stops early and lists what is missing, writes a SHA-256 |
| Runs on | a Mac | a Windows PC only |

`SPLIT=1` also makes `Packaged/Release`: the same DMG in two parts, because GitHub takes no file over 2 GB. Keep both parts in one folder, do not rename them, and open the one that ends in `.dmg`.

The version comes from `ProjectVersion` in `Config/DefaultGame.ini`. Change it there.

## Why Windows needs a Windows PC
Unreal Engine for Mac has no Windows compiler, shaders or libraries. There is no setting for it. The Mac version of the engine simply cannot make an EXE.

## What the Windows PC needs, once
1. Unreal Engine 5.8, Visual Studio 2022 (17.14 or newer) or 2026 with "Game development with C++", and Git with Git LFS.
2. [Inno Setup 6](https://jrsoftware.org/isinfo.php), free, for the installer. Without it you still get the ZIP.
3. About 120 GB of free disk.
4. The Fab files. They are not in Git, because they may not be shared as files. On the Mac run `Tools/fab.sh copy /Volumes/<drive>/AltitudeFab`, carry the drive over, then add `-Fab E:\AltitudeFab` to the command.

Try `-CheckOnly` first. It says in a few seconds what is still missing.

## Start both from GitHub
GitHub's own computers cannot do this: Unreal is far too large for them and may not be passed around. Your Mac and your PC do the work, and GitHub only starts it.
1. In the repository: Settings, Actions, Runners, New self-hosted runner. Follow the steps on each computer.
2. Give the runners the label `unreal`. Set `UE_ROOT`, and `ALTITUDE_FAB` if the Fab files are in another folder.
3. Actions, Installers, Run workflow.

Only use self-hosted runners while the repository is private. In a public one, a stranger's pull request could run code on your computer.

`Checks` runs by itself on every push. It tests the Windows packer and installer with a small stand-in game on a GitHub computer.

## Other people's Macs
macOS warns about apps that Apple has not checked. To avoid that:
1. Join the Apple Developer Program (paid) and make a "Developer ID Application" certificate.
2. Save a login once: `xcrun notarytool store-credentials altitude`.
3. `SIGN_ID="Developer ID Application: ..." NOTARY=altitude BUILD=1 Tools/dmg.sh`

Without this the game still opens: System Settings, Privacy & Security, Open Anyway.
