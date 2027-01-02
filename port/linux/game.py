"""My Game (2006) for the general Linux setup (kit: linux_setup). Everything that is this game and no other: what the player's files have to look like, and the steps from them to the game's own code. The steps are those of build/made/prepare.txt (Windows)."""
from words import _
TITLE, PROGRAM, FOLDER, TITLE_ID, VERSION = 'My Game', 'resistance-fall-of-man', 'ResistanceFallOfMan', 'BCES00001', '1.0.7'; SAME_DISCS = ('BCUS98107',)      # the USA disc: the same two programs
PAGE = 'Simon3Sarkis/resistance-fall-of-man-pc-recomp'                 # the public page with the releases: "Check for updates" looks there
CODE = 'tmx_code.so'                                                   # the player's half: the game's own two programs, translated and compiled here
EDITION = 'My Game, European edition (BCES00001)'; SOUNDS_LIKE = ('resistancefallofman',)
SAMPLE = (('PS3_GAME/USRDIR/EBOOT.BIN', 9602456), ('PS3_GAME/USRDIR/game.self', 8625856))      # always there; the first one is the program and begins with SCE
DISC_FILES, DISC_BYTES = 593, 18_560_000_000                           # of a whole copy, without PS3_UPDATE; six more when game.psarc is in pieces for a FAT drive
from pathlib import Path as _P
_L = next((p for p in (_P(__file__).with_name('disc_names.txt'), _P(__file__).resolve().parents[1] / 'lists/disc_names.txt') if p.is_file()), None)
DISC_NAMES = [(int(l.split(' ', 1)[0]), l.split(' ', 1)[1]) for l in _L.read_text('utf8').splitlines() if l]      # every file with its length: some copies have other names for them. Without the 60 files that only fill the disc (auto_generated_padding): copying programs may leave them out
DISC_NEEDED = tuple(n for _b, n in DISC_NAMES if '/USRDIR/' in n or n.endswith('/PARAM.SFO'))
_A = 'PS3_GAME/USRDIR/game.psarc'; DISC_FORMS = ((((_A, 6567656873),), tuple((f'{_A}.6660{i}', 1 << 30 if i < 6 else 125205929) for i in range(7))),)      # the largest file: whole as on the disc, or in seven pieces for a FAT drive
SYSTEMS, SYSTEMS_TEXT = ('4.92', '4.93'), '4.92 / 4.93'
UPDATE = None; UPDATE_SAMPLE = (); PACKAGES = ()                       # the disc's own version is the one this port is made for
PARCELS = dict(
    rpcs3=[dict(what='RPCS3', source='github.com/RPCS3', url='https://github.com/RPCS3/rpcs3-binaries-linux/releases/download/build-127867be7ace3eb40b2bdc0ac0b2e75bfedce18b/rpcs3-v0.0.44-20783-127867be_linux64.AppImage', file='rpcs3-v0.0.44-20783-127867be_linux64.AppImage', bytes=84066152, sha256='4f06dfa1f02b917ae09d19a48ac579365557a4ceb43eb1918f6bb71f6b9d8f89')],
    system=[dict(what='PS3 system software 4.93', source='playstation.net', url='http://dus01.ps3.update.playstation.net/update/ps3/image/us/2026_0318_a2b60b6ac1d2e49e230144345616927c/PS3UPDAT.PUP', file='PS3UPDAT.PUP', bytes=206197916, sha256='158471fd834f8ea8036136b6aab43cd86c7ba73d79ca30e0af3c0fe0001cf365')], update=[])
def WHAT_TO_BRING(): return _('It is the European edition, BCES00001, or the USA edition, BCUS98107: a decrypted disc image (.iso), or a folder with PS3_GAME in it.')
def UPDATE_HELP(): return ''
# What the player may bring besides, all of it theirs: the two map packs, their licence files and the updated menus' program that can play them (game.txt, [extra]). As a version of its own: only that program and its lists are others
PACKS = '1.00 with the map packs'
EXTRA = dict(version=PACKS, title=lambda: _('Map packs'), about=lambda: _('The map packs (.pkg) and their licence files (.rap). They may lie in the same folder as the rest.'), kept='EBOOT.elf', program_optional=True, bytes=10217944, sha1='13abaeb695ea6ba5562648102abb4d0d6151114a', packages={'EP9000-BCES00001_00-RFOMMAPPACK00001': 'Map Pack 1', 'EP9000-BCES00001_00-RFOMMAPPACK00002': 'Map Pack 2'})
EBOOT = {'1.00': 'a33494999e0bc60296bb7ab159d4da420f4e25e5', PACKS: EXTRA['sha1']}; CHANGES = {'1.00': 'patches_menu.txt', PACKS: 'patches_extra.txt'}
_F = lambda n: next((p.read_text('utf8') for p in (_P(__file__).with_name(n), _P(__file__).resolve().parents[1] / 'lists' / n) if p.is_file()), None)
FRAMES = {a: t for a, t in ((EBOOT['1.00'], _F('EBOOT.frame')), ('45cca7e7ec8e3cec0b9bccc1d204f3cf7159b468', _F('game.frame'))) if t}      # the tables of both programs, numbers only: a copy that is unlocked already is known by them
def version_of(update): return '1.00'
def encrypted(version):                                                # from, the name for RPCS3, the name it gives, where to, SHA-1 of the right one, kind
    return [(('extra', 'EBOOT.elf'), '', '', 'exe/game/EBOOT.elf', EBOOT[version], 'data') if version == PACKS else (('disc', 'PS3_GAME/USRDIR/EBOOT.BIN'), 'EBOOT.BIN', 'EBOOT.elf', 'exe/game/EBOOT.elf', EBOOT[version], 'program'),
            (('disc', 'PS3_GAME/USRDIR/game.self'), 'game.self', 'game.elf', 'exe/game/game.elf', '45cca7e7ec8e3cec0b9bccc1d204f3cf7159b468', 'program'),
            (('system', 'sys/external/libsre.sprx'), 'libsre.sprx', 'libsre.prx', 'exe/system/libsre.prx', 'c2f5d2dbf1c58eadcc3367dc34b28f80c4251a67', 'library')]
# ---- translating: rounds of commands; those of one round may run at the same time. {ppu}, {py}. All paths from the working folder. The lists of the game lie beside the translators
def rounds(version):
    py = ['{py}', '-I', '-B', '-X', 'utf8']; L = 'tools/ppu/'; menu = 'extra' if version == PACKS else 'menu'; repairs = 'repairs_extra.txt' if version == PACKS else 'repairs.txt'; natives = 'natives_extra.txt' if version == PACKS else 'natives.txt'
    return [[[*py, 'tools/ppu/link_prx.py', 'exe/system/libsre.prx', '0x02000000', 'exe/system/libsre.elf']],
            [[*py, 'tools/scan/spu_library.py', 'exe/system/spu', 'libsre=2000000'], [*py, 'tools/scan/spu_programs.py', 'exe/game/EBOOT.elf', 'exe/game/spu_menu'], [*py, 'tools/scan/spu_programs.py', 'exe/game/game.elf', 'exe/game/spu_campaign']],
            [['{ppu}', 'exe/game/EBOOT.elf', 'generated/menu', '--hooks', L + f'hooks_{menu}.txt', '--patches', L + f'patches_{menu}.txt', '--careful-waits'],
             ['{ppu}', 'exe/game/game.elf', 'generated/campaign', '--program', 'program_campaign', '--hooks', L + 'hooks_campaign.txt', '--patches', L + 'patches_campaign.txt', '--careful-waits'],
             ['{ppu}', '--module', 'libsre', '1000', 'exe/system/libsre.elf', 'generated/libsre', '--careful-waits'],
             [*py, 'tools/spu/translate.py', '--sizes', 'tools/spu/sizes.json', '--natives', f'tools/spu/{natives}', '--repairs', f'tools/spu/{repairs}', '--programs', '2', 'exe/game/spu_menu', 'exe/game/spu_campaign', 'exe/system/spu', 'generated/spu']]]
# ---- compiling. Never -ffreestanding: then every memcpy of 4 or 8 bytes in the translated code becomes a call
FLAGS = '--target=x86_64-unknown-linux-gnu -std=c++20 -O2 -fPIC -fvisibility=hidden -nostdinc -fms-extensions -fno-strict-aliasing -Xclang -fms-volatile -ffp-contract=off -march=haswell -mtune=znver2 -fno-math-errno -fno-omit-frame-pointer -fno-exceptions -fno-rtti -fno-stack-protector -fno-threadsafe-statics -w -DTMX_MODULE'.split()
GROUPS = (('menu', 'generated/menu/*.cpp', []), ('campaign', 'generated/campaign/*.cpp', []), ('libsre', 'generated/libsre/*.cpp', ['-frounding-math']), ('spu', 'generated/spu/*.cpp', ['-DTMX_SPU_ONLY_NARROW', '-frounding-math']), ('split', 'code/module.cpp', ['-frounding-math', '-DTMX_SPU_ONLY_NARROW']))
INCLUDES = ('code/linux', '{clang}', 'include', 'code')                # in this order; {clang}: the compiler's own
LINK = '-shared -Bsymbolic --gc-sections --no-undefined -z now -z relro --build-id=sha1 -soname tmx_code.so --strip-all'.split()
def PROFILE(version): return 'profile.profdata'                        # how often which piece of code runs, for a faster result
LEAST_FILES, LEAST_BYTES, MARK = 600, 20_000_000, b'tmx_game_code\0'
KEEP = ('exe',)                                                        # of the working folder, into data/ of the installation
CLASSIC = dict(button_layout='original', zoom_button='toggle', crouch_button='hold')      # what the setup writes down when the player wants the console's controls
SAVE = None                                                            # saves of RPCS3 are not brought over yet
# ---- how long the parts take on a Steam Deck, in seconds: for the bar and the time left
SECONDS = dict(rpcs3=8, update=0, decrypt=2, translate=45, compile=700, disc=80, finish=5, shaders=15)
WORK_ROOM = 2_600_000_000                                              # bytes that the work needs beside the game's files
