// Only the Dragon loads these samples. Decode ahead of the first stroke,
// but wait for a user gesture before opening the audio output.
const files = ['unsheathe.wav', 'samurai.wav', 'katana.wav'];
const minSpeed = 240; // Logical calendar pixels per second.
const volume = .65;
let output, activation, voice, ticket = 0;

async function loadSounds() {
  if (!window.AudioContext) return null;
  const decoder = new OfflineAudioContext(1, 1, 32000);
  return Promise.all(files.map(async name => {
    const response = await fetch(new URL(`assets/audio/${name}`, import.meta.url));
    if (!response.ok) throw new Error(`${name}: HTTP ${response.status}`);
    return decoder.decodeAudioData(await response.arrayBuffer());
  }));
}

const sounds = loadSounds().catch(error => {
  console.warn('Incision sounds unavailable', error);
  return null;
});

export function enableSound() {
  if (!window.AudioContext) return;
  try {
    output ??= new AudioContext({latencyHint: 'interactive'});
    if (output.state !== 'running') activation = output.resume().catch(() => {});
  } catch {
    // Audio output can be disabled. Drawing must still work.
  }
}

export function stopSound() {
  ++ticket;
  if (!voice) return;
  const now = output.currentTime;
  voice.bus.gain.setTargetAtTime(0, now, .005);
  for (const source of voice.sources) source.stop(now + .03);
  voice = null;
}

// Two random divisions of the available gain. Reserve 5% for each blade.
function mix() {
  const a = Math.random(), b = Math.random();
  return [Math.min(a, b), Math.abs(a - b), 1 - Math.max(a, b)].map(w => .05 + .85 * w);
}

export async function playIncision(speed) {
  if (!output || speed < minSpeed) return;
  const request = ++ticket;
  const deadline = performance.now() + 100;
  const [buffers] = await Promise.all([sounds, activation]);
  // Never replay an old cut when the browser finally allows sound.
  if (!buffers || request !== ticket || performance.now() > deadline || output.state !== 'running') return;

  stopSound();
  const bus = output.createGain();
  bus.gain.value = volume;
  bus.connect(output.destination);
  const weights = mix();
  const start = output.currentTime + .005;
  const sources = buffers.map((buffer, i) => {
    const source = output.createBufferSource();
    const gain = output.createGain();
    source.buffer = buffer;
    gain.gain.value = weights[i];
    source.connect(gain).connect(bus);
    source.start(start);
    return source;
  });
  voice = {bus, sources};
}
