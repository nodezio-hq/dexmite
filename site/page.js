const WIDTH = 360;
const HEIGHT = 640;
const COPIES = 12; // 1,474,560 bytes on a floppy disk / 114,688 = 12.9

const $ = id => document.getElementById(id);
const canvas = $('screen');
const context = canvas.getContext('2d');
const image = context.createImageData(WIDTH, HEIGHT);
const kb = bytes => (bytes / 1024).toFixed(bytes < 10240 ? 1 : 0) + ' KB';

const wasm = fetch('dexmite.wasm').then(response => {
  if (!response.ok) throw new Error('dexmite.wasm did not load');
  return response.arrayBuffer();
});
wasm.catch(() => {}); // open() awaits the same promise and shows the error

let app = null;
let appSize = 0;
let turn = 0;
let visible = true;
let statsAt = 0;

function fail(error) {
  app = null;
  const reason = String(error.message || error).replace(/^dexmite: /, '').slice(0, 300);
  $('msg').textContent = `This app stopped: ${reason}. Choose a demo below, or open another APK.`;
  $('msg').hidden = false;
  $('stat').textContent = '';
}

/** Runs the newest request only, so a slow file cannot replace a later choice. */
async function open(source, name) {
  const mine = ++turn;
  app = null;
  for (const button of document.querySelectorAll('[data-app]')) {
    button.setAttribute('aria-pressed', button.dataset.app === name);
  }
  try {
    const apk = await source;
    const next = await Dexmite.boot(await wasm, apk);
    if (mine !== turn) return;
    if (!next.ui) throw new Error('it has no screen to show');
    app = next;
    appSize = apk.byteLength;
    statsAt = 0;
    app.draw(context, image);
    $('msg').hidden = true;
  } catch (error) {
    if (mine === turn) fail(error);
  }
}

function openDemo(name) {
  open(Uint8Array.from(atob(DEMOS[name]), c => c.charCodeAt(0)).buffer, name);
}

function openFile(file) {
  if (file) open(file.arrayBuffer(), '');
}

/** Lets the app handle something, then draws it if the screen changed. */
function step(action) {
  if (!app) return;
  try {
    action?.();
    if (app.tick()) app.draw(context, image);
  } catch (error) {
    fail(error);
  }
}

function frame(now) {
  requestAnimationFrame(frame);
  if (!visible) return;
  step();
  if (app && now - statsAt > 500) {
    statsAt = now;
    $('stat').textContent = `App ${kb(appSize)}, using ${kb(app.heap())} of app memory`;
  }
}

const DOWN = 0;
const UP = 1;
const MOVE = 2;
const touch = (action, x, y) => step(() => app.touch(action, Math.floor(x), Math.floor(y)));

let finger = null;
function touchFrom(action, event) {
  const box = canvas.getBoundingClientRect();
  touch(action, (event.clientX - box.left) * WIDTH / box.width, (event.clientY - box.top) * HEIGHT / box.height);
}
canvas.addEventListener('pointerdown', event => {
  if (finger !== null || event.button) return;
  finger = event.pointerId;
  canvas.setPointerCapture(finger);
  $('pointer').hidden = true;
  touchFrom(DOWN, event);
});
canvas.addEventListener('pointermove', event => {
  if (event.pointerId === finger) touchFrom(MOVE, event);
});
for (const type of ['pointerup', 'pointercancel']) {
  canvas.addEventListener(type, event => {
    if (event.pointerId !== finger) return;
    finger = null;
    touchFrom(UP, event);
  });
}

// Keyboard: arrows move a pointer, and holding Space or Enter is a finger on the screen.
const ARROWS = { ArrowLeft: [-1, 0], ArrowRight: [1, 0], ArrowUp: [0, -1], ArrowDown: [0, 1] };
const pointer = { x: WIDTH / 2, y: HEIGHT / 2, down: false };
const isTap = key => key === ' ' || key === 'Enter';
function showPointer() {
  $('pointer').hidden = false;
  $('pointer').style.left = `${canvas.offsetLeft + pointer.x * canvas.offsetWidth / WIDTH}px`;
  $('pointer').style.top = `${canvas.offsetTop + pointer.y * canvas.offsetHeight / HEIGHT}px`;
}
function release() {
  if (pointer.down) touch(UP, pointer.x, pointer.y);
  pointer.down = false;
}
canvas.addEventListener('keydown', event => {
  const arrow = ARROWS[event.key];
  if (!arrow && !isTap(event.key)) return;
  event.preventDefault();
  if (arrow) {
    pointer.x = Math.max(0, Math.min(WIDTH - 1, pointer.x + arrow[0] * 20));
    pointer.y = Math.max(0, Math.min(HEIGHT - 1, pointer.y + arrow[1] * 20));
    if (pointer.down) touch(MOVE, pointer.x, pointer.y);
  } else if (!pointer.down) {
    pointer.down = true;
    touch(DOWN, pointer.x, pointer.y);
  }
  showPointer();
});
canvas.addEventListener('keyup', event => {
  if (isTap(event.key)) release();
});
addEventListener('resize', () => {
  if (!$('pointer').hidden) showPointer();
});
canvas.addEventListener('blur', () => {
  release();
  $('pointer').hidden = true;
});

for (const button of document.querySelectorAll('[data-app]')) {
  button.addEventListener('click', () => openDemo(button.dataset.app));
}
$('try').addEventListener('click', () => openDemo('counter'));
$('file').addEventListener('change', event => {
  openFile(event.target.files[0]);
  event.target.value = '';
});

let dragDepth = 0; // dragenter and dragleave also fire for every child element
function setDragDepth(depth) {
  dragDepth = Math.max(0, depth);
  $('stage').classList.toggle('over', dragDepth > 0);
}
addEventListener('dragover', event => event.preventDefault());
addEventListener('dragenter', () => setDragDepth(dragDepth + 1));
addEventListener('dragleave', () => setDragDepth(dragDepth - 1));
addEventListener('drop', event => {
  event.preventDefault();
  setDragDepth(0);
  openFile(event.dataTransfer.files[0]);
});

new IntersectionObserver(entries => {
  visible = entries.at(-1).isIntersecting;
}).observe(canvas);

$('copies').innerHTML = Array.from({ length: COPIES }, (_, i) => `
  <g transform="translate(${50 + i % 4 * 74} ${206 + (i >> 2) * 62})">
    <rect width="66" height="54" rx="8" fill="#101418"/>
    <rect x="18" y="8" width="30" height="24" rx="7" fill="#3ddc84"/>
    <circle cx="27" cy="18" r="2.5" fill="#101418"/>
    <circle cx="39" cy="18" r="2.5" fill="#101418"/>
    <text x="33" y="46" text-anchor="middle" font-family="Dexmite,monospace" font-size="8" fill="#fff">112 KB</text>
  </g>`).join('');

openDemo(matchMedia('(prefers-reduced-motion: reduce)').matches ? 'counter' : 'bricks');
requestAnimationFrame(frame);
