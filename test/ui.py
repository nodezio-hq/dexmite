"""Runs the demo apps without a window and checks what they draw and how they fail.

    python3 test/ui.py build/dexmite build            # check
    python3 test/ui.py build/dexmite build --update   # accept new screenshots
"""
import hashlib
import io
import json
import os
import subprocess
import sys
import tempfile
import zipfile

exe, apks = os.path.abspath(sys.argv[1]), os.path.abspath(sys.argv[2])
golden_file = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'golden.json')
golden = json.load(open(golden_file)) if os.path.exists(golden_file) else {}
tmp = tempfile.TemporaryDirectory()
failures = []


def check(name, ok, detail=''):
    print(('ok    ' if ok else 'FAIL  ') + ascii(name) + ('' if ok else '  ' + ascii(detail)))
    if not ok:
        failures.append(name)


def run(*args):
    done = subprocess.run([exe, *args], capture_output=True, timeout=30)
    return done.returncode, done.stderr.decode('utf-8', 'replace').strip()


def shot(apk, *steps, name='out'):
    out = os.path.join(tmp.name, name + '.ppm')
    code, err = run(apk, *steps, '--shot', out)
    check(name + ' exits cleanly', code == 0, (code, err))
    return open(out, 'rb').read() if os.path.exists(out) else b''


def matches(name, image):
    digest = hashlib.sha256(image).hexdigest()
    if '--update' in sys.argv:
        golden[name] = digest
    check(name + ' matches the saved screenshot', golden.get(name) == digest, digest)


counter = os.path.join(apks, 'counter.apk')
snake = os.path.join(apks, 'snake.apk')
bricks = os.path.join(apks, 'bricks.apk')
plus, minus = ('--tap', '258,456'), ('--tap', '100,456')

start = shot(counter, name='counter-start')
matches('counter-start', start)
two = shot(counter, *plus, *plus, name='counter-two')
matches('counter-two', two)
check('tapping +1 changes the screen', two != start)
check('+1 then -1 returns to the start', shot(counter, *plus, *minus, name='counter-back') == start)
check('tapping empty space does nothing', shot(counter, '--tap', '10,10', name='counter-miss') == start)
matches('counter-toast', shot(counter, *plus * 5, name='counter-toast'))

check('the snake moves by itself', shot(snake, name='snake-0') != shot(snake, '--wait', '400', name='snake-400'))
check('bricks draws', len(set(shot(bricks, name='bricks'))) > 5)

for title in ('two words', '\u65e5\u672c', '\U0001f40d ular \u00e9'):
    path = os.path.join(tmp.name, title + '.apk')
    with open(path, 'wb') as f:
        f.write(open(counter, 'rb').read())
    check('opens a file named ' + title, shot(path, name=title) == start)


def rejected(name, data, message):
    path = os.path.join(tmp.name, 'missing.apk' if data is None else 'bad.apk')
    if data is not None:
        with open(path, 'wb') as f:
            f.write(data)
    code, err = run(path, '--wait', '0')
    check('rejects ' + name, code == 1 and message in err, (code, err))


apk = open(counter, 'rb').read()
dex = zipfile.ZipFile(io.BytesIO(apk)).read('classes.dex')
rejected('a missing file', None, 'cannot open')
rejected('an empty file', b'', 'not a DEX file')
rejected('a text file', b'hello, not an apk', 'not a DEX file')
rejected('a zip without code', b'PK\x05\x06' + bytes(18), 'no classes.dex')
rejected('half an APK', apk[:len(apk) // 2], 'no classes.dex')
rejected('half a DEX file', dex[:len(dex) // 2], 'cut short')
check('prints its version', run('--version')[0] == 0)

if '--update' in sys.argv:
    with open(golden_file, 'w', newline='\n') as f:
        json.dump(golden, f, indent=2)
        f.write('\n')
print('%d failed' % len(failures) if failures else 'all passed')
sys.exit(bool(failures))
