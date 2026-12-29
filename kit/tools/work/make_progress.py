"""Draws the person the port is for's progress picture:  python make_progress.py [state.json]
state.json holds only what has been shown: each row says how many of the five stages are DONE, whether the next one is under way, one plain sentence, and a time (an estimate).
Writes latest.png and a copy named by date and time beside this script. No percentages: a stage is done when there is a test, a number or a picture for it. Uses Microsoft Edge without a window."""
import html, json, subprocess, sys, tempfile, time
from pathlib import Path
H = Path(__file__).resolve().parent; S = json.loads(Path(sys.argv[1] if len(sys.argv) > 1 else H / 'state.json').read_text('utf8')); E = html.escape; N = len(S['stages'])
EDGE = next(p for p in (Path(r'C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe'), Path(r'C:\Program Files\Microsoft\Edge\Application\msedge.exe')) if p.exists())
def dot(i, r): k = 'done' if i < r['done'] else 'now' if i == r['done'] and r['now'] else 'open'; return f'<td class="s"><span class="{k}">{"&#10003;" if k == "done" else ""}</span></td>'
out = []; high = 165
for g in S['groups']:
    out.append(f'<h2>{E(g["name"])}<em>{E(g["eta"])}</em></h2>'); high += 64
    if 'steps' in g: out.append('<div class="steps">' + ''.join(f'<div><b>{E(s["eta"])}</b>{E(s["name"])}</div>' for s in g['steps']) + '</div>'); high += 112; continue
    out.append('<table><tr><th></th>' + ''.join(f'<th class="s">{E(x)}</th>' for x in S['stages']) + '<th class="e">When</th></tr>' + ''.join(f'<tr><td class="n"><b>{E(r["name"])}</b><i>{E(r["note"])}</i></td>' + ''.join(dot(i, r) for i in range(N)) + f'<td class="e">{E(r["eta"])}</td></tr>' for r in g['rows']) + '</table>'); high += 36 + 68 * len(g['rows'])
page = '''<!doctype html><meta charset="utf-8"><style>
body{margin:0;padding:40px 48px;background:#fff;color:#1a1a1a;font:17px "Segoe UI",sans-serif;width:1504px}h1{font-size:34px;font-weight:600;margin:0}p{margin:6px 0 0;color:#595959}
h2{font-size:22px;font-weight:600;margin:28px 0 6px;display:flex;justify-content:space-between}h2 em{font-style:normal;color:#1f5fae}
table{border-collapse:collapse;width:100%}th{font-weight:400;font-size:14px;color:#595959;padding:4px 0;text-align:left}td{border-top:1px solid #e3e3e3;padding:9px 0;vertical-align:middle;height:49px}
.s{width:112px;text-align:center}.e{width:190px;text-align:right;font-weight:600}th.e{font-weight:400}.n b{display:block;font-weight:600;font-size:18px}.n i{font-style:normal;font-size:15px;color:#595959}
span{display:inline-block;width:26px;height:26px;border-radius:50%;line-height:26px;font-size:16px;box-sizing:border-box;vertical-align:middle}.done{background:#257de0;color:#fff}.now{border:3px solid #257de0;background:linear-gradient(90deg,#257de0 50%,#fff 50%)}.open{border:2px solid #c2c2c2}
.key{display:flex;gap:28px;margin-top:14px;font-size:15px;color:#595959}.key span{margin-right:8px;text-align:center}.steps{display:grid;grid-template-columns:repeat(4,1fr);gap:14px;margin-top:8px}.steps div{border-left:4px solid #257de0;padding:4px 0 4px 14px;height:70px}.steps b{display:block;font-size:19px}
</style>''' + f'<h1>{E(S["title"])}</h1><p>{E(S["time"])}. All times are estimates.</p><div class="key"><div><span class="done">&#10003;</span>shown by a test, a number or a picture</div><div><span class="now"></span>under way</div><div><span class="open"></span>not begun</div></div>' + ''.join(out)
f = Path(tempfile.mkdtemp()) / 'page.html'; f.write_text(page, 'utf8'); to = H / f'progress_{time.strftime("%Y-%m-%d_%H%M")}.png'
subprocess.run([str(EDGE), '--headless=new', '--disable-gpu', '--hide-scrollbars', '--mute-audio', f'--user-data-dir={f.parent / "edge"}', f'--window-size=1600,{high}', f'--screenshot={to}', f.as_uri()], capture_output=True, timeout=50)
(H / 'latest.png').write_bytes(to.read_bytes()); print(to, to.stat().st_size, 'bytes')
