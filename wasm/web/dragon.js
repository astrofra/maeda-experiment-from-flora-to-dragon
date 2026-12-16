const flower = document.querySelector('#canvas');
const description = document.querySelector('#flora-description');
const pixel = 2;
const holdTime = 680;
const quote = '等はいつも小さな鈴をパス入れにつけて、肌身離さず持ち歩いていた。';
const credit = '吉本ばなな『ムーンライト・シャドウ』';
let press, holdTimer, flight;
flower.draggable = false;

// A refilled incision can wind back inside itself. Link the empty spans
// between successive rows so only gaps connected to the outside stay open.
function enclosedSpans() {
  const outside = {neighbors: [], open: true};
  const gaps = [];
  let previous = [];
  function row(crossings, y) {
    const current = [];
    for (let i = 0; i <= crossings.length; i += 2) {
      const left = i === 0 ? -Infinity : Math.ceil(crossings[i - 1]);
      const right = i === crossings.length ? Infinity : Math.ceil(crossings[i]);
      if (left >= right) continue;
      const border = i === 0 || i === crossings.length;
      const region = border ? outside : {neighbors: [], left, right, y, open: false};
      if (!border) gaps.push(region);
      for (const prior of previous) {
        if (prior.right <= left || prior.left >= right || prior.region === region) continue;
        prior.region.neighbors.push(region);
        region.neighbors.push(prior.region);
      }
      current.push({left, right, region});
    }
    previous = current;
  }
  function fill(span) {
    const stack = [outside];
    while (stack.length) {
      for (const neighbor of stack.pop().neighbors) {
        if (neighbor.open) continue;
        neighbor.open = true;
        stack.push(neighbor);
      }
    }
    for (const gap of gaps) {
      if (!gap.open) span(gap.y, gap.left, gap.right);
    }
  }
  return {row, fill};
}

function rasterize(vertices, width, height, solid, paintSpan) {
  const crossings = [];
  let top = Infinity, bottom = -Infinity;
  for (let i = 1; i < vertices.length; i += 2) {
    top = Math.min(top, vertices[i]);
    bottom = Math.max(bottom, vertices[i]);
  }
  if (top >= height || bottom < 0) return;
  function span(y, left, right) {
    if (y < 0 || y >= height) return;
    const from = Math.max(0, Math.ceil(left));
    const to = Math.min(width, Math.ceil(right));
    if (from < to) paintSpan(y * width + from, y * width + to);
  }
  // Resolve connectivity on the entire outline, including offscreen gaps.
  const holes = solid ? enclosedSpans() : null;
  const start = solid ? top - 1 : Math.max(0, top);
  const end = solid ? bottom + 1 : Math.min(height, bottom);
  for (let y = start; y < end; y++) {
    crossings.length = 0;
    for (let i = 0, j = vertices.length - 2; i < vertices.length; j = i, i += 2) {
      const a = vertices[j + 1], b = vertices[i + 1];
      if ((a <= y) === (b <= y)) continue;
      crossings.push(vertices[j] + (y - a) * (vertices[i] - vertices[j]) / (b - a));
    }
    crossings.sort((a, b) => a - b);
    if (holes) holes.row(crossings, y);
    for (let i = 1; i < crossings.length; i += 2) {
      span(y, crossings[i - 1], crossings[i]);
    }
  }
  if (holes) holes.fill(span);
}

class TextMask {
  constructor() {
    this.image = document.createElement('canvas');
    this.context = this.image.getContext('2d');
    this.width = 0;
    this.height = 0;
    this.cells = new Uint8Array();
    this.covered = 0;
    this.originalText = description.firstChild;
    this.english = document.createElement('span');
    this.japanese = document.createElement('span');
    this.japanese.lang = 'ja';
    this.japanese.className = 'flora-japanese';
    const cite = document.createElement('cite');
    cite.textContent = credit;
    this.japanese.append(quote, cite);
    this.japanese.hidden = true;
    description.prepend(this.english);
    this.english.append(this.originalText);
    description.append(this.japanese);
    description.classList.add('flora-bitten');
  }

  resize(rect) {
    const width = Math.ceil(rect.width / pixel), height = Math.ceil(rect.height / pixel);
    if (width === this.width && height === this.height) return;
    const cells = new Uint8Array(width * height);
    if (this.covered) {
      for (let y = 0; y < height; y++) {
        const row = Math.floor(y / height * this.height) * this.width;
        for (let x = 0; x < width; x++) {
          cells[y * width + x] = this.cells[row + Math.floor(x / width * this.width)];
        }
      }
    }
    this.cells = cells;
    this.covered = cells.reduce((sum, bit) => sum + bit, 0);
    this.width = this.image.width = width;
    this.height = this.image.height = height;
    if (this.covered) this.paint();
  }

  contact(pixels, width, height) {
    const rect = description.getBoundingClientRect();
    this.resize(rect);
    if (this.covered === this.cells.length) return;
    const left = Math.round(rect.left / pixel), top = Math.round(rect.top / pixel);
    const previous = this.covered;
    const endX = Math.min(this.width, width - left);
    const endY = Math.min(this.height, height - top);
    // Only the live petals have been drawn at this point. Neither the cut
    // guide nor a fading afterimage can write into the paragraph.
    for (let y = Math.max(0, -top); y < endY; y++) {
      const row = (y + top) * width + left;
      for (let x = Math.max(0, -left); x < endX; x++) {
        const index = y * this.width + x;
        if (this.cells[index] || !pixels[row + x]) continue;
        this.cells[index] = 1;
        ++this.covered;
      }
    }
    if (this.covered !== previous) {
      this.paint();
      this.japanese.hidden = false;
    }
  }

  paint() {
    const image = this.context.createImageData(this.width, this.height);
    const size = `${this.width * pixel}px ${this.height * pixel}px`;
    for (const [layer, bit] of [[this.japanese, 1], [this.english, 0]]) {
      for (let i = 0; i < this.cells.length; i++) image.data[4 * i + 3] = this.cells[i] === bit ? 255 : 0;
      this.context.putImageData(image, 0, 0);
      layer.style.maskImage = `url("${this.image.toDataURL()}")`;
      layer.style.maskSize = size;
    }
  }

  reset() {
    this.english.replaceWith(this.originalText);
    this.japanese.remove();
    description.classList.remove('flora-bitten');
  }
}

// Coordinates in the WASM frame are relative to the center of the calendar.
// Only the field for free movement is normalized to the whole page. A cut
// always uses the same physical coordinates as the displayed polygon.
function pivot() {
  const box = flower.getBoundingClientRect();
  return {x: box.left + box.width / 2, y: box.top + box.height / 2};
}

function fieldPosition(x, y, center) {
  // Keep the seam within reach of the frame on wide displays, with the
  // extreme settings at the actual edges of the page.
  function axis(value, origin, extent) {
    const radius = Math.max(1, value < 0 ? origin : extent - origin);
    return 480 * value / radius * (480 + radius) / (480 + Math.abs(value));
  }
  const page = document.scrollingElement;
  return [axis(x - center.x, center.x + scrollX, page.scrollWidth),
          axis(y - center.y, center.y + scrollY, page.scrollHeight)];
}

function line(vertices, width, height, pixels, color, behind = false) {
  for (let i = 2; i < vertices.length; i += 2) {
    const x = vertices[i - 2], y = vertices[i - 1];
    const dx = vertices[i] - x, dy = vertices[i + 1] - y;
    const steps = Math.max(1, Math.abs(dx), Math.abs(dy));
    for (let j = 0; j <= steps; j++) {
      const px = Math.round(x + j * dx / steps), py = Math.round(y + j * dy / steps);
      if (px < 0 || py < 0 || px >= width || py >= height) continue;
      const index = py * width + px;
      if (!behind || !pixels[index]) pixels[index] = color;
    }
  }
}

function draw(now) {
  const scene = flight;
  const {overlay, context, module, mask} = scene;
  const dt = scene.paused ? 0 : Math.min(.05, Math.max(0, (now - scene.last) / 1000));
  scene.last = now;
  const center = pivot();
  const width = Math.ceil(innerWidth / pixel);
  const height = Math.ceil(innerHeight / pixel);
  if (!scene.image || overlay.width !== width || overlay.height !== height) {
    overlay.width = width;
    overlay.height = height;
    overlay.style.width = `${width * pixel}px`;
    overlay.style.height = `${height * pixel}px`;
    scene.image = context.createImageData(width, height);
    scene.pixels = new Uint32Array(scene.image.data.buffer);
  }

  const address = module._flora_dragon_frame(dt) / 4;
  const data = module.HEAP32;
  // Header followed by live petals, the pen and the studio's echoes.
  const inherited = data[address] !== 0;
  const copies = data[address + 2], fill = data[address + 3];
  const strokeLength = data[address + 4], echoCount = data[address + 5];
  let at = address + 6;
  function vertices(count) {
    const points = new Int32Array(2 * count);
    for (let i = 0; i < points.length; i += 2) {
      points[i] = Math.floor((center.x + data[at++]) / pixel);
      points[i + 1] = Math.floor((center.y + data[at++]) / pixel);
    }
    return points;
  }

  const pixels = scene.pixels;
  function petals(count, opacity, interior, behind = false) {
    for (let i = 0; i < count; i++) {
      const rgb = data[at++];
      const color = ((rgb & 255) << 16) | (rgb & 65280) | (rgb >>> 16);
      const points = vertices(data[at++]);
      if (interior) {
        const ink = (interior << 24) | color;
        rasterize(points, width, height, inherited, (from, to) => pixels.fill(ink, from, to));
      }
      line(points, width, height, pixels, (opacity << 24) | color, behind);
    }
  }

  pixels.fill(0);
  petals(copies, 255, fill);
  mask.contact(pixels, width, height);
  if (strokeLength > 1) line(vertices(strokeLength), width, height, pixels, 0xce598cff);
  else at += 2 * strokeLength;

  for (let i = 0; i < echoCount; i++) {
    const opacity = data[at++], count = data[at++];
    petals(count, opacity, 0, true);
  }
  context.putImageData(scene.image, 0, 0);
  scene.animation = requestAnimationFrame(draw);
}

function activate() {
  if (flight || flower.dataset.state !== 'ready') return;
  const overlay = document.createElement('canvas');
  overlay.id = 'flora-dragon';
  overlay.setAttribute('aria-hidden', 'true');
  overlay.draggable = false;
  document.body.append(overlay);
  document.documentElement.classList.add('flora-live');
  flight = {
    overlay, context: overlay.getContext('2d'), mask: new TextMask(), module: window.floraModule,
    last: performance.now(), paused: false,
  };
  const center = pivot();
  // Keyboard entry starts at the green seam, near u = 1.39.
  const start = press ? fieldPosition(press.x, press.y, center) : [220, 0];
  flight.module._flora_dragon_enter(1, ...start);
  draw(flight.last);
}

function endPress(event) {
  if (!press || (event && press.id !== event.pointerId)) return;
  const gesture = press;
  press = undefined;
  clearTimeout(holdTimer);
  if (flight && gesture.started) {
    if (event?.type === 'pointerup') {
      const center = pivot();
      flight.module._flora_dragon_release(event.clientX - center.x, event.clientY - center.y, gesture.secondary);
    } else flight.module._flora_dragon_cancel();
  }
  if (flower.hasPointerCapture(gesture.id)) flower.releasePointerCapture(gesture.id);
}

function land() {
  endPress();
  if (!flight) return;
  cancelAnimationFrame(flight.animation);
  flight.module._flora_dragon_enter(0, 0, 0);
  flight.overlay.remove();
  flight.mask.reset();
  document.documentElement.classList.remove('flora-live');
  flight = undefined;
}

function beginGesture() {
  activate();
  const center = pivot();
  flight.module._flora_dragon_press(press.x - center.x, press.y - center.y, press.secondary);
  press.started = true;
}

window.addEventListener('pointerdown', event => {
  if (press || !event.isPrimary || (event.button !== 0 && event.button !== 2)) return;
  if (flower.dataset.state !== 'ready' || (!flight && event.target !== flower) || event.target.closest('a')) return;
  const secondary = event.button === 2 || event.ctrlKey;
  press = {id: event.pointerId, x: event.clientX, y: event.clientY, secondary, started: false};
  flower.setPointerCapture(event.pointerId);
  if (flight || secondary) {
    event.preventDefault();
    beginGesture();
  } else {
    // A quick click still goes to SDL. The first drag can already cut the
    // calendar, and a stationary hold enters the studio without a pair change.
    holdTimer = setTimeout(activate, holdTime);
  }
}, true);

window.addEventListener('pointermove', event => {
  if (!event.isPrimary || (!flight && !press)) return;
  if (press && press.id !== event.pointerId) return;
  if (press && !press.started) {
    if (Math.hypot(event.clientX - press.x, event.clientY - press.y) < 4) return;
    clearTimeout(holdTimer);
    beginGesture();
  }
  const center = pivot();
  if (press) flight.module._flora_dragon_move(event.clientX - center.x, event.clientY - center.y);
  else flight.module._flora_dragon_move(...fieldPosition(event.clientX, event.clientY, center));
}, true);

for (const name of ['pointerup', 'pointercancel', 'lostpointercapture']) {
  window.addEventListener(name, endPress, true);
}
window.addEventListener('blur', () => endPress());
document.addEventListener('visibilitychange', () => {
  if (document.hidden) endPress();
});
for (const name of ['dragstart', 'selectstart', 'contextmenu']) {
  window.addEventListener(name, event => {
    if (event.target === flower || press || (flight && !event.target.closest?.('a'))) event.preventDefault();
  }, true);
}

window.addEventListener('keydown', event => {
  if (event.repeat || event.metaKey || event.ctrlKey || event.altKey) return;
  if (event.key === 'Enter' && event.target === flower) activate();
  if (event.key === 'Escape') land();
  if (!flight) return;
  if (event.code === 'Space') {
    event.preventDefault();
    flight.paused = !flight.paused;
  }
  if (event.key.toLowerCase() === 'r') {
    endPress();
    flight.module._flora_dragon_reset();
    flight.mask.reset();
    flight.mask = new TextMask();
    flight.paused = false;
  }
}, true);

window.addEventListener('wheel', event => {
  if (!flight || event.ctrlKey || event.metaKey || event.altKey) return;
  event.preventDefault();
  const delta = event.shiftKey && event.deltaY === 0 ? event.deltaX : event.deltaY;
  const step = event.deltaMode === 1 ? 3 : event.deltaMode === 2 ? 1 : 100;
  flight.module._flora_dragon_wheel(-delta / step, event.shiftKey);
}, {capture: true, passive: false});
