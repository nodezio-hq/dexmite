"""Fails when code skips a layer. docs/ARCHITECTURE.md explains the layers.

The engine calls dexmite.Host, which may use everything below it. Android classes
use each other in one direction and draw only through dexmite.Screen.
"""
import pathlib
import re
import sys

root = pathlib.Path(__file__).resolve().parent.parent
SCREEN = 'dexmite.Screen'
RULES = {  # layer: what it may use, besides java.* and itself
    'java': [],
    'dexmite.Screen': [],
    'android.os': [],
    'android.util': [],
    'android.content': [],
    'android.graphics': [SCREEN],
    'android.view': ['android.content', 'android.graphics', 'android.os', SCREEN],
    'android.widget': ['android.content', 'android.graphics', 'android.os', 'android.view', SCREEN],
    'android.app': ['android.content', 'android.os', 'android.view', SCREEN],
    'dexmite.Host': [SCREEN, 'android.app', 'android.graphics', 'android.os', 'android.view', 'android.widget'],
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
    full_name = package + '.' + path.stem
    layer = next((k for k in RULES if within(full_name, k)), None)
    if not layer:
        problems.append(f'{name}: belongs to no layer, add its package to RULES')
        continue
    for used in sorted(set(re.findall(r'\b(?:android|dexmite)\.\w[\w.]*', code))):
        if not within(used, layer) and not any(within(used, ok) for ok in RULES[layer]):
            problems.append(f'{name}: {layer} may not use {used}')
    if re.search(r'\bcatch\s*\([^)]*\)\s*\{\s*\}', code):
        problems.append(f'{name}: a catch block hides the error')
    for method in re.findall(r'\bnative\s+[\w.\[\]<>?]+\s+(\w+)\s*\(', code):
        declared.add((package.replace('.', '/') + '/' + path.stem, method))
        if layer.startswith('android'):
            problems.append(f'{name}: native method {method} belongs in {SCREEN}')



def cycle(layer, route=()):
    if layer in route:
        return route[route.index(layer):] + (layer,)
    return next((c for used in RULES[layer] if (c := cycle(used, route + (layer,)))), None)


for loop in {c for c in map(cycle, RULES) if c}:
    problems.append('RULES go in a circle: ' + ' -> '.join(loop))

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
