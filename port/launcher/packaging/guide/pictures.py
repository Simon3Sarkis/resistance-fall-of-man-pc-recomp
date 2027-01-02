# The pictures of the setup window and of folders in the guide, for make_pictures.py and explorer_pictures.py. W: the work folder, comes from there. The files that are found: real ones of the person the port is for, linked, never copied out (REAL), or made up; shown are neutral folders
import os, re, shutil, subprocess
from pathlib import Path
import made_up as m
TITLE = 'My Game'; EXE = TITLE + '.exe'; ID = 'BCES00001'; GAME = 'My Game'
PORT = Path('F:/ports/Resistance/1 Fall of Man/port'); REAL = Path('F:/port-work/setup'); VERSION = re.search(r'(?m)^version = ([\d.]+)', (PORT / 'game.txt').read_text('utf8'))[1]; NAME = f'{TITLE} test {VERSION[4:]}' if VERSION.startswith('0.0.') else f'{TITLE.replace(" ", "-")}-v{VERSION}-Windows-x64'
m.SOME = {'PS3_GAME/USRDIR/EBOOT.BIN': 9602456, 'PS3_GAME/USRDIR/game.self': 8625856, **{f'PS3_GAME/USRDIR/game.psarc.6660{i}': 1 << 30 if i < 6 else 125205929 for i in range(7)}}; m.SOME.update({n: int(b) for b, n in (x.split(' ', 1) for x in (PORT / 'lists/disc_names.txt').read_text('utf8').splitlines() if x) if n not in ('PS3_DISC.SFB', 'PS3_GAME/PARAM.SFO', 'PS3_GAME/ICON0.PNG')})      # every file as long as the real one: the setup compares them
PACKS = Path('F:/ports/the second game - Fall of Man - Map Pack 2 (Europe) (DLC)')      # the person the port is for's own, only looked at
def link(a, b): b.parent.mkdir(parents=True, exist_ok=True); b.exists() or os.link(a, b)
def iso(d): m.image(d / f'{TITLE}.iso', GAME, ID, films=0)      # made up, as large as a real one
def copy(d): shutil.copytree(REAL / 'fakecopy/PS3_GAME', d / TITLE / 'PS3_GAME', copy_function=os.link, dirs_exist_ok=True); link(REAL / 'fakecopy/PS3_DISC.SFB', d / TITLE / 'PS3_DISC.SFB')
def all_there(d): iso(d); m.archive7(d / m.RPCS3_7Z); m.system(d / 'PS3UPDAT.PUP')
def missing(d): iso(d)
def encrypted(d): m.image(d / f'{TITLE}.iso', GAME, ID, encrypted=True, films=0); m.archive7(d / m.RPCS3_7Z); m.system(d / 'PS3UPDAT.PUP')
def real_one(d): copy(d); shutil.copytree(REAL / 'iso/My game/RPCS3', d / 'RPCS3', dirs_exist_ok=True); link(REAL / 'iso/My game/PS3UPDAT.PUP', d / 'PS3UPDAT.PUP')
def own_copy(): c = W / 'one/copy'; c.exists() or (copy(c), m.rpcs3(c / 'RPCS3')); return c
def older():                                                          # an installed earlier version, as its shortcut shows it
    at, s, c = W / 'installed', W / 'shortcuts/Desktop', own_copy(); u = at / 'recompdata/user'; u.mkdir(parents=True, exist_ok=True); s.mkdir(parents=True, exist_ok=True)
    if not (at / EXE).exists(): (at / EXE).write_bytes(b'MZ')
    (u / 'setup.ini').write_text(f'[setup]\ndisc = {(c / TITLE).as_posix()}\ndecrypt = {(c / "RPCS3/rpcs3.exe").as_posix()}\ninstalled = 1.0.6\n', 'utf8')
    subprocess.run(['powershell', '-NoProfile', '-Command', f'$s = (New-Object -ComObject WScript.Shell).CreateShortcut("{s / (TITLE + ".lnk")}"); $s.TargetPath = "{at / EXE}"; $s.Save()'], check=True); return ''
def damaged(home):                                                    # an installation whose copy of the game has lost a file
    shutil.copytree(REAL / 'in9/recompdata', home / 'recompdata', copy_function=os.link, ignore=shutil.ignore_patterns('user', 'logs', 'reports')); c = W / 'one/damaged'; c.exists() or copy(c); (c / TITLE / 'PS3_GAME/USRDIR/EBOOT.BIN').unlink(missing_ok=True); u = home / 'recompdata/user'; u.mkdir(parents=True)
    t = (REAL / 'in9/recompdata/user/setup.ini').read_text('utf8'); (u / 'setup.ini').write_text(re.sub(r'(?m)^(disc|disc_from) = .*$', lambda k: f'{k[1]} = {(c / TITLE).as_posix()}', t), 'utf8')
SNAP = 'snap guide; close'
PICTURES = {
    'dialog_repair': dict(exe=EXE, message=True, fill=damaged),
    'setup_all': dict(exe=EXE, fill=all_there, script=SNAP), 'setup_missing': dict(exe=EXE, fill=missing, script=SNAP), 'setup_encrypted': dict(exe=EXE, fill=encrypted, script=SNAP),
    'setup_packs': dict(exe=EXE, fill=all_there, script=f'slot 4 {PACKS.as_posix()}; ' + SNAP, **{'as': [(PACKS, 'C:\\Games\\My game\\Map packs')]}),
    'setup_options': dict(exe=EXE, fill=all_there, script='press options; ' + SNAP), 'setup_update': dict(exe=EXE, fill=lambda d: d.mkdir(parents=True), at=older, shortcuts=W / 'shortcuts', script=SNAP, **{'as': [(W / 'one/copy', 'C:\\Games\\My game')]}),
    'setup_progress': dict(exe=EXE, real=True, script='press install', take='progress', env=dict(TMX_JOBS='14'), line=['--snap-at', '80', '--no-shaders'], at=W / 'installed_real', **{'as': [(W / 'installed_real', 'C:\\Users\\You\\AppData\\Local\\Programs\\' + TITLE)]}),
}
# Folders as Windows shows them
def zipped(d):                                                        # the download: a real zip file with the names that are in it
    import zipfile; d.mkdir(parents=True); z = zipfile.ZipFile(d / f'{NAME}.zip', 'w'); [z.writestr(f'{NAME}/{n}', b'x') for n in ('bin/VERSION', f'{TITLE} - Guide.pdf', f'{TITLE} Configuration.exe', EXE, 'README.txt', 'recomplauncher.json')]; z.writestr(f'{NAME}/bin/tools', os.urandom(1 << 20) * 86); z.close()
def unpacked(d):
    d.mkdir(parents=True); (d / 'bin').mkdir()
    for n in (EXE, f'{TITLE} Configuration.exe', 'README.txt', 'recomplauncher.json'): shutil.copy2(max(REAL.glob('rel*/README.txt'), key=lambda x: x.stat().st_mtime).parent / n, d)      # the newest release laid out
    p = PORT / f'launcher/packaging/{TITLE} - Guide.pdf'; shutil.copy2(p, d) if p.exists() else m.put(d / p.name, b'%PDF-1.4', 5_000_000)
def one_folder(d): iso(d); m.archive7(d / m.RPCS3_7Z); m.system(d / 'PS3UPDAT.PUP'); (d / NAME).mkdir()
def one_folder_dirs(d): [(d / n).mkdir(parents=True) for n in (NAME, 'RPCS3', TITLE)]; m.system(d / 'PS3UPDAT.PUP')
SHOWN = W / f'shown {VERSION}'
FOLDERS = {
    'folder_zip': dict(folder=SHOWN / '1/My game', fill=zipped, size=(1120, 480), more=f'--menu "{NAME}.zip"'), 'folder_extract': dict(folder=SHOWN / '1/My game', fill=zipped, size=(1120, 560), more=f'--do extract "{NAME}.zip" "C:\\Games\\My game\\{NAME}"', only=True),
    'folder_unpacked': dict(folder=SHOWN / f'2/{NAME}', fill=unpacked, size=(760, 300), more='--no-types'), 'folder_all': dict(folder=SHOWN / '3/My game', fill=one_folder, size=(760, 250)), 'folder_dirs': dict(folder=SHOWN / '4/My game', fill=one_folder_dirs, size=(760, 250)),
}
