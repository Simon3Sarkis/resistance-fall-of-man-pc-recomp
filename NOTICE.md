# Parts of other projects

The project's own code is under the GPL-3.0 (`LICENSE`), with an additional permission for use with NVIDIA DLSS, Intel XeSS and AMD FSR (`LICENSE-ADDITIONAL-PERMISSION.txt`). These parts come from others and keep their licences:

| Part | Where | Licence and its text |
|---|---|---|
| rexglue SDK (setup window, pause menu, overlay; changed), with portions of the Xenia project | `kit/launcher/shared`, `kit/launcher/src/launcher_dialog.*`, `kit/launcher/tests/pause` | BSD 3-Clause, `kit/launcher/shared/LICENSE` |
| Dear ImGui | `kit/launcher/third_party/imgui` | MIT, `kit/launcher/third_party/imgui/LICENSE.txt` |
| SDL 3 (headers and a built library) and SDL_GameControllerDB | `kit/launcher/third_party/sdl3` | zlib, `kit/launcher/third_party/sdl3/LICENSE.txt`, `kit/launcher/packaging/licenses` |
| Vulkan headers | `kit/third_party/vulkan`, `kit/third_party/vk_video` | Apache 2.0 or MIT, in the heads of the files |
| Roboto Medium (font of the titles) | `port/launcher/look/title.ttf` | Apache 2.0, `port/launcher/look/title_licence.txt` |
| AMD FSR 3 | `kit/third_party/fsr3` | MIT, `kit/launcher/packaging/licenses/AMD-FSR3.txt` |
| The icon | `port/launcher/icon` | by FrostWolf, SteamGridDB; the artwork belongs to Sony Interactive Entertainment. Not under the GPL |
| Anton (font) | `kit/launcher/fonts` | SIL Open Font License 1.1, `kit/launcher/fonts/Anton-OFL.txt` |
| Inter (font) | `kit/launcher/shared/ui/fonts_inter.cpp` | SIL Open Font License 1.1, in the head of the file |
| Table of SPU opcodes for a test, from the Linux kernel (`arch/powerpc/xmon/spu-insns.h`, Copyright 2006 Free Software Foundation) | `kit/tests/spu/opcodes.py` | GPL-2.0-or-later |

`port/launcher/packaging/LICENCES.txt` lists what a built package would contain in addition (LLVM, Python, shaderc).
On Linux the films are decoded by the system's FFmpeg (LGPL), loaded at run time. The Linux download brings a small one of its own for systems that have none with H.264, with its sources and licence (`port/linux/top/licenses/READ-ME-FIRST.txt`).
