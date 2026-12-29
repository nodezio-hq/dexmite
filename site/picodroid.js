/* Runs Picodroid (WebAssembly) in a page. Every app gets its own instance, so nothing leaks between apps. */
(root => {
  const enc = new TextEncoder(), dec = new TextDecoder();
  let compiled;
  const load = src => compiled ||= Promise.resolve(src).then(b => WebAssembly.compile(b));

  async function boot(wasm, apk, log = () => {}) {
    const mod = await load(wasm);
    let mem; let lastError = '';
    const text = (p, n) => dec.decode(new Uint8Array(mem.buffer, p, n));
    const M = Math, env = {
      sin: M.sin, cos: M.cos, tan: M.tan, asin: M.asin, acos: M.acos, atan: M.atan, atan2: M.atan2,
      exp: M.exp, log: M.log, log10: M.log10, pow: M.pow, fmod: (a, b) => a % b,
      now: c => c ? performance.now() : Date.now(),
      write: (fd, p, n) => { const s = text(p, n); if (fd === 2) lastError += s; log(s, fd); },
      exit: code => { throw new Error(lastError.trim() || 'exit ' + code); },
      fmtexp: (v, prec, out) => {
        const s = v.toExponential(prec).replace(/e([+-])(\d)$/, 'e$10$2');
        new Uint8Array(mem.buffer).set(enc.encode(s), out); return s.length;
      },
      strtod: (p, n, used) => {
        const m = /^\s*[+-]?(?:Infinity|NaN|(?:\d+\.?\d*|\.\d+)(?:[eE][+-]?\d+)?)/.exec(text(p, n));
        new DataView(mem.buffer).setInt32(used, m ? m[0].length : 0, true); return m ? Number(m[0]) : 0;
      },
    };
    const { exports: x } = await WebAssembly.instantiate(mod, { env });
    mem = x.memory;
    const at = x.reserve(apk.byteLength);
    new Uint8Array(mem.buffer).set(new Uint8Array(apk), at);
    const ui = x.start();
    return {
      ui, touch: x.touch, tick: x.tick, heap: x.heap, collections: x.collections,
      /* The renderer writes 0xAARRGGBB; a canvas wants the red and blue bytes the other way round. */
      draw(ctx, img) {
        const src = new Uint32Array(mem.buffer, x.pixels(), 360 * 640), dst = new Uint32Array(img.data.buffer);
        for (let i = 0; i < src.length; i++) { const c = src[i]; dst[i] = 0xff000000 | (c & 0xff) << 16 | c & 0xff00 | c >>> 16 & 0xff; }
        ctx.putImageData(img, 0, 0);
      },
    };
  }
  root.Picodroid = { boot };
})(globalThis);
