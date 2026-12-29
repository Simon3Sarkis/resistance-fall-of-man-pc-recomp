"""python game_pictures.py   the pictures of the game for the guide, out of the shots of the test runs (work/resistance1/runs; made with facts/gshot.sh and spot_ins.sh, see GO_ON_HERE.md). The menu is dark on paper, so its pages are made brighter here"""
import glob
from pathlib import Path
from PIL import Image, ImageEnhance
R = 'F:/port-work/runs/'; OUT = Path(__file__).resolve().parent / 'pictures'
FROM = {'game_main': ('gs1/shot_008.6*', 0, 1.7), 'game_options': ('gs1/shot_012.6*', 0, 1.7), 'game_changed': ('gs1/shot_020.5*', 0, 1.7), 'game_question': ('gs1/shot_033*', 0, 1.7), 'game_graphics': ('gs5/shot_020.5*', 0, 1.7), 'game_controls': ('ge29060658/shot_034*', 0, 1.7),
        'game_licence': ('die1/shot_026.8*', 0, 1.7), 'game_first': ('first2/shot_047*', 0, 1.7), 'game_play_york': ('gs4/shot_036*', 0, 1), 'game_photo_play_': ('ph13/shot_044.8*', 0, 1)}
for name, (at, n, light) in FROM.items():
    i = Image.open(sorted(glob.glob(R + at + '.png'))[n]).convert('RGB'); i.thumbnail((1600, 900), Image.LANCZOS); ImageEnhance.Brightness(i).enhance(light).save(OUT / f'{name}.png', optimize=True); print(name)
