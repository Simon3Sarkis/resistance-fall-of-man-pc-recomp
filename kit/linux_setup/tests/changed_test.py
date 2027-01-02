"""changed_test.py      a copy whose archive has another length than on the disc: taken if the archive is whole by its own table (a translation), refused if it was cut off, is no archive or has a wrong table"""
import struct, sys, tempfile, types, zlib
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'engine')); import ps3
N = 'PS3_GAME/USRDIR/game.psarc'; wrong = n = 0
def archive(files, block=65536, packed=True):
    head = 32 + 30 * len(files); sizes, body, rows, k = [], b'', [], 0
    count = sum(-(-len(f) // block) for f in files); toc = head + 2 * count
    for f in files:
        at = toc + len(body); first = len(sizes)
        for i in range(0, len(f), block):
            p = f[i:i + block]; z = zlib.compress(p) if packed else p; z = z if len(z) < len(p) else p; sizes.append(len(z) % 65536 if len(z) < block else 0); body += z
        rows.append(bytes(16) + struct.pack('>I', first) + len(f).to_bytes(5, 'big') + at.to_bytes(5, 'big'))
    return b'PSAR' + struct.pack('>I4s5I', 0x10004, b'zlib', toc, 30, len(files), block, 0) + b''.join(rows) + b''.join(struct.pack('>H', s) for s in sizes) + body
def one(what, b, size, lacks, changed):
    global wrong, n
    with tempfile.TemporaryDirectory() as t:
        p = Path(t) / N; p.parent.mkdir(parents=True)
        if b is not None: p.write_bytes(b)
        g = types.SimpleNamespace(DISC_FORMS=((((N, size),), ((N + '.66600', size),)),)); d = ps3.Folder(Path(t)); r = bool(ps3.lacking(d, g)), ps3.changed(d, g); n += 1
        if r != (lacks, changed): wrong += 1; print('WRONG', what, r)
F = [b'a' * 200000, bytes(range(256)) * 300, b'', b'text']; a = archive(F); raw = archive(F, packed=False)
one('as on the disc', a, len(a), False, False); one('another length, whole', a, 5, False, True); one('the same, not packed', raw, 5, False, True); one('cut off', a[:-1], 5, True, False); one('something behind it', a + b'x', 5, True, False)
one('cut in its table', a[:100], 5, True, False); one('no archive', b'x' * 5000, 5, True, False); one('empty', b'', 5, True, False); one('not there', None, 5, True, False)
bad = bytearray(a); bad[12:16] = b'\xff' * 4; one('a table of 4 GB', bytes(bad), 5, True, False); bad = bytearray(a); bad[32 + 16:32 + 20] = b'\xff' * 4; one('blocks that are not there', bytes(bad), 5, True, False); bad = bytearray(a); bad[24:28] = bytes(4); one('blocks of 0 bytes', bytes(bad), 5, True, False)
many = bytearray(archive([b'a' * 65536 * 50, b'x', b'x']))
for i in (1, 2): many[32 + 30 * i + 16:32 + 30 * i + 25] = bytes(4) + (65536 * 50).to_bytes(5, 'big')
one('the same blocks for every file', bytes(many), 5, True, False)
print(f'{n} checked, {wrong} wrong'); sys.exit(wrong != 0)
