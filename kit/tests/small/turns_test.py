"""The clock of the screen (runtime/src/turns.h) without a screen: python tests/small/turns_test.py [--mutate]      some seconds; --mutate plants mistakes, every one has to be noticed"""
import subprocess, sys, tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
H = Path(__file__).resolve().parent; K = H.parents[1]; sys.path.insert(0, str(K / 'tools')); import where
MUTANTS = [('agreed >= 2', 'agreed >= 1'), ('off[n / 4]', 'off[n - 1]'), ('++wrong >= kBad', '++wrong >= 1'), ('std::abs(middle / set - 1) > .03) return bad();', 'std::abs(middle / set - 1) > 1.5) return bad();'), ('if (turns > 0) now.step = (now.at - from) / turns;', ''), ('return bad();\n        if (agreed', 'return forget();\n        if (agreed'),
    ('+ after + 2 * s.step; seen = 0;', '+ after; seen = 0;'), ('if (t - due >= step) due = s.turn_before(t - after) + after;', ''), ('held_back > s.step * kHeld ? held + 1 : 0', '0'), ('const double step = s.step * each', 'const double step = s.step * 1'), ('kAfter = .1', 'kAfter = .9'), ('due += s.step; held', 'held'), ('more >= kMore', 'false')]
def build(d, text=None):
    if text: (d / 'turns.h').write_text(text, 'utf8')
    r = subprocess.run([str(where.CLANG_CL), '-nologo', '-std:c++20', '-O2', '-EHsc', '-w', f'-I{d}', f'-I{K / "runtime/src"}', f'-I{K / "runtime/include"}', f'-I{K / "third_party"}', str(H / 'turns_test.cpp'), f'-Fo{d / "t.obj"}', f'-Fe{d / "t.exe"}'], capture_output=True, text=True, errors='replace')
    if r.returncode: sys.exit((r.stdout + r.stderr)[:2000])
    r = subprocess.run([str(d / 't.exe')], capture_output=True, text=True, timeout=60); return r.returncode, r.stdout
with tempfile.TemporaryDirectory() as t:
    t = Path(t); (t / 'real').mkdir(); code, said = build(t / 'real'); print(said, end='')
    if '--mutate' in sys.argv and not code:
        good = (K / 'runtime/src/turns.h').read_text('utf8')
        def one(i):
            a, b = MUTANTS[i]; assert good.count(a) == 1, a; d = t / str(i); d.mkdir(); c, _ = build(d, good.replace(a, b)); return None if c else f'NOT NOTICED: {a}  ->  {b}'
        with ThreadPoolExecutor(4) as p: missed = [x for x in p.map(one, range(len(MUTANTS))) if x]
        print('\n'.join(missed) or f'all {len(MUTANTS)} planted mistakes noticed'); code = len(missed) > 0
sys.exit(code)
