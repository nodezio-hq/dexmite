// Checks the WebAssembly build: node test/web.mjs dexmite.wasm apk-folder conformance.dex jvm.txt
import { createHash } from 'node:crypto';
import { readFileSync } from 'node:fs';
import { join } from 'node:path';

await import('../site/dexmite.js');
const [wasmPath, apks, dexPath, jvmPath] = process.argv.slice(2);
const bytes = path => Uint8Array.from(readFileSync(path)).buffer;
const text = path => readFileSync(path, 'utf8').replaceAll('\r', '');
const golden = JSON.parse(text(new URL('golden.json', import.meta.url)));
const wasm = bytes(wasmPath);
let failed = 0;

function check(name, ok, detail = '') {
  console.log(ok ? `ok    ${name}` : `FAIL  ${name}  ${detail}`);
  if (!ok) failed++;
}

function digest(app) {
  const size = 360 * 640;
  const image = { data: new Uint8ClampedArray(size * 4) };
  app.draw({ putImageData() {} }, image);
  const rgb = Buffer.alloc(size * 3);
  for (let i = 0; i < size; i++) {
    for (let k = 0; k < 3; k++) rgb[i * 3 + k] = image.data[i * 4 + k];
  }
  return createHash('sha256').update('P6\n360 640\n255\n').update(rgb).digest('hex');
}

const counter = await Dexmite.boot(wasm, bytes(join(apks, 'counter.apk')));
check('counter draws the same pixels as the native build', digest(counter) === golden['counter-start']);
for (let i = 0; i < 2; i++) {
  counter.touch(0, 258, 456);
  counter.touch(1, 258, 456);
  counter.tick();
}
check('tapping +1 twice matches too', digest(counter) === golden['counter-two']);

const bad = new TextEncoder().encode('not an apk').buffer;
const error = await Dexmite.boot(wasm, bad).then(() => '', e => e.message);
check('a bad file is reported', error.includes('not a DEX file'), error);

let out = '';
await Dexmite.boot(wasm, bytes(dexPath), s => { out += s; });
check('conformance output matches the JVM', out.replaceAll('\r', '') === text(jvmPath));
process.exit(failed ? 1 : 0);
