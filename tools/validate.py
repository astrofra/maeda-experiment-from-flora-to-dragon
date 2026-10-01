#!/usr/bin/env python3
"""Rebuild references, verify preservation and compare Java/SDL output."""
import argparse
import hashlib
import json
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import zipfile
from PIL import Image, ImageFilter

ROOT = Path(__file__).resolve().parents[1]


def verify_external_layout(binary):
    jar = ROOT / 'desktop/build/flora-reference.jar'
    with zipfile.ZipFile(jar) as archive:
        if any(name.endswith('.gif') for name in archive.namelist()):
            raise AssertionError('Java media must remain external to the code JAR')
    with tempfile.TemporaryDirectory(prefix='flora assets é ') as temporary:
        root = Path(temporary)
        elsewhere = root / 'unrelated working directory'
        elsewhere.mkdir()
        scenario = root / 'scenario.txt'
        scenario.write_text('0 0 0 0 10 1 initial\n')
        for label, artifact in (('native', binary), ('java', jar)):
            installed = root / label
            installed.mkdir()
            target = installed / artifact.name
            shutil.copy2(artifact, target)
            shutil.copytree(artifact.parent / 'assets', installed / 'assets')
            output = installed / 'captures'
            output.mkdir()
            command = [str(target)] if label == 'native' else ['java', '-jar', str(target)]
            command += ['--fixtures', str(scenario), str(output)]
            subprocess.run(command, cwd=elsewhere, check=True, capture_output=True, timeout=20)
            suffix = '.ppm' if label == 'native' else '.png'
            atlas = Image.open(output / ('decoded-assets' + suffix)).convert('RGBA')
            reference = Image.open(ROOT / 'desktop/build/fixtures/decoded-assets.png').convert('RGBA')
            if atlas.tobytes() != reference.tobytes():
                raise AssertionError('Relocated asset rendering differs: ' + label)
            asset = installed / 'assets/ims/r7.gif'
            asset.unlink()
            for condition in ('missing', 'invalid'):
                if condition == 'invalid':
                    asset.write_bytes(b'This is not a GIF.')
                result = subprocess.run(command, cwd=elsewhere, capture_output=True, text=True, timeout=20)
                if result.returncode != 1 or 'r7.gif' not in result.stderr:
                    raise AssertionError(label + ' did not clearly reject a ' + condition + ' asset')
    return 'Both ports: relocation with spaces/Unicode, missing and invalid GIF checks passed'


def compare(java_dir, cpp_dir):
    report = []
    for geometry in sorted(java_dir.glob('*.geometry')):
        name = geometry.stem
        if geometry.read_bytes() != (cpp_dir / geometry.name).read_bytes():
            raise AssertionError('Polygon/color mismatch: ' + name)
        a = Image.open(java_dir / (name + '.png')).convert('RGB')
        b = Image.open(cpp_dir / (name + '.ppm')).convert('RGB')
        if a.size != (400, 400) or b.size != a.size:
            raise AssertionError('Unexpected image dimensions')
        ap, bp = a.load(), b.load()
        differences = 0
        for y in range(400):
            for x in range(400):
                if ap[x, y] != bp[x, y]:
                    differences += 1
        if differences > 1600:
            raise AssertionError('More than 1% raster difference: ' + name)
        # Every differing pixel must be within two pixels of a Java color edge.
        edge = Image.new('L', a.size)
        ep = edge.load()
        for y in range(1, 399):
            for x in range(1, 399):
                if any(ap[x,y] != ap[x+dx,y+dy] for dx,dy in ((-1,0),(1,0),(0,-1),(0,1))):
                    ep[x,y] = 255
        near_edge = edge.filter(ImageFilter.MaxFilter(5)).load()
        off_edge = sum(ap[x,y] != bp[x,y] and not near_edge[x,y]
                       for y in range(400) for x in range(400))
        if off_edge:
            raise AssertionError('Raster mismatch away from contour: ' + name)
        report.append(dict(scenario=name, geometry_and_colors_exact=True,
                           different_pixels=differences, different_percent=differences / 1600,
                           differences_away_from_edges=off_edge))
    if len(report) != 18:
        raise AssertionError('Expected all 18 comparison frames')
    atlas_a = Image.open(java_dir / 'decoded-assets.png').convert('RGBA')
    atlas_b = Image.open(cpp_dir / 'decoded-assets.ppm').convert('RGBA')
    if atlas_a.tobytes() != atlas_b.tobytes():
        raise AssertionError('STB decoding differs from Java ImageIO')
    return dict(asset_decode='22 GIFs: Java ImageIO and vendored STB pixels match exactly',
                geometry='All 18 frames: exact polygon coordinates and colors',
                raster_tolerance='At most 1% differing pixels, all within 2 pixels of a Java contour',
                comparisons=report)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--binary', type=Path, default=ROOT / 'native-sdl2/build/bin/flora')
    parser.add_argument('--report', type=Path)
    args = parser.parse_args()
    archived = (ROOT / 'archive/manifest.jsonl').read_text().splitlines()
    for line in archived:
        item = json.loads(line)
        data = (ROOT / item['local_path']).read_bytes()
        if hashlib.sha256(data).hexdigest() != item['sha256']:
            raise AssertionError('Archive hash mismatch: ' + item['local_path'])
    java_dir = ROOT / 'desktop/build/fixtures'
    cpp_dir = ROOT / 'native-sdl2/build/comparison'
    cpp_dir.mkdir(parents=True, exist_ok=True)
    scenario = str(ROOT / 'tools/scenarios.txt')
    subprocess.run([str(ROOT / 'run-java.sh'), '--fixtures', scenario, str(java_dir)],
                   cwd='/tmp' if sys.platform != 'win32' else str(ROOT), check=True)
    subprocess.run([str(args.binary.resolve()), '--fixtures', scenario, str(cpp_dir)],
                   cwd='/tmp' if sys.platform != 'win32' else str(ROOT), check=True)
    for directory in (args.binary.resolve().parent / 'assets/ims', ROOT / 'desktop/build/assets/ims'):
        for original in (ROOT / 'archive/assets/ims').glob('*.gif'):
            copied = directory / original.name
            if copied.read_bytes() != original.read_bytes():
                raise AssertionError('Runtime asset differs from the original: ' + str(copied))
    result = compare(java_dir, cpp_dir)
    result['archive_sha256'] = f'All {len(archived)} original files verified'
    result['runtime_assets'] = '22 external GIFs per port: byte-identical copies of the originals'
    result['resource_layout'] = verify_external_layout(args.binary.resolve())
    rendered = json.dumps(result, indent=2) + '\n'
    if args.report:
        args.report.write_text(rendered)
    print(rendered)


if __name__ == '__main__':
    main()
