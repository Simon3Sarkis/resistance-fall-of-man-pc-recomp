"""python tests/checkpoints/run.py    builds and runs the test of the list of checkpoints, in a folder of its own that is cleared before"""
import shutil, subprocess, sys, tempfile
from pathlib import Path
K = Path(__file__).resolve().parents[2]; sys.path.insert(0, str(K / 'tools')); import where
T = Path(tempfile.mkdtemp(prefix='tmx_checkpoints_')); exe = T / 'test.exe'
try:
    r = subprocess.run(f'"{where.VCVARS}" >nul && "{where.CLANG_CL}" -nologo -std:c++20 -O1 -EHsc -D_CRT_SECURE_NO_WARNINGS -I"{K}/runtime/src" -I"{K}/runtime/include" "{Path(__file__).with_name("checkpoints_test.cpp")}" -Fe"{exe}" -Fo"{T}/t.obj"', shell=True, capture_output=True, text=True)
    if r.returncode: sys.exit((r.stdout + r.stderr)[-3000:])
    sys.exit(subprocess.call([str(exe), str(T / 'room')]))
finally: shutil.rmtree(T, ignore_errors=True)
