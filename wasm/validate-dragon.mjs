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
const mime = {'.html': 'text/html; charset=iso-8859-1', '.js': 'text/javascript',
  '.wasm': 'application/wasm', '.css': 'text/css', '.gif': 'image/gif', '.woff': 'font/woff'};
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

async function readMasks(page) {
  return page.locator('#flora-description').evaluate(async element => {
    const decode = async layer => {
      const source = layer.style.maskImage.slice(5, -2);
      const image = new Image();
      image.src = source;
      await image.decode();
      const canvas = document.createElement('canvas');
      canvas.width = image.width;
      canvas.height = image.height;
      const ctx = canvas.getContext('2d');
      ctx.drawImage(image, 0, 0);
      return [...ctx.getImageData(0, 0, image.width, image.height).data].filter((_, i) => i % 4 === 3);
    };
    return Promise.all([...element.children].map(decode));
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
      const context = await browser.newContext({viewport: {width: 1024, height: 900}, deviceScaleFactor: 1});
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
        assert.equal(await page.evaluate(() => window.floraModule._flora_test_step(
          1766000000000, 379, 201, 6, 12, 16)), 0);
        assert.equal(await page.evaluate(() => window.floraModule._flora_test_step(
          1766000002800, 379, 201, 0, 12, 16)), 0);
        return page.screenshot({fullPage: true});
      };
      const original = await still(names.original);
      const before = await still(names.dragon);
      assert.deepEqual(before, original, `${engine}: idle screenshot must match the restoration`);
      await page.screenshot({path: path.join(captures, `${engine}-opening.png`)});

      await open(page, names.dragon);
      const paragraph = page.locator('#flora-description');
      const box = await paragraph.boundingBox();
      const originalText = await paragraph.textContent();
      const flower = page.locator('#canvas');
      await flower.click();
      await page.waitForFunction(() => window.floraModule._flora_state(1) === 1);
      assert.equal(await page.locator('#flora-dragon').count(), 0, 'A click must stay in the applet');
      const frame = await flower.boundingBox();
      const cx = frame.x + 200, cy = frame.y + 200;
      await page.evaluate(() => {
        window.drags = 0;
        window.addEventListener('dragstart', () => ++window.drags);
        // Inspect the same zero-delta frame geometry consumed by the renderer.
        window.studioFrame = () => {
          const module = window.floraModule;
          let at = module._flora_dragon_frame(0) / 4;
          const data = module.HEAP32;
          const [word, pair, count, fill, pen] = data.subarray(at, at + 5);
          at += 6;
          let x = 0, y = 0;
          const hull = [];
          for (let i = 0; i < count; i++) {
            at++;
            const length = data[at++];
            x += data[at] / count;
            y += data[at + 1] / count;
            for (let j = 0; j < length; j++) hull.push([data[at++],data[at++]]);
          }
          return {word, pair, count, fill, pen, x, y, hull};
        };
      });
      const state = () => page.evaluate(() => window.studioFrame());
      const overlay = page.locator('#flora-dragon');
      const japaneseLayer = page.locator('.flora-japanese');
      await page.mouse.move(cx, cy);
      await page.mouse.down();
      await overlay.waitFor();
      await page.mouse.up();
      await page.waitForTimeout(1200);
      assert.deepEqual(await paragraph.boundingBox(), box, 'No reflow during the takeover');
      const small = await state();
      assert(small.hull.every(([x, y]) => Math.hypot(x, y) < 200));
      assert(Math.hypot(small.x, small.y) < 1, 'The ring stays on the calendar center');
      await page.waitForTimeout(400);
      assert.notDeepEqual((await state()).hull, small.hull, 'The ring keeps rotating');
      assert(await japaneseLayer.isHidden(), 'A small flower cannot alter the text');
      await page.keyboard.press('Space');
      await page.mouse.move(box.x + 6, box.y + 10);
      await page.mouse.down();
      await page.mouse.move(box.x + box.width - 6, box.y + 10, {steps: 8});
      assert((await state()).pen > 1);
      assert(await japaneseLayer.isHidden(), 'Only petal pixels count, never the incision guide');
      await page.mouse.up();
      await page.keyboard.press('Space');
      await page.mouse.move(960, cy);
      await japaneseLayer.waitFor();
      assert.equal(await japaneseLayer.getAttribute('lang'), 'ja');
      const [english, japanese] = await readMasks(page);
      assert(japanese.includes(255) && japanese.includes(0), 'The first bite shows both languages');
      assert(japanese.every((alpha, i) => (alpha === 0 || alpha === 255) && english[i] === 255 - alpha));
      const firstMask = await page.locator('.flora-japanese').evaluate(node => node.style.maskImage);
      await page.waitForFunction(initial => document.querySelector('.flora-japanese').style.maskImage !== initial, firstMask);
      const [, second] = await readMasks(page);
      assert(japanese.every((alpha, i) => alpha <= second[i]), 'Bites persist after the dragon moves on');
      assert(second.some((alpha, i) => alpha > japanese[i]), 'The revealed area increases');
      const font = await page.evaluate(async () => {
        const text = document.querySelector('.flora-japanese').textContent;
        const faces = await document.fonts.load('13px "Flora Mincho"', text);
        return faces.map(face => face.status);
      });
      assert.deepEqual(font, ['loaded'], 'The package supplies the Japanese glyphs');
      await page.screenshot({path: path.join(captures, `${engine}-bite.png`)});

      // Freeze a remote edge to cut the same contour regardless of wall-clock rotation.
      await page.waitForFunction(() => window.studioFrame().hull.some(([x, y]) =>
        x > 250 && x < 640 && Math.abs(y) < 300));
      await page.keyboard.press('Space');
      const large = await state();
      assert(Math.hypot(large.x, large.y) < 1, 'Overflow retains the same pivot');
      const edge = large.hull.find(([x, y]) => x > 230 && x < 640 && Math.abs(y) < 320);
      assert(edge);
      await page.screenshot({path: path.join(captures, `${engine}-overflow.png`)});
      // Sweep a closed square around the chosen vertex, entirely outside the black canvas.
      const x = cx + edge[0], y = cy + edge[1];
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
      await page.waitForFunction(() => window.studioFrame().fill === 255);
      assert.equal((await state()).word, cut.word, 'Holding refills the same inherited petal');
      await page.screenshot({path: path.join(captures, `${engine}-refill.png`)});
      await page.mouse.wheel(0, -100);
      await page.waitForFunction(before => window.studioFrame().word !== before, cut.word);
      await page.mouse.wheel(0, 100);
      await page.waitForFunction(before => window.studioFrame().word === before, cut.word);
      await page.mouse.up();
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
      await page.mouse.click(cx, cy);
      assert.equal((await state()).pair, 1);
      assert.equal(await page.evaluate(() => window.floraModule._flora_state(1)), 1, 'No hidden SDL click');
      assert.equal(await page.evaluate(() => window.drags), 0);
      assert.equal(await page.evaluate(() => String(getSelection())), '');
      await page.setViewportSize({width: 640, height: 680});
      await page.evaluate(() => document.querySelector('#flora-description').scrollIntoView());
      assert((await readMasks(page))[1].includes(255), 'Masks persist after scrolling and resizing');
      await page.keyboard.press('Escape');
      assert.equal(await page.locator('#flora-dragon').count(), 0);
      assert.equal(await paragraph.textContent(), originalText);
      await flower.scrollIntoViewIfNeeded();
      const reset = await flower.boundingBox();
      await page.mouse.move(reset.x + 380, reset.y + 210);
      await page.mouse.down();
      await page.mouse.move(reset.x + 195, reset.y + 200, {steps: 12});
      await page.mouse.up();
      await overlay.waitFor();
      assert((await state()).word, 'The first drag on the original flower can already incise');
      await page.waitForFunction(() => window.studioFrame().fill === 0);
      await page.keyboard.press('r');
      assert.equal((await state()).word, 0);
      assert.equal((await state()).fill, 255);
      await page.keyboard.press('Escape');
      await flower.focus();
      await page.keyboard.press('Enter');
      await page.locator('#flora-dragon').waitFor();
      await page.keyboard.press('Escape');
      assert.equal(await page.locator('#flora-dragon').count(), 0);
      assert.deepEqual(errors, []);
      console.log(`${engine}: identical opening, anchored rotation, contact masks, outside cut, held refill, wheel, pull and reset`);

      if (engine === 'chromium') {
        const mobile = await browser.newContext({viewport: {width: 390, height: 760},
          isMobile: true, hasTouch: true, deviceScaleFactor: 2});
        const touch = await mobile.newPage();
        await open(touch, names.dragon);
        const box = await touch.locator('#canvas').boundingBox();
        const session = await mobile.newCDPSession(touch);
        await session.send('Input.dispatchTouchEvent', {
          type: 'touchStart', touchPoints: [{x: box.x + 385, y: box.y + 375}],
        });
        await touch.locator('#flora-dragon').waitFor();
        await session.send('Input.dispatchTouchEvent', {type: 'touchEnd', touchPoints: []});
        await touch.locator('.flora-japanese').waitFor();
        await touch.screenshot({path: path.join(captures, 'chromium-touch.png')});
        await mobile.close();
        console.log('chromium: touch hold and reveal at mobile viewport');
      }
    } finally { await browser.close(); }
  }
} finally {
  await new Promise(resolve => server.close(resolve));
  await rm(scratch, {recursive: true, force: true});
}
