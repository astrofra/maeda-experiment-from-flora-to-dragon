#!/usr/bin/env python3
"""Build the static site from archived HTML and originals, then ZIP its contents."""
import argparse
import hashlib
from html import escape
import json
from pathlib import Path
import re
import shutil
import subprocess
import tempfile
import zipfile

ROOT = Path(__file__).resolve().parents[1]
OUTPUT = ROOT / 'dist/wasm'
DRAGON_MARK = 'slash-the-dragon.gif'


def adapted_html(original_url, dragon=False):
    html = (ROOT / 'archive/pages/page.html').read_text(encoding='latin-1')
    html, count = re.subn(r'<APPLET\b.*?</APPLET>', '''<!-- Restored C++11/WebAssembly applet. Original HTML is in original-page.html. -->
           <canvas id="canvas" width="400" height="400" tabindex="0"
             aria-label="Flora Calendar by John Maeda. Move the pointer to change size; click or tap to change petals.">
             Flora requires a browser with JavaScript and WebAssembly support.
           </canvas>
           <span id="flora-status" role="status" aria-live="polite">Loading Flora...</span>
           <noscript>Enable JavaScript to run Flora.</noscript>''', html, flags=re.I | re.S)
    if count != 1:
        raise ValueError('Expected exactly one archived applet')
    html = html.replace('href="/main.css"', 'href="page-assets/main.css"')
    html = html.replace('SRC="/common/bannerw.gif"', 'SRC="page-assets/bannerw.gif"')
    # This historical layout-only resource returns 404. Preserve its dimensions
    # with CSS rather than manufacturing a replacement "original" GIF.
    html, count = re.subn(r'<IMG SRC="/white.gif"[^>]*>',
                         '<span class="original-spacer" aria-hidden="true"></span>', html)
    if count != 2:
        raise ValueError('Expected two historical spacers')
    html = re.sub(r'(?i)(href=")(/(?:index|redirect)\.php[^\"]*)',
                  r'\1https://maedastudio.com\2', html)
    old_note = ('From Mac OS X, Java works best in the Safari browser. As the Java is old, '
                'you may need to kick your browser a few times to get it to work.')
    if old_note not in html:
        raise ValueError('Original Java browser note changed')
    note = 'Restored for modern browsers. '
    if dragon:
        note += 'Move to resize. Click or tap to change petals. Esc restores the calendar. '
    else:
        note += 'Move the pointer to change size; click or tap to change the petals. '
    html = html.replace(old_note, note + f'<a href="{escape(original_url)}">Original page</a>.')
    html = html.replace('</HEAD>', '<link rel="stylesheet" href="flora.css">\n'
                        '<link rel="icon" href="data:,">\n</HEAD>')
    html = html.replace('</BODY>', '<script type="module" src="bootstrap.js"></script>\n</BODY>')
    if dragon:
        html = html.replace('<canvas id="canvas"', f'<canvas id="canvas" data-wordmark="{DRAGON_MARK}"')
        html = html.replace('<h3>From a series', '<h3 id="flora-description" class="flora-trace-area">From a series')
        html = html.replace('<h3><em>Restored for modern browsers.',
                            '<h3 id="flora-restoration" class="flora-trace-area"><em>Restored for modern browsers.')
        html, count = re.subn(r'<h3>Instructions: [^<]+</h3>',
                              '<h3 id="flora-instructions" class="flora-trace-area">'
                              'Instructions: Click or tap to morph. Hold to see the outlines. '
                              'Drag across a petal to make an incision. Release to fill it again. '
                              'Drag down toward the text to grow the dragon. Slash quickly for sound. '
                              'Scroll to vary the cut. Right-drag to pull '
                              'the petals apart. Right-click to toggle outlines.</h3>',
                              html)
        if count != 1:
            raise ValueError('Expected one calendar instruction paragraph')
        html = html.replace('</HEAD>', '<link rel="stylesheet" href="dragon.css">\n</HEAD>')
        html = html.replace('</BODY>', '<script type="module" src="dragon.js"></script>\n</BODY>')
        html = html.replace('click or tap to change petals.">', 'click or tap to change petals. '
                            'Drag to cut, release to fill, right-drag to unfold. '
                            'Press Enter to explore the page or Escape to return.">')
    return html.encode('latin-1')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('build', nargs='?', choices=['build', 'build-dragon'], default='build')
    build_dir = ROOT / 'wasm' / parser.parse_args().build
    dragon = build_dir.name == 'build-dragon'
    site_name = 'flora-dragon' if dragon else 'flora-calendar'
    web_files = ['bootstrap.js', 'flora.css']
    if dragon:
        web_files += ['dragon.js', 'dragon.css', 'trace.js', 'incision.js']
    OUTPUT.mkdir(parents=True, exist_ok=True)
    # Construct a complete package first. Failure leaves the previous one intact.
    with tempfile.TemporaryDirectory(prefix='flora-package-', dir=OUTPUT) as scratch:
        site = Path(scratch) / site_name
        site.mkdir()
        manifest = (ROOT / 'archive/manifest.jsonl').read_text().splitlines()
        originals = [item for item in map(json.loads, manifest)
                     if item['local_path'].startswith(('archive/pages/', 'archive/assets/'))]
        original_url = next(item['requested_url'] for item in originals
                            if item['local_path'] == 'archive/pages/page.html')
        (site / 'index.html').write_bytes(adapted_html(original_url, dragon))
        shutil.copy2(ROOT / 'archive/pages/page.html', site / 'original-page.html')
        shutil.copytree(ROOT / 'archive/assets', site / 'assets')
        (site / 'page-assets').mkdir()
        for name in ('main.css', 'bannerw.gif'):
            shutil.copy2(ROOT / 'archive/pages/resources' / name, site / 'page-assets' / name)
        for name in ('flora.js', 'flora.wasm'):
            shutil.copy2(build_dir / name, site / name)
        for name in web_files:
            shutil.copy2(ROOT / 'wasm/web' / name, site / name)
        shutil.copytree(ROOT / 'wasm/licenses', site / 'licenses')
        shutil.copy2(ROOT / 'native-sdl2/vendor/stb/LICENSE', site / 'licenses/STB.txt')
        shutil.copy2(ROOT / 'wasm/UPLOAD.txt', site / 'UPLOAD.txt')
        if dragon:
            shutil.copy2(ROOT / 'wasm/web' / DRAGON_MARK, site / 'assets/ims' / DRAGON_MARK)
            (site / 'assets/audio').mkdir()
            for name in ('unsheathe.wav', 'samurai.wav', 'katana.wav'):
                shutil.copy2(ROOT / 'audio/pcm8' / name, site / 'assets/audio' / name)
            shutil.copy2(ROOT / 'audio/CREDITS.txt', site / 'licenses/SOUNDS.txt')
            with (site / 'UPLOAD.txt').open('a', encoding='utf-8') as notes:
                notes.write('\nFlora Dragon edition\n\n'
                            'The lower-left wordmark uses SlashTheDragon in TikTok Sans.\n'
                            f'Keep assets/ims/{DRAGON_MARK} with the other GIFs.\n\n'
                            'Hold or drag on the flower, or focus it and press Enter. Move anywhere\n'
                            'to change the shape. Drag across a petal to cut it. Release to\n'
                            'fill. Right-drag to unfold the ring, or right-click to open or seal it.\n'
                            'Fast incisions play a mix of the three WAV files in assets/audio/.\n'
                            'Keep the sound credits in licenses/SOUNDS.txt with the site.\n'
                            'Scroll to explore generations. Shift-scroll changes the petal count.\n'
                            'Petal outlines crossing the three paragraphs below the flower reveal bits\n'
                            'of the gesture and curve data. The buffer lives only in this page.\n'
                            'Space pauses recording. R clears the trace. Escape restores the calendar.\n')
        for item in originals:
            if hashlib.sha256((ROOT / item['local_path']).read_bytes()).hexdigest() != item['sha256']:
                raise ValueError('Original hash mismatch: ' + item['local_path'])
        (site / 'provenance.json').write_text(json.dumps(originals, indent=2) + '\n')
        commands = json.loads((build_dir / 'compile_commands.json').read_text())
        compiled = sorted({Path(command['file']).resolve() for command in commands})
        source_files = set(compiled)
        for folder, pattern in [('native-cpp-faithful/src', '*.hpp'),
                                ('native-sdl2/src', 'assets.hpp'),
                                ('native-sdl2/vendor/stb', '*'), ('wasm', 'CMakeLists.txt'),
                                ('wasm', '*.sh'), ('wasm', '*.py')]:
            source_files.update(path for path in (ROOT / folder).glob(pattern) if path.is_file())
        source_files.update(ROOT / 'wasm/web' / filename for filename in web_files)
        if dragon:
            source_files.update([ROOT / 'wasm/src/dragon.hpp', ROOT / 'wasm/src/silhouette.hpp',
                                 ROOT / 'tools/prepare-wordmark.py', ROOT / 'wasm/web' / DRAGON_MARK,
                                 ROOT / 'tools/prepare-incisions.py', ROOT / 'audio/CREDITS.txt',
                                 ROOT / 'native-cpp-faithful/src/live/model.hpp'])
        build = dict(emscripten=subprocess.check_output(['emcc', '--version'], text=True).splitlines()[0],
                     language='C++11', sdl='2.32.8', stb='2.30', logical_size=[400, 400],
                     artwork_source='native-cpp-faithful',
                     compiled_cpp_sources=[str(path.relative_to(ROOT)) for path in compiled],
                     assets='22 unchanged external GIFs, loaded with vendored STB',
                     source_base_commit=subprocess.check_output(['git', '-C', str(ROOT), 'rev-parse', 'HEAD'], text=True).strip(),
                     sources_sha256={str(path.relative_to(ROOT)): hashlib.sha256(path.read_bytes()).hexdigest()
                        for path in sorted(source_files)})
        if dragon:
            build['extrapolation'] = 'flora-dragon'
            build['assets'] = f'21 original GIFs and {DRAGON_MARK} loaded with vendored STB'
        (site / 'build-info.json').write_text(json.dumps(build, indent=2) + '\n')
        files = sorted(path for path in site.rglob('*') if path.is_file())
        (site / 'SHA256SUMS').write_text(''.join(
            f'{hashlib.sha256(path.read_bytes()).hexdigest()}  {path.relative_to(site).as_posix()}\n' for path in files))
        archive = Path(scratch) / (site.name + '.zip')
        with zipfile.ZipFile(archive, 'w', zipfile.ZIP_DEFLATED, compresslevel=9) as out:
            for path in sorted(site.rglob('*')):
                if path.is_file():
                    out.write(path, path.relative_to(site).as_posix())
        destination = OUTPUT / site.name
        if destination.exists():
            shutil.rmtree(destination)
        shutil.move(str(site), destination)
        archive.replace(OUTPUT / archive.name)
    print(f'Upload directory: {destination}\nZIP: {OUTPUT / archive.name}')


if __name__ == '__main__':
    main()
