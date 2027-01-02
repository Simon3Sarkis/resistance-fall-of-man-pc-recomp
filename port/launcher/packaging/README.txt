My Game - PC version 1.0.7
==========================================

The PlayStation 3 game My Game (2006) as a PC program. It is made on your PC, once, from your own copy
of the game. You need your own copy: no game files are included.

With pictures, step by step: "My Game - Guide.pdf" beside this file.

What is in it
- The whole campaign, alone or two players on one screen, and matches on one screen. Any resolution and picture rate, 21:9
  and 32:9, field of view, HDR.
- Keyboard and mouse, and controllers, with the right signs on the screen. Buttons and keys can be changed. Aiming through a
  sight feels the same as without one ("Zoom sensitivity").
- Vibration (haptics), made of the game's own sounds; the PlayStation 3 game had no vibration at all. PC SETTINGS, CONTROLS:
  "Vibration (haptics)", "Vibration strength", "Adaptive triggers" (DualSense). Finest with a DualSense on its cable, a Switch Pro or Joy-Cons.
- The 44 skill points of the game count as achievements: a message when you earn one, a list in PC SETTINGS, SKILL POINTS.
- Upscaling: FSR 3 is built in. DLSS, FSR 4 (Beta) and XeSS are downloaded from their makers when you want them: PC SETTINGS,
  GRAPHICS, UPSCALING DOWNLOADS.
- Photo mode (F3). Surround sound, 5.1 and 7.1, the game's own mix. If speech is missing: PC SETTINGS, SOUND, Speakers, Stereo.
- The two map packs, if you own them: Westmoreland, Camborne, Bracknell and Axbridge, in MULTIPLAYER, OFFLINE GAME, CREATE
  GAME, "Map" (behind Thames; one press to the left gets you there). See "Installing". The download holds none of it.
- "Check for updates" (PC SETTINGS, SYSTEM) shows what is new and installs it.
What is known
- On the PC this was made on, the graphics driver has lost the card a few times when a scene began. It is rare, and the reason
  is not found yet. The game says so and ends. If you see it: SAVE A REPORT, please.
- Long stairs are climbed a little faster at high frame rates (2.3 instead of 2.8 seconds).
- Not there: play over the internet.
- Matches and split screen have been tried much less than the campaign.
- Split screen stays 16:9, and there is no pointer in the menu of a match: a swipe of the mouse chooses.
- FSR 4 has not run on a real Radeon yet. HDR was only measured, not seen on an HDR display.
- Tried on Windows 11 with a GeForce RTX 4090, and on a Steam Deck. Radeon, Intel and older PCs are news to us.
- Steam Deck and Linux have a download of their own. This one is for Windows.
Something is wrong?
- Start "My Game Configuration" and press SAVE A REPORT. It makes one small file in the folder
  recompdata\reports of the game and shows it to you. Names and folders of your PC are taken out, and nothing is sent by
  itself. It works too when the game does not start any more, or when the installation failed: then start the Configuration in
  the unpacked download. Make it soon after the fault: the last starts are in it.
- Send it with a new issue on github.com/Simon3Sarkis/resistance-fall-of-man-pc-recomp, and write: what happened, in which
  level and place, and what you were doing. A picture helps.
- Never send anything else out of the folder recompdata: it holds parts of the game.

THANK YOU SO MUCH, CONTHEONE, FOR ALL YOUR TESTING. IT HELPED A LOT!     github.com/contheone

Installing
1. Put everything into one folder, in any order. Folders inside it are fine.
     Needed     this download, unpacked (right click, Extract All)
     Needed     your copy of the game, European (BCES00001) or USA (BCUS98107): a decrypted .iso, or a folder with PS3_GAME
     Optional   the map packs, wherever they lie in the folder: the packs for the European disc (.pkg, one or both)
                and their licence files (.rap). Nothing else is needed for them
   You need not look for anything more. The setup sees by itself what in your copy is decrypted already. What is still
   locked is opened by RPCS3 on your PC, once (this program has no keys), together with the PS3 system software. Most
   copies need both, a decrypted .iso too. What of it is not there is downloaded from their makers when you press INSTALL:
   the setup says before what it is and how large. If you have them already, put them into the folder (RPCS3 as .7z or as
   a folder; PS3UPDAT.PUP, tested with 4.92, 4.93 has the same library).
   There is no update to bring: this port is made from the game as it is on the disc, version 1.00.
2. Start "My Game.exe". It looks through the folder by itself and shows what it found and what is missing.
   The game itself is never downloaded.
3. Press INSTALL. It takes some minutes, can be stopped, and goes on from there. Then the game starts.

What your PC needs
- Windows 10 or 11 (64 bit), a processor with AVX2 (Intel from 2013, AMD from 2015), 8 GB of memory, a graphics card
  with Vulkan 1.3.
- 21 GB of free space for an .iso; 2 to 3 GB if your copy is a folder, which is then played from where it is: keep it
  there.

Playing
- Settings: "My Game Configuration" (Start menu, or beside the game), before you start the game. While it
  runs, nothing is saved there. In the game: OPTIONS, PC SETTINGS.
- No picture, or a wrong one, after a change? Close the game, start the Configuration, RESTORE DEFAULTS, SAVE.
- Keys: W A S D walk, the mouse looks, left button fires, right button zooms (while you hold it; if you
  played 1.0.0 or 1.0.1: press on, press off, see PC SETTINGS, CONTROLS, Zoom), E use or strike, R
  reload, G grenade, Space jump, Ctrl crouch, Q or the wheel choose a weapon, Esc pause. All can be changed. Controllers
  work by themselves; what you used last leads, and the game shows its buttons.
- Controllers: R2 fires, L2 aims as long as you hold it, R3 strikes, L3 crouches (press again to stand up), R1 chooses a
  weapon, L1 second fire, triangle uses, circle throws a grenade. PC SETTINGS, CONTROLS, "Button layout: Original" brings
  the buttons of the PS3 back; "Modern 2" has crouch on circle, second fire on R1 and grenades on L1. Who had version 1.0.1 or older keeps the old buttons until they choose "Modern" there.
- F3 opens the photo mode while you play: the game stands still, the camera is free. Pictures go into your folder Pictures,
  "My Game".
- F2 shows the frame rate: first as one small line in the game's own letters
  (Counter), then with more; the row "Performance overlay" sets the same.
  Alt+Enter changes between whole screen and window.
- To the desktop: OPTIONS, EXIT TO DESKTOP; while playing: pause, OPTIONS, PC SETTINGS, EXIT TO DESKTOP.

Good to know
- A new version: start the new download. It finds the installed one and brings it up to date. Saved games and settings
  stay. Close the game first.
- Keep your .iso or your game folder: Repair needs it. Downloads (.7z, PS3UPDAT.PUP) may be deleted. Never delete an RPCS3
  folder that you use: the saved games of all your games are in it.
- Something is damaged? The game says so and offers Repair. The setup again: hold Shift while the game starts.
- To remove it: delete its folder (normally %LOCALAPPDATA%\Programs\My Game) and the shortcuts.
  Your saved games are in recompdata\user there. There are no registry entries.
- Back to an earlier checkpoint: PC SETTINGS, CHECKPOINTS. The game starts again, and "Continue game" goes on there.
- Copies of your saved games are in recompdata\user\older saves. To go back: close the game and copy the folders of the time you
  want into recompdata\user.
- Saved games in RPCS3, or in the folder of an earlier test version, are offered at the first start; they are copied.
- Once at each start the game asks its page on GitHub whether there is a new version (PC SETTINGS, SYSTEM, "Notify me of
  updates" turns it off). All else goes online only when you press a button that says so. Nothing about you is sent; as with
  every page, GitHub sees your internet address.
- A fault? Never pass on anything from the folder recompdata itself: it contains the game.

For those who like the command line
- --prepare --folder "D:\Games\Resistance" does all of it without a window. --game, --decrypt and --system name single
  things, --data the place for what is made, --download gets RPCS3 and the system software if they are missing. --repair looks at all files.
  A folder with decrypted files (EBOOT.elf, game.elf, libsre.prx) can take the place of RPCS3.
- With an empty file portable.txt beside the program it installs right where it is.

Licences: bin\licenses\READ-ME-FIRST.txt. This is a fan project. It has nothing to do with Sony or Insomniac Games and is
not approved by them. "My Game" and "PlayStation" are trademarks of Sony Interactive Entertainment.
