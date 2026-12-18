import {MemoryTrace, recordSize} from './trace.js';
import {enableSound, playIncision, stopSound, suspendSound} from './incision.js';

const flower = document.querySelector('#canvas');
const textAreas = document.querySelectorAll('.flora-trace-area');
const pixel = 2;
const holdTime = 400;
const dragThreshold = 4;
let press, holdTimer, flight;
flower.draggable = false;

// Sample the continuous polygon at pixel centers. The WASM studio has
// already resolved any enclosed loops in the unrotated petal.
const scanlines = [];
export function rasterize(vertices, width, height, paintSpan) {
  let top = height, bottom = 0;
  for (let i = 0, j = vertices.length - 2; i < vertices.length; j = i, i += 2) {
    const x = vertices[j], y = vertices[j + 1];
    const endX = vertices[i], endY = vertices[i + 1];
    const start = Math.max(0, Math.ceil(Math.min(y, endY) - .5));
    const end = Math.min(height, Math.ceil(Math.max(y, endY) - .5));
    if (start >= end) continue;
    top = Math.min(top, start);
    bottom = Math.max(bottom, end);
    const slope = (endX - x) / (endY - y);
    for (let row = start; row < end; row++) {
      (scanlines[row] ??= []).push(x + (row + .5 - y) * slope);
    }
  }
  for (let y = top; y < bottom; y++) {
    const crossings = scanlines[y];
    if (!crossings?.length) continue;
    crossings.sort((a, b) => a - b);
    for (let i = 1; i < crossings.length; i += 2) {
      const from = Math.max(0, Math.ceil(crossings[i - 1] - .5));
      const to = Math.min(width, Math.ceil(crossings[i] - .5));
      if (from < to) paintSpan(y * width + from, y * width + to);
    }
    crossings.length = 0;
  }
}

// The studio works in calendar pixels. Convert both drawing and cuts
// around the same center, even when the displayed calendar is enlarged.
function pivot() {
  const box = flower.getBoundingClientRect();
  return {x: box.left + box.width / 2, y: box.top + box.height / 2, scale: box.width / flower.width};
}

function penPosition(x, y, center) {
  return [(x - center.x) / center.scale, (y - center.y) / center.scale];
}

function pageRadius(center) {
  const bottom = textAreas[textAreas.length - 1].getBoundingClientRect().bottom;
  return (bottom - center.y) / center.scale;
}

function fieldPosition(x, y, center) {
  // Keep the seam within reach of the frame on wide displays, with the
  // extreme settings at the actual edges of the page.
  function axis(value, origin, extent) {
    const radius = Math.max(1, value < 0 ? origin : extent - origin);
    const half = 480 * center.scale;
    return 480 * value / radius * (half + radius) / (half + Math.abs(value));
  }
  const page = document.scrollingElement;
  // On a phone the layout viewport can extend far below the last paragraph.
  const dy = y - center.y;
  const depth = flight.radius * center.scale;
  return [axis(x - center.x, center.x + scrollX, page.scrollWidth),
          dy > 0 ? axis(Math.min(dy, depth), 0, depth) : axis(dy, center.y + scrollY, page.scrollHeight)];
}

function line(vertices, width, height, pixels, color, behind = false, edges = null) {
  for (let i = 2; i < vertices.length; i += 2) {
    const x = vertices[i - 2], y = vertices[i - 1];
    const dx = vertices[i] - x, dy = vertices[i + 1] - y;
    // Sample along the dominant axis, retaining subpixel positions
    // until the very last step. Keep the original one-cell hard stroke.
    const horizontal = Math.abs(dx) >= Math.abs(dy);
    const start = horizontal ? x : y, delta = horizontal ? dx : dy;
    const lo = Math.max(0, Math.floor(Math.min(start, start + delta)));
    const hi = Math.min((horizontal ? width : height) - 1, Math.floor(Math.max(start, start + delta)));
    for (let j = lo; j <= hi; j++) {
      const t = delta ? Math.max(0, Math.min(1, (j + .5 - start) / delta)) : 0;
      const px = horizontal ? j : Math.floor(x + dx * t);
      const py = horizontal ? Math.floor(y + dy * t) : j;
      if (px < 0 || py < 0 || px >= width || py >= height) continue;
      const index = py * width + px;
      if (!behind || !pixels[index]) pixels[index] = color;
      if (edges) edges[index] = 1;
    }
  }
}

function draw(now) {
  const scene = flight;
  const {overlay, context, module, trace} = scene;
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
    scene.edges = new Uint8Array(width * height);
  }

  const address = module._flora_dragon_frame(dt) / 4;
  const data = module.HEAP32;
  // Header followed by live petals, the pen and the studio's echoes.
  const copies = data[address + 2], fill = data[address + 3];
  const strokeLength = data[address + 4], echoCount = data[address + 5];
  const solidCount = data[address + 6];
  let at = address + 7;
  const unit = center.scale / (256 * pixel);
  function vertices(count) {
    const points = new Float64Array(2 * count);
    for (let i = 0; i < points.length; i += 2) {
      points[i] = center.x / pixel + unit * data[at++];
      points[i + 1] = center.y / pixel + unit * data[at++];
    }
    return points;
  }

  const {pixels, edges} = scene;
  function petals(count, opacity, interior, behind = false) {
    for (let i = 0; i < count; i++) {
      const rgb = data[at++];
      const color = ((rgb & 255) << 16) | (rgb & 65280) | (rgb >>> 16);
      const points = vertices(data[at++]);
      const boundary = !behind && solidCount ? vertices(solidCount) : points;
      if (interior) {
        const ink = (interior << 24) | color;
        rasterize(boundary, width, height, (from, to) => {
          pixels.fill(ink, from, to);
          // A nearer petal can hide an earlier outline in this frame.
          edges.fill(0, from, to);
        });
      }
      line(points, width, height, pixels, (opacity << 24) | color, behind, behind ? null : edges);
    }
  }

  pixels.fill(0);
  edges.fill(0);
  petals(copies, 255, fill);
  // Only visible live outlines count, before the incision guide and echoes.
  const bytes = new Uint8Array(data.buffer, module._flora_dragon_sample(), recordSize);
  trace.contact(edges, width, pixel, bytes, dt);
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
    overlay, context: overlay.getContext('2d'), trace: new MemoryTrace(...textAreas),
    module: window.floraModule,
    last: performance.now(), paused: false,
  };
  const center = pivot();
  flight.radius = pageRadius(center);
  // Keyboard entry starts at the green seam, near u = 1.39.
  const start = press ? fieldPosition(press.x, press.y, center) : [220, 0];
  flight.module._flora_dragon_enter(1, ...start);
  flight.module._flora_dragon_page_radius(flight.radius);
  flight.resize = new ResizeObserver(() => {
    if (!flight) return;
    flight.radius = pageRadius(pivot());
    flight.module._flora_dragon_page_radius(flight.radius);
  });
  for (const element of [flower, ...textAreas]) flight.resize.observe(element);
  draw(flight.last);
}

function strokeSegment(gesture, event, center, releasing) {
  const moved = gesture.dragged || gesture.secondary;
  const point = penPosition(moved ? event.clientX : gesture.x, moved ? event.clientY : gesture.y, center);
  const cut = releasing ? flight.module._flora_dragon_release(...point, gesture.secondary)
                        : flight.module._flora_dragon_move(...point);
  // Touch has no hover phase. After testing the real stroke against the
  // displayed contour, let the same finger steer the next frame as well.
  if (gesture.dragged && !gesture.secondary && event.pointerType === 'touch') {
    flight.module._flora_dragon_steer(...fieldPosition(event.clientX, event.clientY, center));
  }
  if (cut) {
    const last = gesture.last;
    const distance = Math.hypot(event.clientX - last.clientX, event.clientY - last.clientY) / center.scale;
    // A stationary hold before the first segment is not part of its speed.
    const elapsed = event.timeStamp - last.timeStamp;
    const ms = last.type === 'pointerdown' && elapsed >= holdTime ? 50 : Math.max(4, elapsed);
    playIncision(distance * 1000 / ms);
  }
  gesture.last = event;
}

function endPress(event) {
  if (!press || (event && press.id !== event.pointerId)) return;
  const gesture = press;
  const released = event?.type === 'pointerup';
  if (released && !gesture.secondary) {
    if (event.pointerType === 'touch') enableSound(true);
    // Some devices send the last motion only with pointerup.
    trackDrag(event);
    if (!gesture.started && event.timeStamp - gesture.time >= holdTime) beginGesture();
  }
  press = undefined;
  clearTimeout(holdTimer);
  if (flight && gesture.started) {
    if (released) strokeSegment(gesture, event, pivot(), true);
    else flight.module._flora_dragon_cancel();
  } else if (flight && released) {
    flight.module._flora_dragon_next_pair();
  }
  if (flower.hasPointerCapture(gesture.id)) flower.releasePointerCapture(gesture.id);
}

function land() {
  endPress();
  stopSound();
  if (!flight) return;
  cancelAnimationFrame(flight.animation);
  flight.resize.disconnect();
  flight.module._flora_dragon_enter(0, 0, 0);
  flight.overlay.remove();
  flight.trace.reset();
  document.documentElement.classList.remove('flora-live');
  flight = undefined;
}

function beginGesture() {
  clearTimeout(holdTimer);
  activate();
  const center = pivot();
  flight.module._flora_dragon_press(...penPosition(press.x, press.y, center), press.secondary);
  press.started = true;
}

function trackDrag(event) {
  if (press.dragged || Math.hypot(event.clientX - press.x, event.clientY - press.y) < dragThreshold) return;
  press.dragged = true;
  if (!press.started) beginGesture();
}

// Some Safari versions only unlock Web Audio from a native touch event.
// The pointer handlers still own all drawing and hit detection.
for (const name of ['touchstart', 'touchend']) {
  window.addEventListener(name, event => {
    if (flower.dataset.state === 'ready' && (flight || event.target === flower) &&
        !event.target.closest?.('a, #flora-audio')) enableSound(true);
  }, {capture: true, passive: true});
}

window.addEventListener('pointerdown', event => {
  if (press || !event.isPrimary || (event.button !== 0 && event.button !== 2)) return;
  if (flower.dataset.state !== 'ready' || (!flight && event.target !== flower) ||
      event.target.closest('a, #flora-audio')) return;
  const secondary = event.button === 2 || event.ctrlKey;
  press = {id: event.pointerId, x: event.clientX, y: event.clientY, time: event.timeStamp,
    secondary, started: false, dragged: false, last: event};
  flower.setPointerCapture(event.pointerId);
  // The calendar still receives short clicks. A drag starts at the press
  // point immediately, while a stationary hold previews the incision.
  if (flight || secondary) event.preventDefault();
  if (secondary) beginGesture();
  else {
    enableSound(event.pointerType === 'touch');
    holdTimer = setTimeout(beginGesture, holdTime);
  }
}, true);

window.addEventListener('pointermove', event => {
  if (!event.isPrimary || (!flight && !press)) return;
  if (!press && event.target.id === 'flora-audio') return;
  if (press && press.id !== event.pointerId) return;
  if (press && !press.secondary) {
    trackDrag(event);
    if (!press.dragged) return;
  }
  const center = pivot();
  if (press) strokeSegment(press, event, center, false);
  else flight.module._flora_dragon_move(...fieldPosition(event.clientX, event.clientY, center));
}, true);

for (const name of ['pointerup', 'pointercancel', 'lostpointercapture']) {
  window.addEventListener(name, endPress, true);
}
window.addEventListener('blur', () => endPress());
document.addEventListener('visibilitychange', () => {
  if (document.hidden) {
    endPress();
    suspendSound();
  }
});
for (const name of ['dragstart', 'selectstart', 'contextmenu']) {
  window.addEventListener(name, event => {
    if (event.target === flower || press || (flight && !event.target.closest?.('a'))) event.preventDefault();
  }, true);
}

window.addEventListener('keydown', event => {
  if (event.target.id === 'flora-audio' && event.key !== 'Escape') return;
  // Let the browser move focus past the flower before SDL consumes Tab.
  if (event.key === 'Tab' && event.target === flower) {
    event.stopPropagation();
    return;
  }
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
    stopSound();
    flight.module._flora_dragon_reset();
    flight.trace.reset();
    flight.trace = new MemoryTrace(...textAreas);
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
