"""Fails when the README or the website promises a smaller download than the build delivers.

    python3 test/claims.py build/dexmite.exe build/dexmite.wasm
"""
import os
import pathlib
import re
import sys

root = pathlib.Path(__file__).resolve().parent.parent
exe, wasm = (round(os.path.getsize(p) / 1024) for p in sys.argv[1:3])
CLAIMS = [
    ('README.md', r'Android apps in (\d+) KB', exe),
    ('README.md', r'nothing to install \| (\d+) KB', exe),
    ('README.md', r'WebAssembly build \| (\d+) KB', wasm),
    ('README.id.md', r'dalam (\d+) KB', exe),
    ('site/index.html', r'<h1>[^<]*?(\d+) KB', exe),
]
bad = 0
for name, pattern, actual in CLAIMS:
    found = re.search(pattern, (root / name).read_text(encoding='utf-8'))
    said = int(found.group(1)) if found else 0
    ok = actual <= said <= actual * 1.05
    bad += not ok
    print(f"{'ok   ' if ok else 'FAIL '} {name} says {said} KB, the build is {actual} KB")
sys.exit(bool(bad))
