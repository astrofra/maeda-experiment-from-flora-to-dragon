#!/usr/bin/env python3
"""Compare the independent C17 port with fresh executions of unchanged Java.

Requires Python 3, Pillow, a JDK and a built native-c17 tree. Never imports,
reads or executes the earlier native implementation or its validator.
"""
import argparse
import hashlib
import json
import os
from pathlib import Path
import platform
import random
import shutil
import subprocess
import tempfile

from PIL import Image, ImageChops, ImageDraw, ImageFilter

ROOT = Path(__file__).resolve().parents[1]


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def run(args, *, cwd=ROOT, env=None, fail=False):
    result = subprocess.run([str(x) for x in args], cwd=cwd, env=env,
                            capture_output=True, text=True, timeout=180)
    if (result.returncode == 0) == fail:
        raise RuntimeError(f"Unexpected exit {result.returncode}: {args}\n{result.stdout}\n{result.stderr}")
    return result


def compare(java, native):
    if java.with_suffix('.geometry').read_bytes() != native.with_suffix('.geometry').read_bytes():
        raise AssertionError(f"Geometry/color mismatch: {java.stem}")
    a = Image.open(java).convert('RGB')
    b = Image.open(native).convert('RGB')
    diff = ImageChops.difference(a, b)
    r, g, blue = diff.split()
    mask = ImageChops.lighter(ImageChops.lighter(r, g), blue).point(lambda v: 255 if v else 0)
    count = mask.histogram()[255]
    boundary = Image.new('L', a.size)
    draw = ImageDraw.Draw(boundary)
    polygons = 0
    for line in java.with_suffix('.geometry').read_text().splitlines():
        values = [int(v) for v in line.split()]
        assert len(values) == 2 + values[1] * 2
        points = list(zip(values[2::2], values[3::2]))
        draw.line(points + points[:1], fill=255, width=3)
        polygons += 1
    assert polygons == 13
    boundary = boundary.filter(ImageFilter.MaxFilter(3))
    away = ImageChops.subtract(mask, boundary).histogram()[255]
    assert away == 0, (java.stem, 'differences away from contours', away)
    assert count / (400*400) < .015, (java.stem, 'coverage exceeds 1.5%', count)
    return {'different_pixels': count, 'different_percent': count/1600,
            'away_from_contour_band': away, 'geometry_sha256': sha(java.with_suffix('.geometry')),
            'java_png_sha256': sha(java), 'c17_ppm_sha256': sha(native)}


def write_scenarios(work):
    scenarios = {'baseline': ROOT/'tools/scenarios.txt'}
    lines = ['# Generated boundary, date, off-canvas and repeated-release probes.']
    clock = 0
    for preset in range(8):
        for offset in (0, 1, 333, 1999, 2000, 2001):
            mouse = [(0,0), (200,200), (173,259), (-70,490), (400,0), (4096,-4096)][offset % 6]
            releases = 0 if offset else (0 if preset == 0 else 1)
            lines.append(f'{clock+offset} {mouse[0]} {mouse[1]} {releases} 2 29 p{preset}-t{offset}')
        clock += 3000
    for month in range(1,13):
        lines.append(f'{clock} 200 200 0 {month} 28 month-{month}')
        clock += 1
    lines += [f'{clock} 0 0 1 12 31 rapid-first',
              f'{clock} 0 0 1 12 31 rapid-same-time',
              f'{clock+1} 0 0 9 1 1 rapid-nine',
              f'{clock+2001} 0 0 0 1 1 rapid-settled',
              '1790852400000 200 200 0 10 1 epoch-time']
    path = work/'extended.txt'; path.write_text('\n'.join(lines)+'\n'); scenarios['extended'] = path
    checkpoints = (0, 1000, 1333, 2000, 2999, 3000, 5000, 6000, 8000)
    for label in ('30hz', '60hz', '144hz', 'jitter-stall'):
        if label.endswith('hz'):
            hz = int(label[:-2])
            times = {round(n*1000/hz) for n in range(8*hz+1)}
        else:
            rng = random.Random(1701)
            times = {0}; t = 0
            while t < 8000:
                t += rng.choice((3,5,11,17,33,57))
                if t <= 8000 and not 3500 < t < 4900: times.add(t)
        times.update(checkpoints)
        lines = []
        for t in sorted(times):
            name = f'checkpoint-{t}' if t in checkpoints else '-'
            # Interrupt at 2000 while the 1000-ms release is still interpolating.
            # Cross-rate agreement is only asserted again after it settles.
            releases = int(t in (1000, 2000, 6000))
            lines.append(f'{t} 0 0 {releases} 10 1 {name}')
        path = work/f'{label}.txt'; path.write_text('\n'.join(lines)+'\n'); scenarios[label] = path
    return scenarios


def numeric(work, build):
    rng = random.Random(1717)
    rows = [(0,2,'15.5242',84), (0,1,'208.079',295), (1,0,'0',0),
            (1999,0,'0',0), (2000,0,'0',0), (2001,0,'0',0)]
    clock = 2001
    for _ in range(1200):
        clock += rng.choice((0,1,5,16,33,333,1999,2000,2001,5000))
        rows.append((clock, rng.choice((0,0,0,1,2,9)),
                     rng.choice(('15.5242','-3.84251','0','260.864','0.321751','114.983')), rng.randrange(349)))
    source = work/'numeric.txt'; source.write_text(''.join(' '.join(map(str,row))+'\n' for row in rows))
    classes = work/'numeric-classes'; classes.mkdir(exist_ok=True)
    jar = ROOT/'desktop/build/flora-reference.jar'
    run(['javac','--release','21','-cp',jar,'-d',classes,ROOT/'native-c17/tests/NumericReference.java'])
    java = run(['java','-cp',str(classes)+os.pathsep+str(jar),'NumericReference',source]).stdout
    native = run([build/'flora-c17-numeric',source]).stdout
    assert java == native, 'Interpolator binary32/integer/state mismatch'
    (work/'numeric-java.txt').write_text(java)
    (work/'numeric-c17.txt').write_text(native)
    return {'samples':len(rows), 'float_bits_integer_values_and_internal_state':'exact',
            'input_sha256':sha(source), 'output_sha256':hashlib.sha256(java.encode()).hexdigest()}


def resources_and_failures(binary, work):
    original = ROOT/'archive/assets/ims'
    deployed = binary.parent/'assets/ims'
    names = sorted(p.name for p in original.glob('*.gif'))
    assert len(names) == 22
    hashes = {}
    for name in names:
        assert sha(original/name) == sha(deployed/name), name
        with Image.open(original/name) as image:
            assert image.n_frames == 1 and 'transparency' not in image.info
        hashes[name] = sha(original/name)
    env = {**os.environ, 'SDL_VIDEODRIVER':'dummy'}
    with tempfile.TemporaryDirectory(prefix='Flora C17 é space ') as tmp:
        dest = Path(tmp)/'application'; dest.mkdir()
        copied = dest/binary.name; shutil.copy2(binary,copied)
        shutil.copytree(binary.parent/'assets',dest/'assets')
        run([copied,'--smoke-test'],cwd=tmp,env=env)
        run([copied,'--date','2024-02-29','--time','0','--frames','1','--snapshot',Path(tmp)/'relocated.ppm'],cwd=tmp,env=env)
        asset = dest/'assets/ims/b0.gif'; original_bytes = asset.read_bytes(); asset.unlink()
        missing = run([copied,'--frames','1'],cwd=tmp,env=env,fail=True)
        assert 'b0.gif' in missing.stderr and 'asset' in missing.stderr.lower()
        asset.write_bytes(b'invalid GIF')
        corrupt = run([copied,'--frames','1'],cwd=tmp,env=env,fail=True)
        assert 'b0.gif' in corrupt.stderr and 'asset' in corrupt.stderr.lower()
        asset.write_bytes(original_bytes)
    failures = [ ['--date','2026-02-29'], ['--date','2024-02-30'], ['--date','1900-02-29'],
                 ['--date','2024-13-01'], ['--date','bad'], ['--scale','0'],
                 ['--frames','-1'], ['--time','-1'], ['--unknown','a'], ['--snapshot'] ]
    for args in failures: run([binary,*args],env=env,fail=True)
    for name, content in {'backwards':'10 0 0 0 1 1 -\n9 0 0 0 1 1 -\n',
                          'path':'0 0 0 0 1 1 ../escape\n',
                          'bad-fields':'0 0 0 0 2 30 invalid\n',
                          'overflow':'9999999999999999999999999 0 0 0 1 1 -\n'}.items():
        scenario = work/f'invalid-{name}.txt'; scenario.write_text(content)
        run([binary,'--fixtures',scenario,work],fail=True)
    return {'original_asset_sha256':hashes,'relocated_spaces_and_unicode':True,
            'missing_and_corrupt_assets_rejected':True,'invalid_cli_cases':len(failures),'invalid_scenario_cases':4}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--build-dir',type=Path,default=ROOT/'native-c17/build')
    parser.add_argument('--report',type=Path,default=ROOT/'evidence/c17-comparison.json')
    parser.add_argument('--save-references',action='store_true')
    args = parser.parse_args()
    build = args.build_dir.resolve(); binary = build/'bin/flora-c17'
    work = build/'validation'; work.mkdir(parents=True,exist_ok=True)
    run(['cmake','--build',build,'--config','Release','--parallel'])
    run(['ctest','--test-dir',build,'--output-on-failure'])
    scenarios = write_scenarios(work)
    results = {}
    for index,(label,scenario) in enumerate(scenarios.items()):
        java = work/label/'java'; native = work/label/'c17'
        java.mkdir(parents=True,exist_ok=True); native.mkdir(parents=True,exist_ok=True)
        if index == 0:
            run([ROOT/'run-java.sh','--fixtures',scenario,java])
        else:
            run(['java','-Djava.awt.headless=true','-jar',ROOT/'desktop/build/flora-reference.jar','--fixtures',scenario,java])
        run([binary,'--fixtures',scenario,native])
        atlas_j = Image.open(java/'decoded-assets.png').convert('RGB')
        atlas_c = Image.open(native/'decoded-assets.ppm').convert('RGB')
        assert atlas_j.tobytes() == atlas_c.tobytes(), f'{label} decoded assets mismatch'
        frames = {}
        for line in scenario.read_text().splitlines():
            if not line.strip() or line.startswith('#'): continue
            name = line.split()[6]
            if name != '-': frames[name] = compare(java/(name+'.png'),native/(name+'.ppm'))
        results[label] = {'scenario_sha256':sha(scenario),'captured_frames':len(frames),'frames':frames}
        print(f'{label}: {len(frames)} exact geometry/color traces; raster differences confined to contours',flush=True)
    stable = (0,1000,5000,6000,8000)
    for t in stable:
        hashes = {results[label]['frames'][f'checkpoint-{t}']['geometry_sha256']
                  for label in ('30hz','60hz','144hz','jitter-stall')}
        assert len(hashes) == 1, ('settled/canonical cadence mismatch', t)
    numeric_result = numeric(work,build)
    print(f"numeric: {numeric_result['samples']} bit-identical interpolation samples and states",flush=True)
    failures = resources_and_failures(binary,work)
    print('relocation and missing/corrupt assets: passed',flush=True)
    if args.save_references:
        ref = ROOT/'reference/c17'; ref.mkdir(exist_ok=True)
        for name in ('initial','transition','preset3'):
            a = Image.open(work/'baseline/java'/f'{name}.png').convert('RGB')
            b = Image.open(work/'baseline/c17'/f'{name}.ppm').convert('RGB')
            a.save(ref/f'java-{name}.png'); b.save(ref/f'c17-{name}.png')
    compile_commands = json.loads((build/'compile_commands.json').read_text())
    for command in compile_commands:
        assert Path(command['file']).suffix == '.c'
        assert '-std=c17' in command['command'] or '/std:c17' in command['command']
    report = {'date':'2026-10-01','platform':platform.platform(),
              'sdl':run([binary,'--version']).stdout.strip(),
              'build_dir':str(build.relative_to(ROOT)),
              'compiler':run(['cc','--version']).stdout.splitlines()[0],
              'sanitized':any('-fsanitize=address,undefined' in c['command'] for c in compile_commands),
              'source_sha256':{str(p.relative_to(ROOT)):sha(p) for p in sorted((ROOT/'desktop/src/main/java').glob('*.java'))},
              'c_source_sha256':{str(p.relative_to(ROOT)):sha(p) for p in sorted((ROOT/'native-c17/src').glob('*.[ch]'))},
              'numeric':numeric_result,'cases':results,'resources_and_failures':failures,
              'cadence':{'schedules':['30hz','60hz','144hz','jitter-stall'],
                         'equal_checkpoint_times':stable,
                         'interrupted_morphs':'Compared to Java at each schedule; last-sampled cx is intentionally schedule-dependent.',
                         'scope':'Controlled render timestamps, not physical-display cadence or historical applet speed.'},
              'limits':['Pixel coverage differs from AWT; exact geometry and color traces are the semantic oracle.',
                        'Contour band: width-3 polygon line dilated by a 3x3 maximum filter; under 1.5% different pixels per frame.',
                        'Only macOS arm64 tested; no Linux or Windows runtime claim.']}
    args.report.parent.mkdir(parents=True,exist_ok=True)
    args.report.write_text(json.dumps(report,indent=2)+'\n')
    total = sum(c['captured_frames'] for c in results.values())
    worst = max(f['different_percent'] for c in results.values() for f in c['frames'].values())
    print(f'PASS: {total} frames; largest raster difference {worst:.6f}%; report {args.report}',flush=True)


if __name__ == '__main__':
    main()
