"""Aiming by turning the controller (runtime/src/input_gyro.h) with made-up hands: python tests/small/gyro_test.py [--mutate]      some seconds; --mutate plants mistakes, every one has to be noticed"""
import subprocess, sys, tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
H = Path(__file__).resolve().parent; K = H.parents[1]; sys.path.insert(0, str(K / 'tools')); import where
MUTANTS = [('EVEN = 1.2f', 'EVEN = 9.f'), ('if (busy) { count = 0; still = 0; return false; }', ''), ('still < 5 &&', 'still < 1 &&'), ('most > MOST ||', 'true ||'), ('known && away <= NEAR_ && asked != WAITS ? .5f : 1', '0'), ('still = 5; asked = WAITS; waited = 0;', ''), ('> PATIENCE', '> 1e9'), ('if (!by_itself && asked != WAITS)', 'if (false)'), ('if (asked == WAITS) asked = DONE;', ''), ('late[i] -= now;', ''), ('part * (1 - soft)', 'part'), ('std::clamp((SMOOTH_MOST', '1 + 0 * std::clamp((SMOOTH_MOST'), ('if (step > NEAR_) still -= began;', ''), ('g[i] - rest.fault[i]', 'g[i]'), ('std::min(std::fabs(world) * 1.41f, std::hypot(t[1], t[2]))', 'std::fabs(t[1])'), ('if (w.space == GyroSpace::ROLL) yaw = t[2];', 'if (false) ;'),
    ('yaw = t[0] * up[0] + t[1] * up[1] + t[2] * up[2];', 'yaw = t[1] * up[1] + t[2] * up[2];'), ('? fast / w.steady : 1', '? 1 : 1'), ('fast < w.steady', 'true'), ('w.speed * w.up', 'w.speed'), ('if (!counts) { late[0] = late[1] = 0; return; }', ''), ('right = down = 0; }', '}'), ('dt = std::min(dt, .1);', ''), ('if (!(dt > 0)) return;', ''), ('(w.flip_x ? -1 : 1)', '1')]
def build(d, text=None):
    if text: (d / 'input_gyro.h').write_text(text, 'utf8')
    r = subprocess.run([str(where.CLANG_CL), '-nologo', '-std:c++20', '-O2', '-EHsc', '-w', f'-I{d}', f'-I{K / "runtime/src"}', f'-I{K / "runtime/include"}', f'-I{K / "third_party"}', str(H / 'gyro_test.cpp'), f'-Fo{d / "t.obj"}', f'-Fe{d / "t.exe"}'], capture_output=True, text=True, errors='replace')
    if r.returncode: sys.exit((r.stdout + r.stderr)[:2000])
    r = subprocess.run([str(d / 't.exe')], capture_output=True, text=True, timeout=60); return r.returncode, r.stdout
with tempfile.TemporaryDirectory() as t:
    t = Path(t); (t / 'real').mkdir(); code, said = build(t / 'real'); print(said, end='')
    if '--mutate' in sys.argv and not code:
        good = (K / 'runtime/src/input_gyro.h').read_text('utf8')
        def one(i):
            a, b = MUTANTS[i]; assert good.count(a) == 1, a; d = t / str(i); d.mkdir(); c, _ = build(d, good.replace(a, b)); return None if c else f'NOT NOTICED: {a}  ->  {b}'
        with ThreadPoolExecutor(4) as p: missed = [x for x in p.map(one, range(len(MUTANTS))) if x]
        print('\n'.join(missed) or f'all {len(MUTANTS)} planted mistakes noticed'); code = len(missed) > 0
sys.exit(code)
