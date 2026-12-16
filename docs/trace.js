// One row of the ring holds the 16 Float32s exported by sampleStudio.
// WASM is little-endian. Keep the bytes intact, including signed zero.
export const recordSize = 16 * 4;
const block = 4;
const interval = 1 / 12;
const black = 0xff000000, white = 0xffffffff;

export class MemoryTrace {
  constructor(paragraph) {
    this.paragraph = paragraph;
    this.canvas = document.createElement('canvas');
    this.canvas.id = 'flora-trace';
    this.canvas.setAttribute('aria-hidden', 'true');
    this.context = this.canvas.getContext('2d');
    this.canvas.hidden = true;
    paragraph.append(this.canvas);
    this.records = new Uint8Array();
    this.head = this.count = this.elapsed = 0;
    this.covered = 0;
  }

  resize(width, height) {
    const rows = Math.ceil(height / block);
    const records = new Uint8Array(rows * recordSize);
    const keep = Math.min(rows, this.count);
    // Retain the newest samples in time order when the paragraph reflows.
    for (let i = 0; i < keep; i++) {
      const offset = ((this.head - keep + i) * recordSize + this.records.length) % this.records.length;
      records.set(this.records.subarray(offset, offset + recordSize), i * recordSize);
    }
    this.records = records;
    this.count = keep;
    this.head = keep % rows;
    this.rows = rows;

    const image = this.context.createImageData(width, height);
    const ink = new Uint32Array(image.data.buffer);
    if (this.covered) {
      this.covered = 0;
      for (let y = 0; y < height; y++) {
        const row = Math.floor(y * this.image.height / height) * this.image.width;
        for (let x = 0; x < width; x++) {
          const value = this.ink[row + Math.floor(x * this.image.width / width)];
          if (value) {
            ink[y * width + x] = value;
            this.covered++;
          }
        }
      }
    }
    this.image = image;
    this.ink = ink;
    this.canvas.width = width;
    this.canvas.height = height;
  }

  record(bytes, dt) {
    if (!dt && this.count) return false;
    if (this.count === this.rows) {
      this.elapsed = Math.min(interval, this.elapsed + dt);
      if (this.elapsed < interval) return false;
      // Rotation alone must not overwrite the history of the gesture.
      const last = (this.head || this.rows) - 1;
      const start = last * recordSize;
      let i = 0;
      while (i < recordSize / 2 && bytes[i] === this.records[start + i]) i++;
      if (i === recordSize / 2) return false;
    }
    this.elapsed = 0;
    this.records.set(bytes, this.head * recordSize);
    this.head = (this.head + 1) % this.rows;
    if (this.count < this.rows) this.count++;
    return true;
  }

  paint() {
    // Interleave a gesture byte and a geometry byte, one bit at a time.
    // The high bytes form stable bars, the low bytes show finer changes.
    const {width, height} = this.image;
    for (let y = 0; y < height; y += block) {
      const row = y / block;
      const byte = 3 - Math.floor(4 * row / this.rows);
      for (let x = 0; x < width; x += block) {
        const bit = x / block;
        const field = ((bit >> 4) % 8) + (bit & 1) * 8;
        const value = this.records[row * recordSize + field * 4 + byte];
        const color = value & (128 >> ((bit >> 1) & 7)) ? black : white;
        for (let j = y; j < Math.min(y + block, height); j++) {
          const end = j * width + Math.min(x + block, width);
          for (let i = j * width + x; i < end; i++) {
            if (this.ink[i]) this.ink[i] = color;
          }
        }
      }
    }
    this.context.putImageData(this.image, 0, 0);
    this.canvas.hidden = false;
  }

  contact(pixels, stride, scale, bytes, dt) {
    const rect = this.paragraph.getBoundingClientRect();
    const left = Math.round(rect.left), top = Math.round(rect.top);
    const width = Math.round(rect.width), height = Math.round(rect.height);
    if (!width || !height) return;
    // The archived line height often puts the paragraph at a fractional
    // origin. Snap the backing canvas to the same grid as the overlay.
    const dx = left - rect.left, dy = top - rect.top;
    if (dx !== this.dx || dy !== this.dy) {
      this.canvas.style.left = `${dx}px`;
      this.canvas.style.top = `${dy}px`;
      this.dx = dx;
      this.dy = dy;
    }
    const resized = !this.image || width !== this.image.width || height !== this.image.height;
    if (resized) this.resize(width, height);
    const sampled = this.record(bytes, dt);
    const before = this.covered;
    // The alpha of each CSS pixel is the permanent contact mask. Intersect
    // on the viewport grid before mapping to the larger memory blocks.
    if (this.covered < this.ink.length) {
      const endX = Math.min(width, innerWidth - left);
      const endY = Math.min(height, innerHeight - top);
      for (let y = Math.max(0, -top); y < endY; y++) {
        const row = Math.floor((top + y) / scale) * stride;
        for (let x = Math.max(0, -left); x < endX; x++) {
          const i = y * width + x;
          if (!this.ink[i] && pixels[row + Math.floor((left + x) / scale)]) {
            this.ink[i] = white;
            this.covered++;
          }
        }
      }
    }
    if (this.covered && (resized || sampled || this.covered !== before)) this.paint();
  }

  reset() {
    this.canvas.remove();
    this.records.fill(0);
  }
}
