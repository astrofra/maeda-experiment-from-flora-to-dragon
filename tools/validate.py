#!/usr/bin/env python3
"""Rebuild references, verify preservation and compare Java/SDL output."""
import argparse
import hashlib
import json
from pathlib import Path
import subprocess
import sys
from PIL import Image, ImageFilter

ROOT = Path(__file__).resolve().parents[1]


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
    for line in (ROOT / 'archive/manifest.jsonl').read_text().splitlines():
        item = json.loads(line)
        data = (ROOT / item['local_path']).read_bytes()
        if hashlib.sha256(data).hexdigest() != item['sha256']:
            raise AssertionError('Archive hash mismatch: ' + item['local_path'])
    generated = ROOT / 'native-sdl2/src/gif_data.hpp'
    previous = generated.read_bytes()
    subprocess.run([sys.executable, str(ROOT / 'tools/embed_assets.py')], check=True)
    if previous != generated.read_bytes():
        raise AssertionError('Embedded GIF data was stale; it has been regenerated')
    java_dir = ROOT / 'desktop/build/fixtures'
    cpp_dir = ROOT / 'native-sdl2/build/comparison'
    cpp_dir.mkdir(parents=True, exist_ok=True)
    scenario = str(ROOT / 'tools/scenarios.txt')
    subprocess.run([str(ROOT / 'run-java.sh'), '--fixtures', scenario, str(java_dir)],
                   cwd='/tmp' if sys.platform != 'win32' else str(ROOT), check=True)
    subprocess.run([str(args.binary.resolve()), '--fixtures', scenario, str(cpp_dir)],
                   cwd='/tmp' if sys.platform != 'win32' else str(ROOT), check=True)
    result = compare(java_dir, cpp_dir)
    result['archive_sha256'] = 'All 29 original files verified'
    result['embedded_gifs'] = 'Regeneration is byte-identical'
    rendered = json.dumps(result, indent=2) + '\n'
    if args.report:
        args.report.write_text(rendered)
    print(rendered)


if __name__ == '__main__':
    main()
