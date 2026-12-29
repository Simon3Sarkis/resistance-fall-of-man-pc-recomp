My Game 1.0.3 - Steam Deck and Linux
====================================================

The PlayStation 3 game My Game (2006) as a native Linux program. It is made on your Steam Deck or Linux PC,
once, from your own copy of the game. You need your own copy: no game files are included. No Windows, no Wine or Proton, no
password.

1. Steam Deck: hold the power button, "Switch to Desktop".
2. Put everything into one folder, in any order:
     Needed     this download, unpacked
     Needed     your copy of the game, European (BCES00001) or USA (BCUS98107): a decrypted .iso, or a folder with PS3_GAME
     Needed     RPCS3 for Linux (.AppImage, from rpcs3.net). It decrypts the game once. This program has no keys
     Needed     the PS3 system software (PS3UPDAT.PUP, from playstation.com), if your RPCS3 does not have it yet
     Optional   the map packs for the European disc (.pkg), their licence files (.rap) and the updated EBOOT (.elf, decrypted)
   "Get what is missing" downloads RPCS3 and the system software from their makers. The game never.
3. Double click "Install My Game" (another Linux: right click on "Install My Game.sh",
   Run as a Program).
4. Press INSTALL. About 15 to 20 minutes on a Steam Deck. It can be stopped and goes on from there.
5. Play: in Steam under Non-Steam, or in the menu of the desktop.

What it needs
- Linux for 64 bit PCs with glibc 2.38 or newer (SteamOS 3.7, Ubuntu 24.04, Fedora 39, Debian 13 or newer), a processor with
  AVX2 (Intel from 2013, AMD from 2015), 8 GB of memory, a graphics card with Vulkan 1.3. Tried on a Steam Deck only.
- 22 GB of free space for an .iso. If your copy is a folder on the same drive, 4 GB: the files are not copied twice.

Good to know
- The settings are in the game: OPTIONS, PC SETTINGS. It begins with 60 pictures a second and vertical sync.
- The game goes into the folder ResistanceFallOfMan beside this download, or where you choose (an installation you already
  have stays where it is); saved games and settings are in "player" there.
- A new version: start its setup, it finds the installed game and goes on with it. Saved games and settings stay.
- Repair: start the setup again and press REPAIR.
- To remove it: delete that folder, the entry in Steam, and .local/share/applications/resistance-fall-of-man.desktop.
- Once at each start the game asks its page on GitHub whether there is a new version (PC SETTINGS, SYSTEM, "Notify me of
  updates" turns it off). All else goes online only when you press it. Nothing about you is sent; GitHub sees your address.
- Never pass on the installed folder: it contains the game.
- Upscaling: PC SETTINGS, GRAPHICS. FSR 3 is built in, DLSS (GeForce RTX) is downloaded from NVIDIA when you want it; DLSS
  has not been tried on a GeForce card under Linux yet. FSR 4 and XeSS exist for Windows only.
- Not in this version: HDR, taking over the saved games of RPCS3 or of the PC version.

Without a window:  setup/setup.sh --install --folder FOLDER [--to FOLDER] [--download]     more: setup/setup.sh --help
Licences: licenses/READ-ME-FIRST.txt. A fan project: it has nothing to do with Sony, Insomniac Games or Valve and is not
approved by them.

THANK YOU SO MUCH, CONTHEONE, FOR ALL YOUR TESTING. IT HELPED A LOT!     github.com/contheone
