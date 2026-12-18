const canvas = document.getElementById('canvas');
const status = document.getElementById('flora-status');
const base = new URL('./', import.meta.url);

function fail(error) {
  canvas.dataset.state = 'error';
  status.hidden = false;
  status.textContent = `Unable to load Flora: ${error.message || error}`;
  console.error(error);
}

// Keep the GIFs as independent HTTP resources. MEMFS merely gives
// stb_image the same file interface as the native port once downloads finish.
async function start() {
  if (location.protocol === 'file:') {
    throw new Error('open this page through a web server (HTTP or HTTPS).');
  }
  const names = ['shiseido.gif', 'maeda2.gif',
    ...Array.from({length: 10}, (_, i) => `r${i}.gif`),
    ...Array.from({length: 10}, (_, i) => `b${i}.gif`)];
  const files = await Promise.all(names.map(async name => {
    // Keep the calendar's internal path and drawing order for both editions.
    const file = name === 'shiseido.gif' ? (canvas.dataset.wordmark || name) : name;
    const url = new URL(`assets/ims/${file}`, base);
    const response = await fetch(url);
    if (!response.ok) throw new Error(`${file}: HTTP ${response.status}`);
    return [name, new Uint8Array(await response.arrayBuffer())];
  }));
  const {default: createFlora} = await import('./flora.js');
  const module = await createFlora({
    canvas,
    arguments: new URL(location.href).searchParams.has('test') ? ['--test'] : [],
    locateFile: name => new URL(name, base).href,
    preRun: [mod => {
      mod.FS.mkdir('/assets');
      mod.FS.mkdir('/assets/ims');
      for (const [name, bytes] of files) mod.FS.writeFile(`/assets/ims/${name}`, bytes);
    }],
    onAbort: fail,
    onFloraError: fail,
    printErr: message => console.error(message)
  });
  // Expose the same instance for reproducible browser validation.
  window.floraModule = module;
  if (canvas.dataset.state !== 'error') {
    canvas.dataset.state = 'ready';
    status.hidden = true;
  }
}

canvas.addEventListener('contextmenu', event => event.preventDefault());
canvas.addEventListener('pointerdown', () => canvas.focus({preventScroll: true}));
start().catch(fail);
