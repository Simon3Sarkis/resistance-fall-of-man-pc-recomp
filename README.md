<p align="center"><img src="docs/banner.jpg" alt="Resistance: Fall of Man on PC" width="100%"></p>

<p align="center">
<a href="../../releases/latest"><img src="docs/buttons/download.svg" alt="Download" height="40"></a>
<a href="#install"><img src="docs/buttons/how-to-install.svg" alt="How to install" height="40"></a>
<a href="#what-is-in-it"><img src="docs/buttons/what-is-in-it.svg" alt="What is in it" height="40"></a>
<a href="#steam-deck-and-linux"><img src="docs/buttons/steam-deck-and-linux.svg" alt="Steam Deck and Linux" height="40"></a>
<a href="docs/STATUS.md"><img src="docs/buttons/status.svg" alt="Status" height="40"></a>
<a href="#something-is-wrong"><img src="docs/buttons/report-a-problem.svg" alt="Report a problem" height="40"></a>
</p>

<p align="center"><a href="https://recomplauncher.com/game/resistance-fall-of-man-pc-recomp"><picture><source media="(prefers-color-scheme: dark)" srcset="https://recomplauncher.com/assets/press/launcher/badge-light.svg"><img alt="Get it on RecompLauncher" src="https://recomplauncher.com/assets/press/launcher/badge-dark.svg" height="48"></picture></a></p>

<p align="center"><a href="docs/STATUS.md"><img src="docs/progress/panel.svg" alt="94% overall: Core game 94%, Platforms and input 93%, Performance 84%, Picture 97%, Player features 99%" width="100%"></a><br><sub>Our own estimates, not measurements. What each number stands for: <a href="docs/STATUS.md">Status</a></sub></p>

**Resistance: Fall of Man on PC** is an unofficial, native Windows, Steam Deck and Linux port of the PlayStation 3 game (2006), made from your own copy. The game's program is translated into C++ and compiled on your own PC, once. It is no emulator: what runs is a normal PC program with a Vulkan renderer.

> [!IMPORTANT]
> **Bring your own game.** You need your own copy of the game, the European (BCES00001) or USA edition (BCUS98107). There is no program code, no sound and no key of the game here, only the screenshots on this page.

> [!NOTE]
> Most tests ran on one PC and one Steam Deck, and matches and split screen have been tried much less than the campaign. See [Known problems](#known-problems) for open faults.

## THANK YOU SO MUCH, [CONTHEONE](https://github.com/contheone), FOR ALL YOUR TESTING. IT HELPED A LOT!

contheone tested nearly every version, played the whole campaign, and found many of the faults: the standstill between a film and the next level, keys that stayed down, the moving fog, the field of view of the weapon, the weapon wheel, the sound of the Slipskulls, the snow, and aiming through a sight.

<img src="docs/divider.svg" alt="" width="100%">

## Pictures

<p align="center">
  <img src="docs/pictures/york.jpg" alt="York" width="49%">
  <img src="docs/pictures/fight.jpg" alt="Under fire in Manchester" width="49%">
  <br><sub>York · Under fire in Manchester</sub>
</p>

<p align="center">
  <img src="docs/pictures/snow.jpg" alt="Snow in London" width="49%">
  <img src="docs/pictures/bristol.jpg" alt="Bristol" width="49%">
  <br><sub>"Burning Bridges": snow in London · Bristol</sub>
</p>

<p align="center">
  <img src="docs/pictures/stalker.jpg" alt="In a Stalker on the frozen Thames" width="49%">
  <img src="docs/pictures/nottingham.jpg" alt="Nottingham" width="49%">
  <br><sub>In a Stalker on the frozen Thames · Nottingham</sub>
</p>

<p align="center">
  <img src="docs/pictures/split.jpg" alt="Two players on one screen, in York" width="100%">
  <br><sub>Two players on one screen, in York</sub>
</p>

<img src="docs/divider.svg" alt="" width="100%">

## What is in it

**The game:** the campaign, alone or two players on one screen, and matches on one screen. The game's 44 skill points count as achievements. There is no play over the internet.

| What | In short |
|---|---|
| **Picture** | up to 4K, any frame rate up to 240, 16:9 to 32:9, HDR (Windows), colours |
| **Upscaling** | FSR 3 built in; DLSS as a download from NVIDIA; FSR 4 (Beta) and XeSS the same way (these two on Windows only) |
| **Field of view** | up to 120 degrees, the weapon has its own if you like |
| **Controls** | keyboard and mouse, or a controller, with the right signs on the screen; modern buttons (R2 fires, hold L2 to aim) or those of the PS3; aiming through a sight feels the same as without; the zoom as on the console or closer to newer games; settings for sticks that turn slowly; aiming by moving the controller (gyro), off at first |
| **Haptics** | the PS3 game had no vibration at all: here shots, hits and explosions are felt, made from the game's own sounds |
| **Sound** | stereo, 5.1 or 7.1, the game's own mix |
| **Checkpoints** | go back to any checkpoint you reached (campaign, one player) |
| **Extras** | off at first: any level, all weapons, no end of ammunition, no damage; with a save of its own |
| **Photo mode** | F3: the game stands still, the camera flies anywhere |
| **Map packs** | optional, for the European disc, if you have the packs and their licence files: Westmoreland, Camborne, Bracknell and Axbridge |
| **Saved games** | yours from RPCS3 can come along (Windows) |
| **Updates** | "Check for updates" in the game shows what is new and installs it |

All of it is in the game's own menu, under OPTIONS, PC SETTINGS:

<p align="center">
  <img src="docs/pictures/settings.jpg" alt="PC SETTINGS" width="49%">
  <img src="docs/pictures/photo.jpg" alt="Photo mode" width="49%">
  <br><sub>PC SETTINGS · Photo mode</sub>
</p>

**21:9**

<img src="docs/pictures/wide.jpg" alt="The game in 21:9">

<img src="docs/divider.svg" alt="" width="100%">

## Install

1. Take the newest version from [Releases](../../releases/latest) and unpack it.
2. Put your copy of the game, a decrypted folder or .iso, into the same folder. If something is still locked or missing, the setup says so and fetches what it needs (RPCS3, the PlayStation 3 system software) from its makers when you agree.
3. Start `Resistance Fall of Man.exe` and press INSTALL. It takes a few minutes, once.

A guide with pictures lies in the download:

<p align="center"><a href="../../releases/latest"><img src="docs/pictures/guide.png" alt="Pages of the guide" width="900"></a></p>

**Your PC:** Windows 10 or 11 (64 bit), or Linux with glibc 2.38 or newer (SteamOS 3.7, Ubuntu 24.04, Fedora 39, Debian 13). A processor with AVX2 (Intel from 2013, AMD from 2015), 8 GB of memory, a graphics card with Vulkan 1.3. 21 GB of free space for an .iso, 3 GB if your copy is a folder.

**Map packs:** put your packs (`.pkg`) and their licence files (`.rap`) into the same folder. The setup has an optional row for them, now or later.

<img src="docs/divider.svg" alt="" width="100%">

## Steam Deck and Linux

<p align="center"><img src="docs/pictures/deck.jpg" alt="York on the Steam Deck" width="800"></p>

There is a native version with a setup of its own, `Resistance-Fall-of-Man-...-Linux-x64.tar.gz` in the [releases](../../releases/latest). No Windows PC and no Proton are needed; the README inside has the steps. The game begins with a limit of 60 FPS there; without it our Steam Deck made 76 FPS on average in the heaviest place we know, at 10 W. FSR 3 and DLSS are there too (DLSS has not been tried on a GeForce card under Linux yet); FSR 4, XeSS, HDR and taking over saves from RPCS3 are only in the Windows version.

<img src="docs/divider.svg" alt="" width="100%">

## Known problems

- On the PC it was made on, the graphics driver has now and then lost the card when a scene begins. It is rare and we have not found the reason. The game says so and ends; please send a report if you see it.
- Uneven pictures with vertical sync on some laptops ([#11](../../issues/11)) and square shadows ([#27](../../issues/27)) were reported and did not show on our PCs. If you see one of them, please send a report made with 1.0.7.
- Long stairs are climbed a little faster above 30 FPS.
- Matches and split screen have been tried much less than the campaign.
- FSR 4 has not been tried on a real Radeon yet, and most tests ran on one PC and one Steam Deck.
- The page CONTROLS of the game shows your own buttons, but on the drawing of a PlayStation 3 controller.

<img src="docs/divider.svg" alt="" width="100%">

## Something is wrong?

In the game: OPTIONS, PC SETTINGS, SYSTEM, **SAVE A REPORT**. If the game does not start: "Resistance Fall of Man Configuration", SAVE A REPORT (both Windows). [Open an issue](../../issues) with that file, and write what happened, in which level and place. Never attach anything else out of the folder `recompdata`: it holds parts of the game.

<img src="docs/divider.svg" alt="" width="100%">

## For the curious

<details>
<summary><b>What lies here</b></summary>

| Folder | What |
|---|---|
| `port` | what this game needs beside the toolkit: its lists, menus, wide pictures, photo mode, haptics, setup texts, the Linux version |
| `kit` | the toolkit in the state this version was built with: translators for the PS3's two kinds of processor, the console's system calls, the renderer, setup and release tools. It has a [repository of its own](https://github.com/Simon3Sarkis/ps3-porting-playbook) |

</details>

<details>
<summary><b>Building it yourself</b></summary>

Needed: Windows, Visual Studio 2022 Build Tools with Clang, Python 3.12, and the decrypted programs of your copy (what `port/game.txt` names; the setup of a release makes these files out of your copy, in `recompdata/exe`). In the folder `port`:

```
bash ../kit/build_tools.sh
python ../kit/tools/translate_game.py
python ../kit/tools/build_game.py
python ../kit/tools/build_spu.py
python ../kit/tools/build_runtime.py
python ../kit/launcher/build.py program config --input-layer
```

`kit/README.md` and `kit/docs/INTERFACE.md` explain the names and files. The folder for Linux is `port/linux`, its setup `kit/linux_setup` (`kit/docs/LINUX_SETUP.md`).

</details>

<img src="docs/divider.svg" alt="" width="100%">

## Licence and thanks

The project's own code: GPL-3.0 (`LICENSE`), with an additional permission for NVIDIA DLSS, Intel XeSS and AMD FSR. Parts of others keep their licences: `NOTICE.md`. The icon was made by FrostWolf ([SteamGridDB](https://www.steamgriddb.com/icon/2950)) and shows artwork of the game, which belongs to Sony Interactive Entertainment, as does the game in the screenshots.

Thanks to the RPCS3 project, whose program decrypts your own copy, and to [contheone](https://github.com/contheone) for the testing.

If you like it, you can [support the project](https://buymeacoffee.com/cfkxws1i6i) on Buy Me a Coffee or [Ko-fi](https://ko-fi.com/simon70526).

A fan project. It has nothing to do with Sony or Insomniac Games and is not approved by them. "Resistance: Fall of Man" and "PlayStation" are trademarks of Sony Interactive Entertainment.
