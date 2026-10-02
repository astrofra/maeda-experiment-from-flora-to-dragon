#!/usr/bin/env python3
"""Build the static site from archived HTML and originals, then ZIP its contents."""
import hashlib
import json
from pathlib import Path
import re
import shutil
import subprocess
import tempfile
import zipfile

ROOT = Path(__file__).resolve().parents[1]
OUTPUT = ROOT / 'dist/wasm'


def adapted_html():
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
    html = html.replace(old_note, 'Restored for modern browsers. Move the pointer to change size; '
                        'click or tap to change the petals. '
                        '<a href="original-page.html">Original page</a>.')
    html = html.replace('</HEAD>', '<link rel="stylesheet" href="flora.css">\n'
                        '<link rel="icon" href="data:,">\n</HEAD>')
    html = html.replace('</BODY>', '<script type="module" src="bootstrap.js"></script>\n</BODY>')
    return html.encode('latin-1')


def main():
    OUTPUT.mkdir(parents=True, exist_ok=True)
    # Construct a complete package first. Failure leaves the previous one intact.
    with tempfile.TemporaryDirectory(prefix='flora-package-', dir=OUTPUT) as scratch:
        site = Path(scratch) / 'flora-calendar'
        site.mkdir()
        (site / 'index.html').write_bytes(adapted_html())
        shutil.copy2(ROOT / 'archive/pages/page.html', site / 'original-page.html')
        shutil.copytree(ROOT / 'archive/assets', site / 'assets')
        (site / 'page-assets').mkdir()
        for name in ('main.css', 'bannerw.gif'):
            shutil.copy2(ROOT / 'archive/pages/resources' / name, site / 'page-assets' / name)
        for name in ('flora.js', 'flora.wasm'):
            shutil.copy2(ROOT / 'wasm/build' / name, site / name)
        for name in ('bootstrap.js', 'flora.css'):
            shutil.copy2(ROOT / 'wasm/web' / name, site / name)
        shutil.copytree(ROOT / 'wasm/licenses', site / 'licenses')
        shutil.copy2(ROOT / 'native-sdl2/vendor/stb/LICENSE', site / 'licenses/STB.txt')
        shutil.copy2(ROOT / 'wasm/UPLOAD.txt', site / 'UPLOAD.txt')
        originals = [json.loads(line) for line in (ROOT / 'archive/manifest.jsonl').read_text().splitlines()
                     if json.loads(line)['local_path'].startswith(('archive/pages/', 'archive/assets/'))]
        for item in originals:
            if hashlib.sha256((ROOT / item['local_path']).read_bytes()).hexdigest() != item['sha256']:
                raise ValueError('Original hash mismatch: ' + item['local_path'])
        (site / 'provenance.json').write_text(json.dumps(originals, indent=2) + '\n')
        commands = json.loads((ROOT / 'wasm/build/compile_commands.json').read_text())
        compiled = sorted({Path(command['file']).resolve() for command in commands})
        source_files = set(compiled)
        for folder, pattern in [('native-cpp-faithful/src', '*.hpp'),
                                ('native-sdl2/src', 'assets.hpp'), ('wasm/web', '*'),
                                ('native-sdl2/vendor/stb', '*'), ('wasm', 'CMakeLists.txt'),
                                ('wasm', '*.sh'), ('wasm', '*.py')]:
            source_files.update(path for path in (ROOT / folder).glob(pattern) if path.is_file())
        build = dict(emscripten=subprocess.check_output(['emcc', '--version'], text=True).splitlines()[0],
                     language='C++11', sdl='2.32.8', stb='2.30', logical_size=[400, 400],
                     artwork_source='native-cpp-faithful',
                     compiled_cpp_sources=[str(path.relative_to(ROOT)) for path in compiled],
                     assets='22 unchanged external GIFs, loaded with vendored STB',
                     source_base_commit=subprocess.check_output(['git', '-C', str(ROOT), 'rev-parse', 'HEAD'], text=True).strip(),
                     sources_sha256={str(path.relative_to(ROOT)): hashlib.sha256(path.read_bytes()).hexdigest()
                        for path in sorted(source_files)})
        (site / 'build-info.json').write_text(json.dumps(build, indent=2) + '\n')
        files = sorted(path for path in site.rglob('*') if path.is_file())
        (site / 'SHA256SUMS').write_text(''.join(
            f'{hashlib.sha256(path.read_bytes()).hexdigest()}  {path.relative_to(site).as_posix()}\n' for path in files))
        archive = Path(scratch) / 'flora-calendar.zip'
        with zipfile.ZipFile(archive, 'w', zipfile.ZIP_DEFLATED, compresslevel=9) as out:
            for path in sorted(site.rglob('*')):
                if path.is_file():
                    out.write(path, path.relative_to(site).as_posix())
        destination = OUTPUT / site.name
        if destination.exists():
            shutil.rmtree(destination)
        shutil.move(str(site), destination)
        archive.replace(OUTPUT / archive.name)
    print(f'Upload directory: {destination}\nZIP: {OUTPUT / "flora-calendar.zip"}')


if __name__ == '__main__':
    main()
