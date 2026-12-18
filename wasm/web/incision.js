// Only the Dragon loads these samples. Decode ahead of the first stroke,
// but wait for a user gesture before opening the audio output.
const files = ['unsheathe.wav', 'samurai.wav', 'katana.wav'];
const minSpeed = 240; // Logical calendar pixels per second.
const volume = .65;
const AudioOutput = window.AudioContext || window.webkitAudioContext;
const calendar = document.querySelector('#canvas');
let output, voice, pending, ticket = 0;
let primed = false, retryTimer, retryButton;

async function loadSounds() {
  if (!AudioOutput) return null;
  const Decoder = window.OfflineAudioContext || window.webkitOfflineAudioContext;
  const decoder = new Decoder(1, 1, 32000);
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

function dismissRetry() {
  clearTimeout(retryTimer);
  retryTimer = undefined;
  retryButton?.remove();
  retryButton = undefined;
}

// Like Code Police, keep drawing if resume() is still pending. A real tap
// gives Safari another activation gesture without changing the flower.
function watchAudio() {
  if (retryTimer || retryButton) return;
  retryTimer = setTimeout(() => {
    retryTimer = undefined;
    if (document.hidden || output.state === 'running') return;
    retryButton = document.createElement('button');
    retryButton.id = 'flora-audio';
    retryButton.type = 'button';
    retryButton.textContent = 'Tap to enable sound';
    retryButton.addEventListener('click', () => enableSound(true));
    document.body.append(retryButton);
  }, 800);
}

function audioStateChanged() {
  calendar.dataset.audioState = output.state;
  if (output.state !== 'running') primed = false;
  else dismissRetry();
}

export async function enableSound(touch = false) {
  if (!AudioOutput) return;
  // iOS normally treats Web Audio as ambient sound, muted by the Ring/Silent
  // switch. Request media playback before opening the device on a touch.
  if (touch) {
    try {
      if (navigator.audioSession && navigator.audioSession.type !== 'playback')
        navigator.audioSession.type = 'playback';
    } catch { /* Optional API. */ }
  }
  try {
    if (!output || output.state === 'closed') {
      output = new AudioOutput({latencyHint: 'interactive'});
      output.onstatechange = audioStateChanged;
      audioStateChanged();
    }
    if (primed && output.state === 'running') return;
    if (touch) watchAudio();
    // Call resume in the gesture, then send the silent frame to a running
    // device. No network request or drawing operation waits on this promise.
    await output.resume();
    audioStateChanged();
    if (output.state !== 'running' || primed) return;
    if (touch) {
      const unlock = output.createBufferSource();
      unlock.buffer = output.createBuffer(1, 1, output.sampleRate);
      unlock.connect(output.destination);
      unlock.start(0);
    }
    primed = true;
    playPending();
  } catch {
    // Audio output can be disabled. Drawing must still work.
  }
}

export function stopSound() {
  ++ticket;
  pending = null;
  dismissRetry();
  if (!voice) return;
  const now = output.currentTime;
  voice.bus.gain.setTargetAtTime(0, now, .005);
  for (const source of voice.sources) source.stop(now + .03);
  voice = null;
}

export function suspendSound() {
  stopSound();
  primed = false;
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
  if (!pending || !primed || output.state !== 'running') return;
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
