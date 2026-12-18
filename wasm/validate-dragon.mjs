import assert from 'node:assert/strict';
import {execFileSync} from 'node:child_process';
import {createHash} from 'node:crypto';
import {createServer} from 'node:http';
import {mkdir, mkdtemp, readFile, rm} from 'node:fs/promises';
import {tmpdir} from 'node:os';
import path from 'node:path';
import {fileURLToPath} from 'node:url';
import {chromium, firefox, webkit} from 'playwright';

const root = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..');
const scratch = await mkdtemp(path.join(tmpdir(), 'Flora Dragon été '));
const captures = path.join(root, 'wasm/build-dragon/validation');
const names = {original: 'flora-calendar', dragon: 'flora-dragon'};
const originalURL = 'https://maedastudio.com/1997/cal3/index.php?category=all&next=exists&prev=exists&this=flora_calendar';
const mime = {'.html': 'text/html; charset=iso-8859-1', '.js': 'text/javascript',
  '.wasm': 'application/wasm', '.css': 'text/css', '.gif': 'image/gif', '.wav': 'audio/wav'};
const server = createServer(async (request, response) => {
  try {
    let name = decodeURIComponent(new URL(request.url, 'http://localhost').pathname);
    if (name.endsWith('/')) name += 'index.html';
    const file = path.resolve(scratch, `.${name}`);
    if (!file.startsWith(scratch + path.sep)) throw new Error('Invalid path');
    const bytes = await readFile(file);
    response.writeHead(200, {'Content-Type': mime[path.extname(file)] || 'application/octet-stream'});
    response.end(bytes);
  } catch {
    response.writeHead(404);
    response.end();
  }
});
await new Promise(resolve => server.listen(0, '127.0.0.1', resolve));
const origin = `http://127.0.0.1:${server.address().port}`;
const url = name => `${origin}/Essai%20%C3%A9t%C3%A9/${name}/`;

async function open(page, name, test = false) {
  await page.goto(url(name) + (test ? '?test' : ''));
  await page.waitForFunction(() => document.querySelector('#canvas').dataset.state === 'ready');
}

// On this fixed frame both marks are fully visible. Check every pixel against
// the source GIF, then blank just that rectangle for the page comparison.
async function checkWordmark(page, name) {
  const file = name === names.dragon ? 'wasm/web/slash-the-dragon.gif' : 'archive/assets/ims/shiseido.gif';
  const gif = await readFile(path.join(root, file));
  const matches = await page.locator('#canvas').evaluate(async (canvas, src) => {
    const image = new Image();
    image.src = src;
    await image.decode();
    const ctx = canvas.getContext('2d');
    const actual = ctx.getImageData(8, 370, 107, 22).data;
    ctx.drawImage(image, 8, 370);
    const expected = ctx.getImageData(8, 370, 107, 22).data;
    ctx.fillStyle = 'black';
    ctx.fillRect(8, 370, 107, 22);
    return image.width === 107 && image.height === 22 && actual.every((v, i) => v === expected[i]);
  }, 'data:image/gif;base64,' + gif.toString('base64'));
  assert(matches, `Expected ${file} at the calendar's lower left`);
}

// Observe real Web Audio nodes without replacing playback or adding test
// hooks to the shipped page.
function observeIncisions() {
  const edges = new WeakMap();
  const connect = AudioNode.prototype.connect, start = AudioBufferSourceNode.prototype.start;
  window.hits = [];
  window.primes = 0;
  AudioNode.prototype.connect = function(target, ...args) {
    edges.set(this, target);
    return connect.call(this, target, ...args);
  };
  AudioBufferSourceNode.prototype.start = function(when, ...args) {
    if (this.buffer.length === 1 && this.buffer.getChannelData(0)[0] === 0) {
      ++window.primes;
      return start.call(this, when, ...args);
    }
    const gain = edges.get(this);
    window.hits.push({when, gain: gain.gain.value, state: this.context.state,
      rate: this.buffer.sampleRate, frames: this.buffer.length});
    return start.call(this, when, ...args);
  };
}

function assertMix(hits) {
  assert.equal(hits.length, 3);
  assert.equal(new Set(hits.map(hit => hit.frames)).size, 3, 'Three distinct samples');
  assert(hits.every(hit => hit.rate === 32000 && hit.state === 'running' &&
    hit.when === hits[0].when && hit.gain > 0), 'All three blades start together');
  assert(Math.abs(hits.reduce((sum, hit) => sum + hit.gain, 0) - 1) < 1e-6);
}

// Phones have no hover. Use only a vertical stroke, then let each settled
// shape turn once. Its lowest point changes, but its radius must stay fixed.
async function verifyPhoneReach(page, session) {
  await open(page, names.dragon);
  const box = await page.locator('#canvas').boundingBox();
  const note = await page.locator('#flora-restoration').boundingBox();
  const x = box.x + box.width / 2, y = box.y + box.height / 2;
  const bottom = note.y + note.height;
  const target = (bottom - y) * 400 / box.width;
  const gesture = (type, at) => session.send('Input.dispatchTouchEvent', {
    type, touchPoints: type === 'touchEnd' ? [] : [{x, y: at}],
  });
  await gesture('touchStart', y);
  await page.locator('#flora-dragon').waitFor();
  await page.evaluate(() => window.floraModule._flora_dragon_frame(1));
  await gesture('touchMove', bottom);
  await gesture('touchEnd');
  await page.waitForFunction(() => window.hits.length >= 3);
  assertMix(await page.evaluate(() => window.hits));
  assert(await page.evaluate(() => window.primes > 0 && navigator.audioSession.type === 'playback'));
  assert.equal(await page.locator('#flora-audio').count(), 0);
  const turns = await page.evaluate(() => {
    const m = window.floraModule;
    function extent(dt) {
      const start = m._flora_dragon_frame(dt) / 4, d = m.HEAP32;
      let at = start + 7, radius = 0, bottom = 0;
      for (let n = 0; n < d[start + 2]; ++n) {
        at++; // color
        const length = d[at++];
        for (let j = 0; j < length; ++j) {
          const x = d[at++] / 256, y = d[at++] / 256;
          radius = Math.max(radius, Math.hypot(x, y));
          bottom = Math.max(bottom, y);
        }
        at += 2 * d[start + 6];
      }
      return {radius, bottom};
    }
    return Array.from({length: 8}, (_, i) => {
      if (i) m._flora_dragon_next_pair();
      const {radius} = extent(2.1);
      let drift = 0, lowest = 0;
      for (let step = 0; step < 64; ++step) {
        const frame = extent(.25);
        drift = Math.max(drift, Math.abs(frame.radius - radius));
        lowest = Math.max(lowest, frame.bottom);
      }
      return {radius, drift, lowest};
    });
  });
  for (const {radius, drift, lowest} of turns) {
    assert(lowest >= target - 1, `Vertical stroke reaches only ${lowest} of ${target}`);
    assert(drift < .02, `Rotation changed the radius of ${radius} by ${drift}`);
  }
}

// Exercise the retry path separately from normal mobile audio. Hold resume()
// pending until a second, explicit tap, then use the real browser device.
async function verifyAudioRetry(page) {
  await page.addInitScript(() => {
    window.AudioContext = class extends AudioContext {
      get state() { return this.unlocked ? super.state : 'suspended'; }
      resume() {
        if (!this.unlocked && !window.allowPlayback) return new Promise(() => {});
        this.unlocked = true;
        return super.resume();
      }
    };
  });
  await open(page, names.dragon);
  const flower = page.locator('#canvas');
  await flower.tap();
  const retry = page.getByRole('button', {name: 'Tap to enable sound'});
  await retry.waitFor({timeout: 3000});
  assert.equal(await flower.getAttribute('data-audio-state'), 'suspended');
  assert.equal(await page.evaluate(() => window.primes), 0);
  const preset = await page.evaluate(() => window.floraModule._flora_state(1));
  await page.evaluate(() => { window.allowPlayback = true; });
  await retry.tap();
  await retry.waitFor({state: 'detached', timeout: 3000});
  assert.equal(await flower.getAttribute('data-audio-state'), 'running');
  assert.equal(await page.evaluate(() => window.primes), 1);
  assert.equal(await page.evaluate(() => window.floraModule._flora_state(1)), preset);
  assert.deepEqual(await page.evaluate(() => window.hits), []);
}

async function verifyIncisionSounds(page) {
  await page.addInitScript(observeIncisions);
  await open(page, names.dragon);
  const flower = page.locator('#canvas');
  const box = await flower.boundingBox();
  const x = box.x + box.width / 2, y = box.y + box.height / 2;
  const word = () => page.evaluate(() => {
    const m = window.floraModule, at = m._flora_dragon_frame(0) / 4;
    return m.HEAP32[at];
  });
  const reset = async () => {
    await page.keyboard.press('r');
    await page.keyboard.press('Space'); // Freeze the same flower for each pass.
  };
  await flower.click();
  await flower.press('Enter');
  await reset();
  await page.mouse.move(x + 217, y);
  await page.mouse.down();
  for (let dx = 211; dx >= -217; dx -= 6) {
    await page.waitForTimeout(35);
    await page.mouse.move(x + dx, y);
    if (await word()) break;
  }
  await page.mouse.up();
  assert(await word(), 'A slow cut must still edit the petal');
  await reset();
  await page.mouse.move(x - 200, y + 219);
  await page.mouse.down();
  await page.mouse.move(x + 200, y + 219);
  await page.mouse.up();
  assert.equal(await word(), 0, 'Fast stroke missed the flower');
  assert.deepEqual(await page.evaluate(() => window.hits), [], 'Clicks, slow cuts and misses stay silent');

  for (let i = 1; i <= 2; i++) {
    await page.mouse.move(x + 217, y);
    await page.mouse.down();
    await page.mouse.move(x - 217, y);
    await page.waitForFunction(count => window.hits.length >= count, i * 3, {timeout: 3000});
    await page.mouse.move(x + 217, y);
    await page.mouse.up();
    assert(await word(), 'Fast stroke cut a petal');
    await reset();
  }
  const hits = await page.evaluate(() => window.hits);
  assertMix(hits.slice(0, 3));
  assertMix(hits.slice(3));
  assert.notDeepEqual(hits.slice(0, 3).map(hit => hit.gain), hits.slice(3).map(hit => hit.gain));
  await page.keyboard.press('Escape');
}

async function readTrace(page, target = '#flora-trace') {
  return page.locator(target).evaluate(canvas => {
    const data = canvas.getContext('2d').getImageData(0, 0, canvas.width, canvas.height).data;
    const pixels = new Uint32Array(data.buffer);
    if (!pixels.every(value => !value || value === 0xff000000 || value === 0xffffffff)) {
      throw new Error('Expected transparent, opaque black or opaque white pixels only');
    }
    return Array.from(pixels, value => Number(value !== 0));
  });
}

// Feed the page renderer one stationary frame. A small petal is entirely
// behind a larger one whose two vertical sides cross all three paragraphs.
async function verifyOutlines(page) {
  await page.evaluate(() => {
    const flower = document.querySelector('#canvas');
    const rect = flower.getBoundingClientRect();
    const scale = rect.width / flower.width;
    const cx = rect.x + rect.width / 2, cy = rect.y + rect.height / 2;
    const square = (w, y, h) => [0x00ff00, 5,
      ...[-w,y, w,y, w,y+h, -w,y+h, -w,y].map(v => v * 256)];
    const frame = [0, 0, 2, 255, 0, 0, 0, ...square(20, 230, 40), ...square(80, 190, 340)];
    const heap = new Int32Array(frame.length + 16);
    heap.set(frame);
    const original = window.floraModule;
    window.floraModule = {
      HEAP32: heap, _flora_dragon_enter() {}, _flora_dragon_page_radius() {}, _flora_dragon_frame: () => 0,
      _flora_dragon_sample: () => frame.length * 4,
    };
    const key = key => flower.dispatchEvent(new KeyboardEvent('keydown', {key, bubbles: true}));
    try {
      key('Enter');
      const live = document.querySelector('#flora-dragon').getContext('2d');
      if (live.getImageData(Math.floor(cx / 2), Math.floor((cy + 250 * scale) / 2), 1, 1)
        .data[3] !== 255) throw new Error('The petal interior must still be filled');
      const left = Math.floor((cx - 80 * scale) / 2), right = Math.floor((cx + 80 * scale) / 2);
      const traces = document.querySelectorAll('.flora-trace');
      const expectedAreas = ['flora-description', 'flora-instructions', 'flora-restoration'];
      if (traces.length !== expectedAreas.length ||
          expectedAreas.some((id, i) => traces[i].parentElement.id !== id)) {
        throw new Error('Expected traces only in the three body paragraphs');
      }
      for (const canvas of traces) {
        const box = canvas.getBoundingClientRect();
        const {width, height} = canvas;
        const rgba = canvas.getContext('2d').getImageData(0, 0, width, height).data;
        for (let i = 0; i < width * height; i++) {
          const x = Math.floor((Math.round(box.left) + i % width) / 2);
          const y = Math.round(box.top) + Math.floor(i / width);
          const expected = y < innerHeight && (x === left || x === right);
          if (Boolean(rgba[i * 4 + 3]) !== expected) {
            throw new Error(`Unexpected outline contact in ${canvas.id} at ${x * 2},${y}`);
          }
        }
      }
    } finally {
      key('Escape');
      window.floraModule = original;
    }
  });
}

// At u = 1 the first two pairs expose the calendar's green and blue
// presets. Inspect the live controls independently of the rotating poses.
async function verifyClickMorph(page) {
  const {samples, interrupted, resumed, final} = await page.evaluate(() => {
    const m = window.floraModule;
    m._flora_dragon_enter(1, 960 * (1 + 1.12) / (2.32 + 1.12) - 480, 0);
    const frame = dt => {
      const at = m._flora_dragon_frame(dt) / 4;
      const data = m.HEAP32;
      let offset = at + 7;
      for (let i = 1; i < data[at + 2]; i++) offset += 2 + 2 * data[offset + 1];
      const sample = new Float32Array(data.buffer, m._flora_dragon_sample(), 16);
      return {color: data[offset], control: sample[15], angle: sample[14]};
    };
    try {
      frame(1); // Finish the handoff from the calendar.
      m._flora_dragon_next_pair();
      const samples = [frame(0), frame(.5), frame(.5), frame(.5), frame(.5)];
      m._flora_dragon_next_pair();
      const interrupted = frame(.5);
      m._flora_dragon_next_pair();
      return {samples, interrupted, resumed: frame(0), final: frame(2)};
    } finally { m._flora_dragon_enter(0, 0, 0); }
  });
  samples.forEach(({color, control}, i) => {
    const remaining = (1 - i / 4) ** 3;
    const green = Math.trunc(255 * remaining);
    assert.equal(color, (green << 8) | (255 - green), 'RGB must follow the calendar easing');
    // Control c of the first quarter of the fourth mirrored cubic. The
    // arm rotates through the full signed angle before subdivision.
    const mix = (a, b) => b + (a - b) * remaining;
    const y = 15 / 16 * mix(288, 305) - 3 / 8 * mix(260.864, 72.2772) * Math.sin(mix(.855933, -3.84251));
    assert(Math.abs(control - y) < .001, 'Morph the petal parameters before constructing the curves');
  });
  assert.notEqual(samples[0].angle, samples[4].angle, 'Rotation continues during a morph');
  assert.deepEqual(resumed, interrupted, 'A repeated click starts from the visible petal and color');
  assert.equal(final.color, 0xffffff, 'The last requested preset wins');
}

// Sweep the last line of a 1440px page at 60 and 360 CSS px/s. Track the
// origin and three controls of the first petal in its rotating coordinates.
async function verifyHorizontalMotion(page) {
  const {sweeps, vertical} = await page.evaluate(() => {
    const m = window.floraModule;
    function enter(x, y) {
      m._flora_dragon_enter(1, x, y);
      m._flora_dragon_page_radius(439.22);
      m._flora_dragon_frame(1);
    }
    function frame(dt) {
      const at = m._flora_dragon_frame(dt) / 4;
      const p = new Float32Array(m.HEAP32.buffer, m._flora_dragon_sample(), 16);
      const c = Math.cos(p[14]), s = Math.sin(p[14]);
      const start = [m.HEAP32[at + 9] / 256, m.HEAP32[at + 10] / 256];
      return [start, [p[8], p[9]], [p[10], p[11]], [p[12], p[13]]]
        .map(([x, y]) => [x * c + y * s, y * c - x * s]);
    }
    const distance = (a, b) => 1.2 * Math.max(...a.map(([x, y], i) =>
      Math.hypot(x - b[i][0], y - b[i][1])));
    const field = dx => {
      const radius = dx < 0 ? 398 : 1440 - 398;
      return 480 * dx / radius * (576 + radius) / (576 + Math.abs(dx));
    };
    try {
      const sweeps = [1, 6].map(step => {
        enter(field(-220), 480);
        let previous = frame(0), peak = 0;
        for (let i = 1; i <= Math.ceil(440 / step) + 90; i++) {
          m._flora_dragon_move(field(Math.min(-220 + i * step, 220)), 480);
          const current = frame(1 / 60);
          peak = Math.max(peak, distance(current, previous));
          previous = current;
        }
        enter(field(220), 480);
        return {peak, drift: distance(previous, frame(0))};
      });
      // Vertical movement still has only the original 65 ms response.
      enter(0, 0);
      m._flora_dragon_move(0, 480);
      const moved = frame(.065);
      enter(0, 480 * (1 - Math.exp(-1)));
      return {sweeps, vertical: distance(moved, frame(0))};
    } finally { m._flora_dragon_enter(0, 0, 0); }
  });
  assert(vertical < .01, 'Horizontal inertia delayed the vertical gesture');
  for (const [i, {peak, drift}] of sweeps.entries()) {
    assert(Math.abs(peak - [10.19, 15.12][i]) < .1, `Unexpected horizontal response of ${peak}px`);
    assert(drift < .02, 'The settled shape must match direct entry at the same position');
  }
}

// A narrow loop on this particular cut used to alternate between solid
// and hollow as it rotated. Measure each copy before clipping or overlap.
async function verifyRotation(page) {
  const result = await page.evaluate(async () => {
    const {rasterize} = await import('./dragon.js');
    const m = window.floraModule;
    m._flora_dragon_enter(1, 260, 0);
    const advance = n => {
      for (let i = 0; i < n; i++) m._flora_dragon_frame(.05);
    };
    function measure(word) {
      const colors = [], previous = [];
      let largest = 0;
      for (let frame = 0; frame < 90; frame++) {
        const address = m._flora_dragon_frame(1 / 60) / 4;
        const data = m.HEAP32;
        const solid = data[address + 6];
        if (data[address] !== word || data[address + 2] !== 13 || data[address + 3] !== 255 ||
            Boolean(solid) !== Boolean(word)) throw new Error('Unexpected rotating petal fixture');
        let at = address + 7;
        for (let copy = 0; copy < 13; copy++) {
          const color = data[at++], count = data[at++];
          if (!frame) colors.push(color);
          if (color !== colors[copy]) throw new Error('Petal order changed during rotation');
          if (solid) at += 2 * count;
          const end = at + 2 * (solid || count);
          const points = Float64Array.from(data.subarray(at, end), v => 800 + v * 1.2 / (256 * 2));
          at = end;
          let area = 0;
          rasterize(points, 1600, 1600, (a, b) => { area += b - a; });
          if (frame) largest = Math.max(largest, Math.abs(previous[copy] - area));
          if (word && (area < 6100 || area > 6450)) throw new Error('A sealed loop lost its fill');
          previous[copy] = area;
        }
      }
      return largest;
    }
    try {
      advance(30);
      m._flora_dragon_press(-173, 80, 0);
      for (const [x, y] of [[-133,80],[-133,120],[-173,120],[-173,80]]) m._flora_dragon_move(x, y);
      advance(36);
      const held = m._flora_dragon_frame(0) / 4;
      if (m.HEAP32[held + 3] !== 0) throw new Error('Holding must keep the contour open');
      m._flora_dragon_release(-173, 80, 0);
      advance(4);
      const cut = measure(256);
      m._flora_dragon_enter(1, 480, 480);
      advance(30);
      return {cut, intact: measure(0)};
    } finally { m._flora_dragon_enter(0, 0, 0); }
  });
  assert(result.cut < 80 && result.intact < 120, 'A rigid rotation must preserve petal area');
  console.log('Largest change in filled cells over 90 frames', result);
}

// Drive the real trace with known Float32 bytes and isolated outline pixels.
// An odd paragraph origin tests alignment of the two-pixel grids.
async function verifyTrace(page) {
  await page.evaluate(async () => {
    const {MemoryTrace, recordSize} = await import('./trace.js');
    const block = 2;
    const paragraph = document.querySelector('#flora-description');
    document.documentElement.classList.add('flora-live');
    paragraph.style.transform = 'translate(1px, 1px)';
    const trace = new MemoryTrace(paragraph);
    const [area] = trace.areas;
    const rect = paragraph.getBoundingClientRect();
    const left = Math.round(rect.left), top = Math.round(rect.top);
    const stride = Math.ceil(innerWidth / 2);
    const pixels = new Uint32Array(stride * Math.ceil(innerHeight / 2));
    const values = new Float32Array(recordSize / 4);
    const bytes = new Uint8Array(values.buffer);
    const read = () => new Uint32Array(area.context.getImageData(0, 0,
      area.canvas.width, area.canvas.height).data.buffer);
    const check = (pass, reason) => { if (!pass) throw new Error(reason); };
    const contact = (dt = .1) => trace.contact(pixels, stride, 2, bytes, dt);
    const px = Math.floor(left / 2), py = Math.floor(top / 2);
    pixels[px + py * stride] = 0xff000000;
    pixels[px + 3 + (py + 4) * stride] = 0xff00ff00;
    values[0] = -1;
    contact();
    const box = area.canvas.getBoundingClientRect();
    check(trace.rows === Math.ceil(area.canvas.height / block), 'Unexpected bit row count');
    check(Math.abs(box.x - left) < .1 && Math.abs(box.y - top) < .1 &&
      Math.abs(box.width - area.canvas.width) < .1, 'Trace is off the viewport grid');
    const first = read();
    check(first.some(v => !v) && first.some(Boolean), 'Expected only partial contact');
    check(first.every((v, i) => {
      const x = left + i % area.canvas.width, y = top + Math.floor(i / area.canvas.width);
      return Boolean(v) === Boolean(pixels[Math.floor(x / 2) + stride * Math.floor(y / 2)]);
    }), 'Footprint must match every petal pixel');
    check(first[0] === 0xff000000, 'Sign bit of -1 must be black');
    pixels.fill(0);
    values[0] = 1;
    contact(0);
    const readBack = read();
    check(first.every((v, i) => readBack[i] === v), 'Pause changed the footprint');
    pixels.fill(0xff000000);
    for (let i = 1; i < trace.rows; i++) {
      values[0] = i + .25;
      values[8] = -i / 9;
      contact();
    }
    const full = read();
    check(full.every(v => v === 0xff000000 || v === 0xffffffff), 'Full coverage left holes');
    // Reconstruct the two original bytes from the first sixteen blocks in
    // every populated row, including the low mantissa bytes.
    for (let row = 1; row < trace.rows; row++) {
      const source = new DataView(new Float32Array([row + .25, -row / 9]).buffer);
      const byte = 3 - Math.floor(4 * row / trace.rows);
      for (let field = 0; field < 2; field++) {
        let value = 0;
        for (let bit = 0; bit < 8; bit++) {
          const i = row * block * area.canvas.width + (2 * bit + field) * block;
          value = 2 * value + Number(full[i] === 0xff000000);
        }
        check(value === source.getUint8(field * 4 + byte), 'The recorded float byte changed');
      }
    }
    check(trace.head === 0 && trace.records.length === trace.rows * recordSize, 'Ring not bounded');
    pixels.fill(0);
    values[8]++;
    contact();
    check(trace.head === 0, 'Rotation overwrote a resting gesture');
    values[0] = 1;
    contact();
    const wrapped = read();
    check(trace.head === 1 && wrapped[0] === 0xffffffff, 'Sign bit was not replaced on wrap');
    check(wrapped.slice(block * area.canvas.width).every((v, i) =>
      v === full[block * area.canvas.width + i]), 'Wrap changed another row');
    check(wrapped.every((v, i) => {
      const x = i % area.canvas.width, y = Math.floor(i / area.canvas.width);
      return v === wrapped[(y - y % block) * area.canvas.width + x - x % block];
    }), 'A memory cell must span exactly 2 by 2 CSS pixels');
    trace.reset();
    check(!trace.records.some(Boolean), 'Reset retained gesture data');
    paragraph.style.transform = '';
    document.documentElement.classList.remove('flora-live');
  });
}

try {
  await mkdir(captures, {recursive: true});
  for (const name of Object.values(names)) {
    const zip = path.join(root, 'dist/wasm', `${name}.zip`);
    const extracted = path.join(scratch, 'Essai été', name);
    execFileSync('python3', ['-m', 'zipfile', '-e', zip, extracted]);
    const checksums = await readFile(path.join(extracted, 'SHA256SUMS'), 'utf8');
    for (const line of checksums.trimEnd().split('\n')) {
      const [expected, file] = line.split('  ');
      const actual = createHash('sha256').update(await readFile(path.join(extracted, file))).digest('hex');
      assert.equal(actual, expected, `${name}: ${file}`);
    }
  }
  for (const engine of (process.env.FLORA_BROWSERS || 'chromium,firefox').split(',')) {
    const type = {chromium, firefox, webkit}[engine];
    const browser = await type.launch(engine === 'chromium' ? {channel: 'chrome'} : {});
    try {
      const context = await browser.newContext({viewport: {width: 1024, height: 1060}, deviceScaleFactor: 1});
      const errors = [];
      await context.route('**/*', route => {
        if (new URL(route.request().url()).origin === origin) return route.continue();
        errors.push(`External request: ${route.request().url()}`);
        return route.abort();
      });
      const page = await context.newPage();
      page.on('pageerror', error => errors.push(error.message));
      page.on('response', response => { if (response.status() >= 400) errors.push(response.url()); });

      const still = async name => {
        await open(page, name, true);
        assert.equal(await page.getByRole('link', {name: 'Original page'}).getAttribute('href'), originalURL);
        if (name === names.original) {
          await page.addStyleTag({content: 'table {zoom:1.2} #canvas {outline:1px solid #888}'});
        }
        assert.equal(await page.evaluate(() => window.floraModule._flora_test_step(
          1766000000000, 379, 201, 6, 12, 16)), 0);
        assert.equal(await page.evaluate(() => window.floraModule._flora_test_step(
          1766000002800, 379, 201, 0, 12, 16)), 0);
        if (name === names.dragon) {
          await page.screenshot({path: path.join(captures, `${engine}-opening.png`)});
        }
        await checkWordmark(page, name);
        // The studio instructions below the description intentionally differ.
        const bottom = await page.locator('#canvas').evaluate(canvas =>
          canvas.closest('h3').nextElementSibling.getBoundingClientRect().bottom);
        return page.screenshot({clip: {x: 0, y: 0, width: 1024, height: Math.floor(bottom)}});
      };
      const original = await still(names.original);
      const before = await still(names.dragon);
      assert.deepEqual(before, original, `${engine}: only the wordmark may differ in the opening frame`);
      await verifyOutlines(page);
      await verifyClickMorph(page);
      await verifyHorizontalMotion(page);
      await verifyRotation(page);

      await open(page, names.dragon);
      await verifyTrace(page);
      const paragraph = page.locator('#flora-description');
      const box = await paragraph.boundingBox();
      const originalText = await paragraph.textContent();
      const instructions = page.locator('#flora-instructions');
      const instructionsBox = await instructions.boundingBox();
      const instructionText = await instructions.textContent();
      assert.match(instructionText, /Hold.*incision.*Release to fill.*Scroll/i);
      const note = page.locator('#flora-restoration');
      const noteBox = await note.boundingBox();
      const noteText = await note.textContent();
      const link = note.getByRole('link', {name: 'Original page'});
      const flower = page.locator('#canvas');
      const frame = await flower.boundingBox();
      assert.equal(Math.round(frame.width), 480);
      assert.equal(Math.round(frame.height), 480);
      assert.equal(await flower.evaluate(node => node.width), 400);
      const scale = frame.width / 400;
      const cx = frame.x + frame.width / 2, cy = frame.y + frame.height / 2;
      await page.mouse.move(frame.x + 350 * scale, cy);
      await page.waitForFunction(() => Math.abs(window.floraModule._flora_state(2) - 350) <= 1 &&
        Math.abs(window.floraModule._flora_state(3) - 200) <= 1);
      await flower.click();
      await page.waitForFunction(() => window.floraModule._flora_state(1) === 1);
      assert.equal(await page.locator('#flora-dragon').count(), 0, 'A click must stay in the applet');
      await page.evaluate(() => {
        window.drags = 0;
        window.addEventListener('dragstart', () => ++window.drags);
        // Inspect the same zero-delta frame geometry consumed by the renderer.
        window.studioFrame = () => {
          const module = window.floraModule;
          let at = module._flora_dragon_frame(0) / 4;
          const data = module.HEAP32;
          const [word, pair, count, fill, pen] = data.subarray(at, at + 5);
          const solid = data[at + 6];
          at += 7;
          let x = 0, y = 0;
          const hull = [];
          for (let i = 0; i < count; i++) {
            at++;
            const length = data[at++];
            x += data[at] / (256 * count);
            y += data[at + 1] / (256 * count);
            for (let j = 0; j < length; j++) hull.push([data[at++] / 256, data[at++] / 256]);
            at += 2 * solid;
          }
          return {word, pair, count, fill, pen, x, y, hull};
        };
      });
      const state = () => page.evaluate(() => window.studioFrame());
      const overlay = page.locator('#flora-dragon');
      const trace = page.locator('#flora-trace');
      const lower = page.locator('#flora-instructions-trace');
      const last = page.locator('#flora-restoration-trace');
      const visibleTraces = page.locator('.flora-trace:visible');
      await page.mouse.move(cx, cy);
      await page.mouse.down();
      await overlay.waitFor();
      await page.waitForFunction(() => window.studioFrame().fill === 0);
      assert.equal((await state()).word, 0, 'Holding still previews the outline without making a cut');
      await page.mouse.up();
      await page.waitForFunction(() => window.studioFrame().fill === 255);
      assert.equal((await state()).pair, 0, 'Holding still cannot change the pair');
      await page.waitForTimeout(1200);
      assert.deepEqual(await paragraph.boundingBox(), box, 'No reflow during the takeover');
      assert.deepEqual(await instructions.boundingBox(), instructionsBox);
      assert.deepEqual(await note.boundingBox(), noteBox);
      const small = await state();
      assert(small.hull.every(([x, y]) => Math.hypot(x, y) < 200));
      assert(Math.hypot(small.x, small.y) < 1, 'The ring stays on the calendar center');
      await page.waitForTimeout(400);
      assert.notDeepEqual((await state()).hull, small.hull, 'The ring keeps rotating');
      assert.equal(await visibleTraces.count(), 0, 'A small flower cannot alter the text');
      await page.keyboard.press('Space');
      await page.mouse.move(box.x + 6, box.y + 10);
      await page.mouse.down();
      await page.mouse.move(box.x + box.width - 6, box.y + 10, {steps: 8});
      assert((await state()).pen > 1);
      const sample = await page.evaluate(() => {
        const m = window.floraModule;
        return Array.from(new Float32Array(m.HEAP32.buffer, m._flora_dragon_sample(), 16));
      });
      assert(Math.abs(sample[0] * scale + cx - (box.x + box.width - 6)) < 1.1);
      assert(Math.abs(sample[1] * scale + cy - (box.y + 10)) < 1.1);
      assert(sample.every(Number.isFinite) && sample.slice(8).some(Boolean));
      assert.equal(await visibleTraces.count(), 0, 'The incision guide cannot leave a mark');
      await page.mouse.up();
      await page.keyboard.press('Space');
      await page.mouse.move(960, cy);
      await trace.waitFor();
      const first = await readTrace(page);
      assert(first.includes(1), 'First contact must leave a mark');
      assert.equal(await paragraph.textContent(), originalText, 'The accessible text stays intact');
      await page.waitForTimeout(300);
      const second = await readTrace(page);
      assert(first.every((bit, i) => bit <= second[i]), 'Contact persists after the petal moves on');
      await page.screenshot({path: path.join(captures, `${engine}-bite.png`)});

      // Freeze a remote edge to cut the same contour regardless of wall-clock rotation.
      await page.waitForFunction(() => window.studioFrame().hull.some(([x, y]) =>
        x > 250 && x < 480 && Math.abs(y) < 300));
      await page.keyboard.press('Space');
      const large = await state();
      assert(Math.hypot(large.x, large.y) < 1, 'Overflow retains the same pivot');
      const edge = large.hull.find(([x, y]) => x > 230 && x < 480 && Math.abs(y) < 320);
      assert(edge);
      await page.screenshot({path: path.join(captures, `${engine}-overflow.png`)});
      // Sweep a closed square around the chosen vertex, entirely outside the black canvas.
      const x = cx + scale * edge[0], y = cy + scale * edge[1];
      await page.mouse.move(x - 20, y - 20);
      await page.mouse.down();
      for (const [dx, dy] of [[20,-20],[20,20],[-20,20],[-20,-20]]) {
        await page.mouse.move(x + dx, y + dy, {steps: 3});
      }
      const cut = await state();
      assert(cut.word && cut.pen > 1, 'An incision outside the frame edits the live contour');
      await page.keyboard.press('Space');
      await page.waitForFunction(() => window.studioFrame().fill === 0);
      await page.screenshot({path: path.join(captures, `${engine}-cut.png`)});
      await page.waitForTimeout(1600);
      assert.equal((await state()).fill, 0, 'The contour stays open until release');
      await page.mouse.up();
      await page.waitForFunction(() => window.studioFrame().fill === 255);
      assert.equal((await state()).word, cut.word, 'Release fills the same inherited petal');
      await page.screenshot({path: path.join(captures, `${engine}-refill.png`)});
      await page.mouse.wheel(0, -100);
      await page.waitForFunction(before => window.studioFrame().word !== before, cut.word);
      await page.mouse.wheel(0, 100);
      await page.waitForFunction(before => window.studioFrame().word === before, cut.word);
      await page.keyboard.down('Shift');
      await page.mouse.wheel(0, -200);
      await page.keyboard.up('Shift');
      await page.waitForFunction(() => window.studioFrame().count === 15);
      await page.mouse.click(cx, cy, {button: 'right'});
      await page.waitForFunction(() => window.studioFrame().fill === 0);
      await page.mouse.click(cx, cy, {button: 'right'});
      await page.waitForFunction(() => window.studioFrame().fill === 255);
      await page.mouse.move(cx, cy);
      await page.mouse.down({button: 'right'});
      await page.mouse.move(750, cy + 180, {steps: 10});
      await page.mouse.up({button: 'right'});
      const pulled = await state();
      assert.equal(pulled.pair, 0);
      assert(Math.hypot(pulled.x, pulled.y) < 1, 'Pulling the ring keeps its pivot');
      await page.keyboard.press('Space');
      const beforeClick = await state();
      await page.mouse.move(cx, cy);
      await page.mouse.down();
      await page.mouse.move(cx + 2, cy + 1);
      await page.mouse.up();
      assert.equal((await state()).pair, 1);
      assert.deepEqual((await state()).hull, beforeClick.hull, 'The click starts from the incised contour');
      await page.keyboard.press('Space');
      assert.equal((await state()).word, cut.word, 'Click jitter cannot create an incision');
      assert.equal((await state()).fill, 255);
      await page.mouse.down();
      await page.waitForFunction(() => window.studioFrame().fill === 0);
      await page.evaluate(() => window.dispatchEvent(new Event('blur')));
      await page.mouse.up();
      await page.waitForFunction(() => window.studioFrame().fill === 255);
      assert.equal((await state()).pair, 1, 'A cancelled hold is not a click');
      assert.equal(await page.evaluate(() => window.floraModule._flora_state(1)), 1, 'No hidden SDL click');
      assert.equal(await page.evaluate(() => window.drags), 0);
      assert.equal(await page.evaluate(() => String(getSelection())), '');
      await page.mouse.move(1010, 1040);
      await lower.waitFor();
      await last.waitFor();
      assert((await readTrace(page, '#flora-instructions-trace')).includes(1), 'Edges reach the instructions');
      assert((await readTrace(page, '#flora-restoration-trace')).includes(1), 'Edges reach the note');
      assert.equal(await instructions.textContent(), instructionText);
      assert.equal(await note.textContent(), noteText);
      await flower.focus();
      await page.keyboard.press('Tab');
      assert(await link.evaluate(a => a.matches(':focus-visible') && getComputedStyle(a).position === 'relative'),
        'Tab must reveal the original-page link under the trace');
      await page.keyboard.press('Shift+Tab');
      assert(await flower.evaluate(node => node === document.activeElement));
      await link.hover();
      assert.equal(await link.getAttribute('href'), originalURL);
      assert.equal(await link.evaluate(a => getComputedStyle(a).position), 'relative');
      await link.click({trial: true});
      await page.setViewportSize({width: 640, height: 680});
      await page.evaluate(() => document.querySelector('#flora-description').scrollIntoView());
      await page.waitForFunction(() => document.querySelector('#flora-trace').width === 400);
      assert.equal((await flower.boundingBox()).width, 400);
      assert((await readTrace(page)).includes(1), 'The trace survives scrolling and resizing');
      assert((await readTrace(page, '#flora-instructions-trace')).includes(1), 'Instruction trace survives reflow');
      assert((await readTrace(page, '#flora-restoration-trace')).includes(1), 'Note trace survives reflow');
      await page.keyboard.press('Escape');
      assert.equal(await page.locator('#flora-dragon').count(), 0);
      assert.equal(await page.locator('.flora-trace').count(), 0);
      assert.equal(await instructions.textContent(), instructionText);
      assert.equal(await paragraph.textContent(), originalText);
      assert.equal(await note.textContent(), noteText);
      assert.equal(await link.getAttribute('href'), originalURL);
      await flower.scrollIntoViewIfNeeded();
      const reset = await flower.boundingBox();
      await page.mouse.move(reset.x + 380, reset.y + 210);
      await page.mouse.down();
      await page.mouse.move(reset.x + 195, reset.y + 200, {steps: 12});
      await page.mouse.up();
      await overlay.waitFor();
      assert((await state()).word, 'The first drag on the original flower can already incise');
      await page.waitForFunction(() => window.studioFrame().fill === 255);
      await page.waitForTimeout(500);
      assert.equal((await state()).fill, 255, 'A fast stroke cannot leave the flower open');
      await page.keyboard.press('r');
      assert.equal((await state()).word, 0);
      assert.equal((await state()).fill, 255);
      assert.equal(await visibleTraces.count(), 0, 'Reset must clear all contact');
      await page.keyboard.press('Escape');
      await flower.focus();
      await page.keyboard.press('Enter');
      await page.locator('#flora-dragon').waitFor();
      await page.keyboard.press('Escape');
      assert.equal(await page.locator('#flora-dragon').count(), 0);
      await page.setViewportSize({width: 1024, height: 1060});
      await verifyIncisionSounds(page);
      assert.deepEqual(errors, []);
      console.log(`${engine}: scaled opening, click morph, anchored rotation, 2px trace across three paragraphs, link, wrap, outside cut, synchronized audio, release to fill, wheel, pull and reset`);

      if (engine === 'chromium') {
        const mobile = await browser.newContext({viewport: {width: 375, height: 812},
          isMobile: true, hasTouch: true, deviceScaleFactor: 3});
        const touch = await mobile.newPage();
        await touch.addInitScript(observeIncisions);
        await touch.addInitScript(() => {
          if (!navigator.audioSession) Object.defineProperty(navigator, 'audioSession', {value: {type: 'auto'}});
        });
        await open(touch, names.dragon);
        const box = await touch.locator('#canvas').boundingBox();
        const session = await mobile.newCDPSession(touch);
        const tapCenter = () => touch.touchscreen.tap(box.x + box.width / 2, box.y + box.height / 2);
        await tapCenter();
        await touch.waitForFunction(() => window.floraModule._flora_state(1) === 1);
        assert.equal(await touch.locator('#flora-dragon').count(), 0, 'A tap stays in the calendar');
        const mobileState = () => touch.evaluate(() => {
          const m = window.floraModule, at = m._flora_dragon_frame(0) / 4;
          return Array.from(m.HEAP32.subarray(at, at + 5));
        });
        const mobileFill = value => touch.waitForFunction(value => {
          const m = window.floraModule, at = m._flora_dragon_frame(0) / 4;
          return m.HEAP32[at + 3] === value;
        }, value);
        await session.send('Input.dispatchTouchEvent', {
          type: 'touchStart', touchPoints: [{x: box.x + 385, y: box.y + 375}],
        });
        await touch.locator('#flora-dragon').waitFor();
        await mobileFill(0);
        await session.send('Input.dispatchTouchEvent', {
          type: 'touchMove', touchPoints: [{x: box.x + box.width - 385, y: box.y + box.height - 375}],
        });
        await session.send('Input.dispatchTouchEvent', {type: 'touchEnd', touchPoints: []});
        await mobileFill(255);
        const [word] = await mobileState();
        assert(word, 'The touch stroke must cross a petal');
        assert.deepEqual(await mobileState(), [word, 0, 13, 255, 0]);
        await tapCenter();
        assert.deepEqual(await mobileState(), [word, 1, 13, 255, 0], 'Only one preset change per tap');
        await session.send('Input.dispatchTouchEvent', {
          type: 'touchStart', touchPoints: [{x: box.x + 200, y: box.y + 200}],
        });
        await mobileFill(0);
        await session.send('Input.dispatchTouchEvent', {type: 'touchCancel', touchPoints: []});
        await mobileFill(255);
        assert.deepEqual(await mobileState(), [word, 1, 13, 255, 0], 'Cancelling touch restores the fill');
        assertMix(await touch.evaluate(() => window.hits));
        await touch.locator('#flora-trace').waitFor();
        await touch.screenshot({path: path.join(captures, 'chromium-touch.png')});
        await verifyPhoneReach(touch, session);
        await verifyAudioRetry(touch);
        await mobile.close();
        console.log('chromium: touch tap, audio, incision, release, cancellation, trace and vertical reach on eight shapes');
      }
    } finally { await browser.close(); }
  }
} finally {
  await new Promise(resolve => server.close(resolve));
  await rm(scratch, {recursive: true, force: true});
}
