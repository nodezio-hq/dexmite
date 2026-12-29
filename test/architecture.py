"""Fails when code skips a layer. docs/ARCHITECTURE.md explains the layers.

Apps use Android and Java. The Android classes use each other in one direction
and reach the C engine only through dexmite.Host.
"""
import pathlib
import re
import sys

root = pathlib.Path(__file__).resolve().parent.parent
HOST = 'dexmite.Host'
RULES = {  # layer: what it may use, besides java.* and itself
    'java': [],
    'android.os': [],
    'android.util': [],
    'android.content': [],
    'android.graphics': [HOST],
    'android.view': ['android.content', 'android.graphics', 'android.os', HOST],
    'android.widget': ['android.content', 'android.graphics', 'android.os', 'android.view', HOST],
    'android.app': ['android.content', 'android.os', 'android.view', HOST],
    'dexmite': ['android.app', 'android.graphics', 'android.os', 'android.view', 'android.widget'],
}
problems, declared = [], set()


def strip(code):
    return re.sub(r'//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\])*"', '', code, flags=re.S)


def within(name, prefix):
    return name == prefix or name.startswith(prefix + '.')


for path in sorted((root / 'boot').rglob('*.java')):
    code = strip(path.read_text(encoding='utf-8'))
    name = path.relative_to(root).as_posix()
    package = re.search(r'\bpackage\s+([\w.]+);', code).group(1)
    layer = next(k for k in RULES if within(package, k))
    for used in sorted(set(re.findall(r'\b(?:android|dexmite)\.\w[\w.]*', code))):
        if not within(used, package) and not any(within(used, ok) for ok in RULES[layer]):
            problems.append(f'{name}: {layer} may not use {used}')
    for method in re.findall(r'\bnative\s+[\w.\[\]<>?]+\s+(\w+)\s*\(', code):
        declared.add((package.replace('.', '/') + '/' + path.stem, method))
        if layer.startswith('android'):
            problems.append(f'{name}: native method {method} belongs in {HOST}')

for path in sorted((root / 'demo').rglob('*.java')):
    if re.search(r'\bdexmite\.', strip(path.read_text(encoding='utf-8'))):
        problems.append(f'{path.relative_to(root).as_posix()}: apps may only use Android and Java')

engine = (root / 'src/dexmite.c').read_text(encoding='utf-8')
table = engine[engine.index('natives[] = {'):].split('};')[0]
present = set(re.findall(r'\{"([\w/]+)",\s*"(\w+)",', table))
present |= {('java/lang/Math', m) for m in re.findall(r'\bMT\((\w+)\)', table) if m != 'n'}
problems += [f'{c}.{m} is native in Java but missing from the C table' for c, m in sorted(declared - present)]
problems += [f'{c}.{m} is in the C table but not native in Java' for c, m in sorted(present - declared)]

print('\n'.join(problems) or f'layers hold, {len(declared)} native methods match the C table')
sys.exit(bool(problems))
