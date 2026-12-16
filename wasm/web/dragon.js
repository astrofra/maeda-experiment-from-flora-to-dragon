const flower = document.querySelector('#canvas');
const description = document.querySelector('#flora-description');
const pixel = 2;
const holdTime = 680;
const quote = '等はいつも小さな鈴をパス入れにつけて、肌身離さず持ち歩いていた。';
const credit = '吉本ばなな『ムーンライト・シャドウ』';
const bitePeriod = 1.36;
// Cross each printed line in a different direction, starting a little in from the margin.
const route = [
  [.23, .19], [.48, .30], [.73, .20], [.92, .36],
  [.80, .72], [.56, .61], [.32, .76], [.09, .66],
  [.07, .27], [.31, .49], [.61, .45], [.92, .67],
  [.75, .88], [.48, .86], [.22, .89], [.07, .88],
];
let press, holdTimer, flight;

const clamp = (x, min, max) => Math.min(max, Math.max(min, x));
function ease(value) {
  const t = clamp(value, 0, 1);
  return t * t * (3 - 2 * t);
}

// Even-odd fill on cell centers, for both the folded petals and the bite.
function rasterize(vertices, width, height, paintSpan) {
  const crossings = [];
  let top = height, bottom = 0;
  for (let i = 1; i < vertices.length; i += 2) {
    top = Math.min(top, vertices[i]);
    bottom = Math.max(bottom, vertices[i]);
  }
  for (let y = Math.max(0, Math.ceil(top - .5)); y < Math.min(height, Math.ceil(bottom - .5)); y++) {
    const scan = y + .5;
    crossings.length = 0;
    for (let i = 0, j = vertices.length - 2; i < vertices.length; j = i, i += 2) {
      const a = vertices[j + 1], b = vertices[i + 1];
      if ((a <= scan) === (b <= scan)) continue;
      crossings.push(vertices[j] + (scan - a) * (vertices[i] - vertices[j]) / (b - a));
    }
    crossings.sort((a, b) => a - b);
    for (let i = 1; i < crossings.length; i += 2) {
      const from = Math.max(0, Math.ceil(crossings[i - 1] - .5));
      const to = Math.min(width, Math.ceil(crossings[i] - .5));
      if (from < to) paintSpan(y * width + from, y * width + to);
    }
  }
}

class TextMask {
  constructor() {
    this.image = document.createElement('canvas');
    this.context = this.image.getContext('2d');
    this.width = 0;
    this.height = 0;
    this.cells = new Uint8Array();
    this.bites = 0;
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
    if (this.bites) {
      for (let y = 0; y < height; y++) {
        const row = Math.floor(y / height * this.height) * this.width;
        for (let x = 0; x < width; x++) {
          cells[y * width + x] = this.cells[row + Math.floor(x / width * this.width)];
        }
      }
    }
    this.cells = cells;
    this.width = this.image.width = width;
    this.height = this.image.height = height;
    if (this.bites) this.paint();
  }

  bite(mouth, rect) {
    const polygon = mouth.map((value, i) => (value - (i % 2 ? rect.top : rect.left)) / pixel);
    let changed = false;
    rasterize(polygon, this.width, this.height, (from, to) => {
      for (let i = from; i < to; i++) {
        if (this.cells[i]) continue;
        this.cells[i] = 1;
        changed = true;
      }
    });
    if (changed) {
      ++this.bites;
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

  nextFragment() {
    const index = this.cells.indexOf(0);
    if (index < 0) return null;
    return [((index % this.width) + .5) / this.width, (Math.floor(index / this.width) + .5) / this.height];
  }

  reset() {
    this.english.replaceWith(this.originalText);
    this.japanese.remove();
    description.classList.remove('flora-bitten');
  }
}

function cancelPress() {
  clearTimeout(holdTimer);
  press = undefined;
}

function escapeFrame() {
  if (flight || flower.dataset.state !== 'ready') return;
  const overlay = document.createElement('canvas');
  overlay.id = 'flora-dragon';
  overlay.setAttribute('aria-hidden', 'true');
  document.body.append(overlay);
  const rect = flower.getBoundingClientRect();
  flight = {
    overlay, context: overlay.getContext('2d'), mask: new TextMask(), module: window.floraModule,
    elapsed: 0, last: performance.now(), phase: 0, u: 1.39, targetU: 1.39, angle: 0,
    x: rect.left + rect.width / 2 + scrollX, y: rect.top + rect.height / 2 + scrollY,
    turn: -1, courseTurn: -1,
  };
  flight.module._flora_dragon_enter(1);
  flight.animation = requestAnimationFrame(draw);
}

function land() {
  cancelPress();
  if (!flight) return;
  cancelAnimationFrame(flight.animation);
  flight.module._flora_dragon_enter(0);
  flight.overlay.remove();
  flight.mask.reset();
  flight = undefined;
}

function draw(now) {
  const scene = flight;
  const {overlay, context, module, mask} = scene;
  const dt = clamp((now - scene.last) / 1000, 0, .05);
  scene.last = now;
  scene.elapsed += dt;
  const elapsed = scene.elapsed;
  const growth = ease(elapsed / 1.36);
  const rect = description.getBoundingClientRect();
  mask.resize(rect);
  if (!scene.looked && elapsed > 1.65 && !scene.steer) {
    scene.looked = true;
    if (rect.bottom > document.documentElement.clientHeight - 12) {
      description.scrollIntoView({block: 'nearest', inline: 'nearest', behavior: 'smooth'});
    }
  }

  const step = Math.max(0, (elapsed - 1.78) / bitePeriod);
  const turn = Math.floor(step), phase = step - turn;
  const opening = ease((phase - .10) / .34) * (1 - ease((phase - .57) / .19));
  const jaw = -8 + 34 * opening;
  scene.u += (scene.targetU - scene.u) * (1 - Math.exp(-8 * dt));
  const address = module._flora_dragon_profile(elapsed, growth, scene.u, jaw) / 4;
  const data = module.HEAP32.subarray(address, address + module._flora_dragon_profile_size());

  if (scene.courseTurn !== turn) {
    scene.courseTurn = turn;
    scene.previousTarget = scene.target || route[0];
    scene.target = route[turn] || mask.nextFragment() || route[turn % route.length];
  }
  const [col, row] = scene.target;
  const previous = scene.previousTarget;
  const stepAlong = turn === 0 ? 1 : ease(phase / .30);
  const courseX = previous[0] + (col - previous[0]) * stepAlong;
  const courseY = previous[1] + (row - previous[1]) * stepAlong;
  const pointX = scene.steer ? scene.steer.x : rect.left + scrollX + rect.width * courseX;
  const pointY = scene.steer ? scene.steer.y : rect.top + scrollY + rect.height * courseY;
  const angle = scene.steer ? scene.steer.angle : -.28 * (1 - opening) - .10 * Math.sin(turn * 1.7);
  const angleDiff = Math.atan2(Math.sin(angle - scene.angle), Math.cos(angle - scene.angle));
  scene.angle += angleDiff * (1 - Math.exp(-6 * dt)) * growth;
  const c = Math.cos(scene.angle), s = Math.sin(scene.angle);
  const scale = 1 + .11 * growth * opening;
  // Follow the midpoint of the two lip tips, rather than the root of the flower.
  const lipX = -(data[2] + data[6]) / 2, lipY = (data[3] + data[7]) / 2;
  const reach = 45 * (1 - ease(phase / .35));
  const wantedX = pointX - scale * (lipX * c - lipY * s) + reach;
  const wantedY = pointY - scale * (lipX * s + lipY * c);
  const pursuit = (1 - Math.exp(-8 * dt)) * ease((elapsed - .65) / 1.25);
  scene.x += (wantedX - scene.x) * pursuit;
  scene.y += (wantedY - scene.y) * pursuit;
  const x = scene.x - scrollX, y = scene.y - scrollY;

  function project(start, count, cell) {
    const vertices = new Float64Array(count * 2);
    for (let i = 0; i < count; i++) {
      const px = -scale * data[start + 2 * i], py = scale * data[start + 2 * i + 1];
      vertices[2 * i] = (x + px * c - py * s) / cell;
      vertices[2 * i + 1] = (y + px * s + py * c) / cell;
    }
    return vertices;
  }

  const width = Math.ceil(document.documentElement.clientWidth / pixel);
  const height = Math.ceil(document.documentElement.clientHeight / pixel);
  if (!scene.image || overlay.width !== width || overlay.height !== height) {
    overlay.width = width;
    overlay.height = height;
    overlay.style.width = `${width * pixel}px`;
    overlay.style.height = `${height * pixel}px`;
    scene.image = context.createImageData(width, height);
    scene.pixels = new Uint32Array(scene.image.data.buffer);
  }
  scene.pixels.fill(0);
  for (let i = 8; i < data.length;) {
    const count = data[i++], rgb = data[i++];
    const rgba = 0xff000000 | ((rgb & 255) << 16) | (rgb & 65280) | (rgb >>> 16);
    rasterize(project(i, count, pixel), width, height, (from, to) => scene.pixels.fill(rgba, from, to));
    i += count * 2;
  }
  context.putImageData(scene.image, 0, 0);

  if (phase >= .45 && phase <= .59) {
    const mouth = project(0, 4, 1);
    // Keep the open mouth in page coordinates as the jaws close and the page scrolls.
    scene.imprint = mouth.map((value, i) => value + (i % 2 ? scrollY : scrollX));
  }
  if (phase >= .75 && scene.turn !== turn && scene.imprint) {
    const mouth = scene.imprint.map((value, i) => value - (i % 2 ? scrollY : scrollX));
    mask.bite(mouth, rect);
    scene.turn = turn;
    scene.imprint = undefined;
  }
  scene.animation = requestAnimationFrame(draw);
}

window.addEventListener('pointerdown', event => {
  if (!event.isPrimary || event.button !== 0 || (!flight && event.target !== flower)) return;
  if (event.target.closest('a')) return;
  press = {id: event.pointerId, x: event.pageX, y: event.pageY};
  if (!flight) holdTimer = setTimeout(escapeFrame, holdTime);
});
window.addEventListener('pointermove', event => {
  if (press?.id !== event.pointerId) return;
  if (Math.hypot(event.pageX - press.x, event.pageY - press.y) < 8) return;
  if (!flight) return;
  const angle = Math.atan2(flight.y - event.pageY, flight.x - event.pageX);
  flight.steer = {x: event.pageX, y: event.pageY, angle};
});
for (const name of ['pointerup', 'pointercancel']) {
  window.addEventListener(name, event => {
    if (press?.id !== event.pointerId) return;
    cancelPress();
    if (flight) flight.steer = undefined;
  });
}
window.addEventListener('blur', () => {
  cancelPress();
  if (flight) flight.steer = undefined;
});
flower.addEventListener('keydown', event => {
  if (event.key === 'Enter' && !event.repeat) escapeFrame();
});
window.addEventListener('keydown', event => {
  if (event.key === 'Escape' && (flight || press)) land();
});
flower.addEventListener('wheel', event => {
  if (!flight || event.ctrlKey) return;
  event.preventDefault();
  const delta = event.deltaY * (event.deltaMode === 1 ? 16 : event.deltaMode === 2 ? 400 : 1);
  flight.targetU = clamp(flight.targetU + delta * .0007, 1.20, 1.60);
}, {passive: false});
