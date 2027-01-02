# Status

[Back to the README](../README.md)

The full campaign is playable natively on Windows, Steam Deck and Linux, with a few rendering, frame-pacing and setup issues still open. As of version 1.0.7. The numbers are our own estimates, not measurements: they say how finished a part is, with what is still open.

The overall bar in the README is the weighted mean of the areas (their share stands in the heading), and an area is the weighted mean of its parts: x1 an extra, x2 important, x3 essential.

✅ done · 🔧 in progress · 🗺️ planned

### Core game (45%)

| | Part | Progress | Weight | What it means |
|---|---|---|---|---|
| ✅ | **Recompiler and runtime** | ![100%](progress/100.svg) | x3 | The program runs natively on the PC, from European (BCES00001) and USA (BCUS98107) copies. There is no play over the internet. |
| 🔧 | **Vulkan renderer** | ![90%](progress/90.svg) | x3 | Draws the game up to 4K, with more detail in the distance, sharper textures and flashlight shadows on every level if you like. Open: now and then the graphics driver loses the card when a scene begins. Square shadows were reported and did not show on our PCs ([#27](https://github.com/Simon3Sarkis/resistance-fall-of-man-pc-recomp/issues/27)). |
| 🔧 | **Campaign and matches** | ![90%](progress/90.svg) | x3 | The full campaign was played through, and split screen, local matches, 44 skill points and optional map packs work. Open: matches and split screen have been tried much less than the campaign, and a level 2 health-regen bug is open ([#3](https://github.com/Simon3Sarkis/resistance-fall-of-man-pc-recomp/issues/3)). |
| ✅ | **Sound** | ![100%](progress/100.svg) | x2 | Stereo, 5.1 and 7.1 with the game's own mix. |
| 🔧 | **Game files setup** | ![90%](progress/90.svg) | x2 | One-folder setup that knows a decrypted folder or .iso by itself, says what is missing and fetches it when you agree, and takes optional map packs. Open: an installation failure report ([#7](https://github.com/Simon3Sarkis/resistance-fall-of-man-pc-recomp/issues/7)). |
| ✅ | **Languages** | ![100%](progress/100.svg) | x1 | Version 1.0.4 added English, French, German, Italian and Spanish for texts and voices, plus Dutch and Portuguese for texts. |

### Platforms and input (15%)

| | Part | Progress | Weight | What it means |
|---|---|---|---|---|
| 🔧 | **Windows** | ![95%](progress/95.svg) | x3 | The main version, for Windows 10 and 11. Most tests ran on one PC. |
| 🔧 | **Steam Deck and Linux** | ![85%](progress/85.svg) | x3 | Native Linux x64 build (glibc 2.38+) with its own setup, averaging 76 FPS uncapped at 10 W in the heaviest known Steam Deck scene. FSR 3 and DLSS work there since 1.0.3; DLSS has not been tried on a GeForce card under Linux yet. FSR 4, XeSS, HDR and the import of RPCS3 saves are Windows only. |
| ✅ | **Controllers, keyboard and mouse** | ![100%](progress/100.svg) | x2 | Keyboard, mouse and controllers with two modern layouts or the classic PS3 buttons, matching prompts and consistent sight aiming. Version 1.0.7 adds aiming by moving the controller (gyro), tried with a DualSense, and how far a trigger has to be pulled. |
| ✅ | **Haptics** | ![100%](progress/100.svg) | x1 | Synthesizes vibration for shots, hits and explosions from the game's own sounds, where the PS3 original had none. |

### Performance (15%)

| | Part | Progress | Weight | What it means |
|---|---|---|---|---|
| 🔧 | **High frame rates** | ![90%](progress/90.svg) | x3 | Supports up to 240 FPS, 1.0.4 brought enemy and ally fire rates close to console pace, and 1.0.5 the loose hoses of dead enemies. Open: long stairs are climbed a little faster above 30 FPS. |
| 🔧 | **Frame pacing** | ![80%](progress/80.svg) | x2 | Even pictures with and without vertical sync on our PCs. Open: uneven pictures on some laptops ([#11](https://github.com/Simon3Sarkis/resistance-fall-of-man-pc-recomp/issues/11)); version 1.0.7 notes in its report what was late. |
| 🔧 | **Heavy scenes and Steam Deck** | ![80%](progress/80.svg) | x2 | Runs at 60 FPS capped (76 FPS uncapped at 10 W) in the heaviest tested Steam Deck scene, and World detail: High costs up to a fifth of speed. Open: large FPS drops reported in level 2 on an NVIDIA GPU ([#3](https://github.com/Simon3Sarkis/resistance-fall-of-man-pc-recomp/issues/3)). |

### Picture (12%)

| | Part | Progress | Weight | What it means |
|---|---|---|---|---|
| ✅ | **Resolution and widescreen** | ![100%](progress/100.svg) | x3 | Runs up to 4K with 16:9 to 32:9 aspect ratios across the game. |
| 🔧 | **Upscaling** | ![90%](progress/90.svg) | x3 | FSR 3 is built in on Windows, with optional NVIDIA DLSS, Intel XeSS and AMD FSR 4 (Beta) downloads. Open: FSR 4 has not been tried on a real Radeon card yet. |
| ✅ | **HDR and colours** | ![100%](progress/100.svg) | x2 | Colour settings everywhere, HDR on Windows. |
| ✅ | **Field of view and world detail** | ![100%](progress/100.svg) | x2 | Field of view up to 120 degrees, the weapon has its own if you like, and World detail: High draws the campaign twice as far. |

### Player features (13%)

| | Part | Progress | Weight | What it means |
|---|---|---|---|---|
| ✅ | **PC settings and film skipping** | ![100%](progress/100.svg) | x3 | All options live under OPTIONS, PC SETTINGS in the game's own menu, including skipping every film. EXTRAS, new in 1.0.5, has any level, all weapons and no damage, with a save of its own. |
| ✅ | **Built-in updates** | ![100%](progress/100.svg) | x2 | Check for updates inside the game shows what is new and installs the update. |
| ✅ | **Photo mode** | ![100%](progress/100.svg) | x2 | F3 pauses the game and lets the camera fly anywhere. |
| 🔧 | **Saved games** | ![95%](progress/95.svg) | x2 | Every checkpoint you reach is kept, and you can go back to it (campaign, one player). Saves from RPCS3 can come along on Windows, not yet on Linux. |
| ✅ | **Problem reports** | ![100%](progress/100.svg) | x1 | Save a report works in-game and in the Windows configuration tool and lists the slowest places encountered; Linux uses log files. |
