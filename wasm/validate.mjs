// Validate the actual upload ZIP after extraction, using a local static server.
import assert from 'node:assert/strict';
import {createHash} from 'node:crypto';
import {createServer} from 'node:http';
import {mkdtemp, mkdir, readFile, writeFile, readdir, rm} from 'node:fs/promises';
import {tmpdir} from 'node:os';
import path from 'node:path';
import {fileURLToPath} from 'node:url';
import {execFileSync} from 'node:child_process';
import {chromium, firefox, webkit} from 'playwright';

const root = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..');
const zip = path.join(root, 'dist/wasm/flora-calendar.zip');
const scratch = await mkdtemp(path.join(tmpdir(), 'Flora WASM été '));
const site = path.join(scratch, 'gallery', 'Flora été');
const captures = path.join(root, 'wasm/build/validation');
await mkdir(site, {recursive: true});
await mkdir(captures, {recursive: true});
const mime = {'.html': 'text/html; charset=iso-8859-1', '.js': 'text/javascript',
  '.wasm': 'application/wasm', '.css': 'text/css', '.gif': 'image/gif'};
const server = createServer(async (request, response) => {
  try {
    let name = decodeURIComponent(new URL(request.url, 'http://localhost').pathname);
    if (name.endsWith('/')) name += 'index.html';
    const filename = path.resolve(scratch, `.${name}`);
    if (!filename.startsWith(scratch + path.sep)) throw new Error('Invalid path');
    const data = await readFile(filename);
    response.writeHead(200, {'Content-Type': mime[path.extname(filename)] || 'application/octet-stream'});
    response.end(data);
  } catch { response.writeHead(404); response.end('Not found'); }
});
await new Promise(resolve => server.listen(0, '127.0.0.1', resolve));
const origin = `http://127.0.0.1:${server.address().port}`;
const url = `${origin}/gallery/Flora%20%C3%A9t%C3%A9/`;
const hash = bytes => createHash('sha256').update(bytes).digest('hex');
const state = (page, field) => page.evaluate(i => window.floraModule._flora_state(i), field);
async function ready(page, address) {
  await page.goto(address);
  await page.waitForFunction(() => document.querySelector('#canvas').dataset.state === 'ready');
}
const report = {date: '2026-10-02', platform: `${process.platform}/${process.arch}`,
  native_reference: 'native-cpp-faithful', package_sha256: hash(await readFile(zip)), browsers: []};

try {
  execFileSync('python3', ['-m', 'zipfile', '-e', zip, site]);
  assert.deepEqual(await readFile(path.join(site, 'original-page.html')),
                   await readFile(path.join(root, 'archive/pages/page.html')));
  let checked = 0;
  for (const line of (await readFile(path.join(site, 'SHA256SUMS'), 'utf8')).trim().split('\n')) {
    const [expected, name] = line.split('  ');
    assert.equal(hash(await readFile(path.join(site, name))), expected, `Package hash: ${name}`);
    ++checked;
  }
  for (const name of await readdir(path.join(root, 'archive/assets/ims'))) {
    assert.deepEqual(await readFile(path.join(site, 'assets/ims', name)),
                     await readFile(path.join(root, 'archive/assets/ims', name)));
  }
  for (const name of ['main.css', 'bannerw.gif']) {
    assert.deepEqual(await readFile(path.join(site, 'page-assets', name)),
                     await readFile(path.join(root, 'archive/pages/resources', name)));
  }
  report.package = `${checked} hashes; original HTML, 22 GIFs, CSS and banner byte-identical`;
  const buildInfo = JSON.parse(await readFile(path.join(site, 'build-info.json'), 'utf8'));
  assert.equal(buildInfo.artwork_source, 'native-cpp-faithful');
  const expectedSources = ['cal2', 'cal2panel', 'IdlePanel', 'Ctm', 'efloat', 'eint', 'host']
    .map(name => `native-cpp-faithful/src/${name}.cpp`)
    .concat(['native-sdl2/src/assets.cpp', 'native-sdl2/src/stb_image.cpp', 'wasm/src/main.cpp']).sort();
  assert.deepEqual(buildInfo.compiled_cpp_sources, expectedSources, 'WASM must compile the faithful core');
  const commands = JSON.parse(await readFile(path.join(root, 'wasm/build/compile_commands.json'), 'utf8'));
  assert.deepEqual(commands.map(c => path.relative(root, c.file)).sort(), expectedSources);
  assert(commands.every(c => c.command.includes('-std=c++11')), 'All WASM units must use C++11');
  for (const [name, expected] of Object.entries(buildInfo.sources_sha256)) {
    assert.equal(hash(await readFile(path.join(root, name))), expected, `Build source hash: ${name}`);
  }
  report.compiled_cpp_sources = buildInfo.compiled_cpp_sources;
  report.build_info_sha256 = hash(await readFile(path.join(site, 'build-info.json')));
  const native = path.join(captures, 'native');
  await mkdir(native, {recursive: true});
  const scenarioFile = path.join(root, 'tools/scenarios.txt');
  execFileSync(path.join(root, 'run-cpp-faithful.sh'), ['--fixtures', scenarioFile, native], {cwd: scratch, stdio: 'pipe'});
  const scenarios = await readFile(scenarioFile, 'utf8');
  const rows = scenarios.trim().split('\n').filter(line => !line.startsWith('#')).map(line => line.split(/\s+/));
  const engines = (process.env.FLORA_BROWSERS || 'chromium,firefox').split(',');
  for (const engine of engines) {
    const type = {chromium, firefox, webkit}[engine];
    assert(type, `Unknown browser ${engine}`);
    const browser = await type.launch({headless: true,
      ...(engine === 'chromium' ? {channel: process.env.FLORA_CHROMIUM_CHANNEL || 'chrome'} : {})});
    try {
      const context = await browser.newContext({viewport: {width: 900, height: 900},
        deviceScaleFactor: 1, timezoneId: 'Pacific/Honolulu'});
      context.setDefaultTimeout(15000);
      const external = [], errors = [], badResponses = [];
      await context.route('**/*', route => {
        if (new URL(route.request().url()).origin === origin) return route.continue();
        external.push(route.request().url()); return route.abort();
      });
      const page = await context.newPage();
      page.on('pageerror', error => errors.push(error.message));
      page.on('console', message => { if (message.type() === 'error') errors.push(message.text()); });
      page.on('response', response => { if (response.status() >= 400) badResponses.push(response.url()); });
      await ready(page, url + '?test=1');
      assert.equal(await page.title(), 'Calendar #3 "Flora"');
      assert.equal(await page.locator('applet').count(), 0);
      const gifRequests = await page.evaluate(() => performance.getEntriesByType('resource')
        .filter(entry => entry.name.includes('/assets/ims/')).length);
      assert.equal(gifRequests, 22);
      const fileNames = await page.evaluate(text => {
        const mod = window.floraModule;
        mod.FS.writeFile('/scenarios.txt', text);
        mod.FS.mkdir('/fixtures');
        if (mod._flora_test_fixtures() !== 0) throw new Error('WASM fixtures failed');
        return mod.FS.readdir('/fixtures').filter(name => !name.startsWith('.'));
      }, scenarios);
      // Both the core traces and decoded atlas must match the native binary.
      for (const name of fileNames) {
        const actual = await page.evaluate(name => {
          const bytes = window.floraModule.FS.readFile(`/fixtures/${name}`);
          let text = '';
          for (let i = 0; i < bytes.length; i += 8192) text += String.fromCharCode(...bytes.subarray(i, i + 8192));
          return btoa(text);
        }, name);
        assert.equal(hash(Buffer.from(actual, 'base64')), hash(await readFile(path.join(native, name))), `${engine}: ${name}`);
      }
      let frames = 0;
      for (const row of rows) {
        const name = row[6];
        assert.equal(await page.evaluate(args => window.floraModule._flora_test_step(...args), row.slice(0, 6).map(Number)), 0);
        if (name === '-') continue;
        const actual = await page.evaluate(() => {
          const rgba = document.querySelector('#canvas').getContext('2d').getImageData(0, 0, 400, 400).data;
          const rgb = new Uint8Array(400 * 400 * 3);
          for (let i = 0, j = 0; i < rgba.length; i += 4) {
            rgb[j++] = rgba[i]; rgb[j++] = rgba[i + 1]; rgb[j++] = rgba[i + 2];
            if (rgba[i + 3] !== 255) throw new Error('Unexpected canvas transparency');
          }
          let text = '';
          for (let i = 0; i < rgb.length; i += 8192) text += String.fromCharCode(...rgb.subarray(i, i + 8192));
          return btoa(text);
        });
        const expected = (await readFile(path.join(native, `${name}.ppm`))).subarray(-400 * 400 * 3);
        assert.equal(hash(Buffer.from(actual, 'base64')), hash(expected), `${engine}: canvas ${name}`);
        ++frames;
        if (name === 'preset3') await page.screenshot({path: path.join(captures, `${engine}-page.png`), fullPage: true});
      }
      console.log(`${engine}: deterministic frames passed; testing live input`);
      // Real browser events and the real animation loop, with a non-host time zone.
      await ready(page, url);
      await page.waitForFunction(() => window.floraModule._flora_state(0) >= 3);
      assert.equal(await state(page, 9), 8, 'Original addval calls must initialize eight morphs');
      assert.equal(await state(page, 8), 1, 'IdlePanel engine must be running');
      assert.equal(await page.evaluate(() => window.floraModule._flora_test_fixtures()), 1,
        'Live mode must not allow fixtures to freeze the shared clock');
      const canvas = page.locator('#canvas');
      let box = await canvas.boundingBox();
      await page.mouse.move(Math.ceil(box.x) + 200, Math.ceil(box.y) + 200);
      await page.waitForFunction(() => Math.abs(window.floraModule._flora_state(2) - 200) <= 1 &&
                                      Math.abs(window.floraModule._flora_state(3) - 200) <= 1);
      const dates = await page.evaluate(() => ({
        expected: [new Date().getMonth() + 1, new Date().getDate()],
        actual: [window.floraModule._flora_state(4), window.floraModule._flora_state(5)]
      }));
      assert.deepEqual(dates.actual, dates.expected);
      await page.mouse.down();
      await page.waitForFunction(() => window.floraModule._flora_state(6) === 1);
      assert.equal(await state(page, 1), 0, 'Mouse-down must not change petals');
      await page.mouse.up();
      await page.waitForFunction(() => window.floraModule._flora_state(1) === 1);
      assert.equal(await state(page, 6), 0, 'Release must clear IdlePanel.mbutton');
      await page.mouse.click(box.x + 320, box.y + 80, {button: 'right'});
      await page.waitForFunction(() => window.floraModule._flora_state(1) === 2);
      await canvas.evaluate(element => { element.style.width = '200px'; element.style.height = '200px'; });
      box = await canvas.boundingBox();
      await page.mouse.move(Math.ceil(box.x) + 100, Math.ceil(box.y) + 100);
      await page.waitForFunction(() => Math.abs(window.floraModule._flora_state(2) - 200) <= 2 &&
                                      Math.abs(window.floraModule._flora_state(3) - 200) <= 2);
      const before = await state(page, 0);
      await page.waitForFunction(before => window.floraModule._flora_state(0) > before + 10, before);
      // Exercise the browser visibility callback while RAF keeps running. This
      // tests our suspension policy, not a physical browser's tab throttling.
      await page.mouse.down();
      await page.waitForFunction(() => window.floraModule._flora_state(6) === 1);
      const hiddenFrames = await page.evaluate(async () => {
        Object.defineProperty(document, 'hidden', {configurable: true, value: true});
        Object.defineProperty(document, 'visibilityState', {configurable: true, value: 'hidden'});
        document.dispatchEvent(new Event('visibilitychange'));
        const before = window.floraModule._flora_state(0);
        await new Promise(resolve => requestAnimationFrame(() => requestAnimationFrame(resolve)));
        return [before, window.floraModule._flora_state(0)];
      });
      assert.equal(await state(page, 7), 0, 'Visibility change must call IdlePanel.hide');
      assert.equal(await state(page, 6), 0, 'Suspension must release stale button state');
      assert.equal(hiddenFrames[0], hiddenFrames[1], 'Hidden panels must not redraw');
      await page.evaluate(() => {
        delete document.hidden;
        delete document.visibilityState;
        document.dispatchEvent(new Event('visibilitychange'));
      });
      assert.equal(await state(page, 7), 1, 'Visibility restoration must call IdlePanel.show');
      await page.mouse.up();
      await page.waitForFunction(n => window.floraModule._flora_state(0) > n + 2, hiddenFrames[1]);
      assert.deepEqual(external, [], 'Unexpected external dependencies');
      assert.deepEqual(errors, [], 'Browser errors');
      assert.deepEqual(badResponses, [], 'Missing resources');
      await context.close();
      console.log(`${engine}: mouse and animation passed; testing touch`);

      // Touch input must produce one release, not duplicate synthetic clicks.
      const touchContext = await browser.newContext({hasTouch: true, deviceScaleFactor: 2});
      touchContext.setDefaultTimeout(15000);
      const touch = await touchContext.newPage();
      await ready(touch, url);
      await touch.locator('#canvas').tap({position: {x: 200, y: 200}});
      await touch.waitForFunction(() => window.floraModule._flora_state(1) === 1);
      const touchFrame = await state(touch, 0);
      await touch.waitForFunction(n => window.floraModule._flora_state(0) > n + 5, touchFrame);
      assert.equal(await state(touch, 1), 1);
      assert(Math.abs(await state(touch, 2) - 200) <= 1);
      assert(Math.abs(await state(touch, 3) - 200) <= 1);
      await touchContext.close();
      console.log(`${engine}: touch passed; testing resource errors`);

      // Missing and corrupt ORIGINAL files must be identified, not silently skipped.
      for (const mode of ['missing', 'corrupt']) {
        const broken = await browser.newPage();
        broken.setDefaultTimeout(15000);
        await broken.route('**/assets/ims/r7.gif', route => route.fulfill(mode === 'missing'
          ? {status: 404, body: 'Missing'} : {status: 200, body: 'Not a GIF'}));
        await broken.goto(url);
        await broken.waitForFunction(() => document.querySelector('#canvas').dataset.state === 'error');
        assert.match(await broken.locator('#flora-status').innerText(), /r7\.gif/);
        await broken.close();
      }
      report.browsers.push({engine, version: browser.version(), frames,
        geometry: '18 exact native traces', decoded_assets: '22 GIFs: exact native atlas',
        canvas: '18 frames: pixel-identical to native C++',
        interaction: 'animation, mouse motion/down/up, right button, CSS scaling, touch at device scale 2, original mbutton state',
        suspension: 'Synthetic visibilitychange: IdlePanel hide/show, no hidden redraw, cleared button, resumed animation; physical tab throttling untested',
        date: 'browser local date in Pacific/Honolulu',
        loading: 'nested URL with spaces/Unicode, no external requests, missing/corrupt GIF errors'});
      console.log(`${engine} ${browser.version()}: ${frames} exact frames, interaction, assets and error handling passed`);
    } finally { await browser.close(); }
  }
  await writeFile(path.join(root, 'evidence/wasm-validation.json'), JSON.stringify(report, null, 2) + '\n');
  console.log('Report: evidence/wasm-validation.json');
} finally {
  await new Promise(resolve => server.close(resolve));
  await rm(scratch, {recursive: true, force: true});
}
