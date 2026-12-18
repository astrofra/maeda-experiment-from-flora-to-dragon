// Only the Dragon loads these samples. Decode ahead of the first stroke,
// but wait for a user gesture before opening the audio output.
const files = ['unsheathe.wav', 'samurai.wav', 'katana.wav'];
const minSpeed = 240; // Logical calendar pixels per second.
const volume = .65;
let output, voice, pending, ticket = 0;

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

export function enableSound(touch = false) {
  if (!window.AudioContext) return;
  // iOS normally treats Web Audio as ambient sound, muted by the Ring/Silent
  // switch. Request media playback before opening the device on a touch.
  if (touch) {
    try {
      if (navigator.audioSession && navigator.audioSession.type !== 'playback')
        navigator.audioSession.type = 'playback';
    } catch { /* Optional API. */ }
  }
  try {
    const opening = !output || output.state === 'closed';
    if (opening) {
      output = new AudioContext({latencyHint: 'interactive'});
      output.onstatechange = playPending;
    }
    const suspended = output.state !== 'running';
    if (suspended) output.resume().then(playPending).catch(() => {});
    // Start a silent frame synchronously inside the trusted touch event.
    // A later pointermove is not an activation gesture in Safari.
    if (touch && (opening || suspended)) {
      const unlock = output.createBufferSource();
      unlock.buffer = output.createBuffer(1, 1, output.sampleRate);
      unlock.connect(output.destination);
      unlock.start();
    }
  } catch {
    // Audio output can be disabled. Drawing must still work.
  }
}

export function stopSound() {
  ++ticket;
  pending = null;
  if (!voice) return;
  const now = output.currentTime;
  voice.bus.gain.setTargetAtTime(0, now, .005);
  for (const source of voice.sources) source.stop(now + .03);
  voice = null;
}

export function suspendSound() {
  stopSound();
  if (output && output.state !== 'closed') output.suspend().catch(() => {});
}

// Two random divisions of the available gain. Reserve 5% for each blade.
function mix() {
  const a = Math.random(), b = Math.random();
  return [Math.min(a, b), Math.abs(a - b), 1 - Math.max(a, b)].map(w => .05 + .85 * w);
}

export async function playIncision(speed) {
  if (!output || speed < minSpeed) return;
  const request = ++ticket;
  const deadline = performance.now() + (output.state === 'running' ? 100 : 350);
  const buffers = await sounds;
  if (!buffers || request !== ticket) return;
  pending = {buffers, deadline};
  playPending();
}

function playPending() {
  if (!pending || output.state !== 'running') return;
  const {buffers, deadline} = pending;
  pending = null;
  if (performance.now() > deadline) return;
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
