#!/usr/bin/env python3
"""Verify method correspondence, CFR/bytecode semantics, Java images and SDL resources."""
import argparse
from collections import Counter
import hashlib
import importlib.util
import json
import os
from pathlib import Path
import platform
import random
import re
import shutil
import subprocess
import tempfile
from PIL import Image

ROOT=Path(__file__).resolve().parents[1]
PORT=ROOT/'native-cpp-faithful'
spec=importlib.util.spec_from_file_location('comparison_helpers',ROOT/'tools/validate-c17.py')
helpers=importlib.util.module_from_spec(spec); spec.loader.exec_module(helpers)
run,sha=helpers.run,helpers.sha


def correspondence():
    result={}
    for name in ('cal2','cal2panel','IdlePanel','Ctm','eint','efloat'):
        java=(ROOT/f'source/cfr/{name}.java').read_text()
        declarations=re.findall(r'^    (?:public )?(?:(?:void|boolean|int|float|Color) )?(\w+)\([^\n]*\) \{',java,re.M)
        cpp=(PORT/f'src/{name}.cpp').read_text()
        methods=re.findall(r'^.*?\b'+name+r'::(\w+)\(',cpp,re.M)
        assert Counter(declarations)==Counter(methods),(name,declarations,methods)
        result[name]={'source':f'source/cfr/{name}.java','counterpart':f'native-cpp-faithful/src/{name}.cpp','methods':declarations}
    return result


def compile_oracles(work):
    source=work/'oracle-src'; source.mkdir(exist_ok=True)
    classes=work/'oracle'; classes.mkdir(exist_ok=True)
    for name in ('cal2panel','Ctm','eint','efloat'):
        text=(ROOT/f'source/cfr/{name}.java').read_text().replace('System.currentTimeMillis()', 'TestClock.now()')
        if name=='cal2panel':
            text=text.replace('Date d = new Date();','Date d = new Date(124, TestClock.month - 1, TestClock.day);')
        if name=='Ctm':
            text=text.replace('    public void fill(Graphics g) {', '''    public void fill(Graphics g) {
        if (TestClock.geometry != null) {
            TestClock.geometry.print((g.getColor().getRGB() & 0xffffff) + " " + this.npts);
            for (int i = 0; i < this.npts; i++)
                TestClock.geometry.print(" " + this.xpts[i] + " " + this.ypts[i]);
            TestClock.geometry.println();
        }''')
        (source/(name+'.java')).write_text(text)
    # Headless AWT bridge. Original Thread and unrealized Panel.createImage are
    # the only lifecycle substitutions needed to execute the decompiled artwork.
    (source/'IdlePanel.java').write_text('''class IdlePanel extends java.awt.Panel {
    public int mx, my;
    public void start() {}
    @Override public java.awt.Image createImage(int w, int h) {
        return new java.awt.image.BufferedImage(w,h,java.awt.image.BufferedImage.TYPE_INT_RGB);
    }
}''')
    numeric=(PORT/'tests/NumericReference.java').read_text().replace('    static long time;',
        '    static long time;\n    static int month=1, day=1;\n    static java.io.PrintWriter geometry;')
    (source/'NumericReference.java').write_text(numeric)
    shutil.copy2(PORT/'tests/LegacyOracle.java',source/'LegacyOracle.java')
    run(['javac','--release','21','-d',classes,*sorted(source.glob('*.java'))])
    bytecode=work/'bytecode-oracle'; bytecode.mkdir(exist_ok=True)
    run(['javac','--release','21','-cp',ROOT/'archive/classes','-d',bytecode,PORT/'tests/CtmReference.java'])
    return classes,bytecode


def numeric(work,classes,binary):
    rng=random.Random(1717)
    rows=[(0,2,'15.5242',84),(0,1,'208.079',295),(1,0,'0',0),(1999,0,'0',0),(2000,0,'0',0),(2001,0,'0',0)]
    clock=2001
    for _ in range(1200):
        clock+=rng.choice((0,1,5,16,33,333,1999,2000,2001,5000))
        rows.append((clock,rng.choice((0,0,0,1,2,9)),rng.choice(('15.5242','-3.84251','0','260.864','0.321751','114.983')),rng.randrange(349)))
    for op in (-1,-2,-3):
        clock+=3000
        for offset in (0,1,333,751,1733,2001):
            rows.append((clock+offset,op if offset==0 else 0,'-3.84251',-97))
    # int subtraction and long product wrap, including a backwards wall-clock jump.
    clock+=5000
    rows.extend([(clock,1,'0',-2147483648),(clock+1,1,'1',2147483647),
                 (clock+2,0,'0',0),(clock-10000000,0,'0',0)])
    source=work/'numeric.txt'; source.write_text(''.join(' '.join(map(str,row))+'\n' for row in rows))
    java=run(['java','-cp',classes,'NumericReference',source]).stdout
    cpp=run([binary,'numeric',source]).stdout
    (work/'numeric-java.txt').write_text(java); (work/'numeric-cpp.txt').write_text(cpp)
    assert java==cpp,'Easing state differs; inspect numeric-java.txt and numeric-cpp.txt'
    return {'samples':len(rows),'result':'Exact float bits, integer values, a/b/cx/t/donep; constructors, next, rewind, set, val',
            'input_sha256':sha(source),'output_sha256':hashlib.sha256(java.encode()).hexdigest()}


def resources(binary,work):
    original=ROOT/'archive/assets/ims'
    assert len(list(original.glob('*.gif')))==22
    for asset in original.glob('*.gif'): assert asset.read_bytes()==(binary.parent/'assets/ims'/asset.name).read_bytes()
    env={**os.environ,'SDL_VIDEODRIVER':'dummy'}
    with tempfile.TemporaryDirectory(prefix='Flora faithful é space ') as tmp:
        dest=Path(tmp)/'application'; dest.mkdir()
        exe=dest/binary.name; shutil.copy2(binary,exe)
        shutil.copytree(binary.parent/'assets',dest/'assets')
        run([exe,'--smoke-test'],cwd=tmp,env=env)
        run([exe,'--date','2024-02-29','--time','0','--frames','1','--snapshot',Path(tmp)/'frame.ppm'],cwd=tmp,env=env)
        run([exe,'--time','0','--frames','1'],cwd=tmp,env=env)
        assert not (Path(tmp)/'0').exists(), '--time must not imply a snapshot'
        asset=dest/'assets/ims/r7.gif'; asset.unlink()
        for condition in ('missing','corrupt'):
            if condition=='corrupt': asset.write_bytes(b'invalid GIF')
            error=run([exe,'--frames','1'],cwd=tmp,env=env,fail=True)
            assert 'r7.gif' in error.stderr
    for args in (['--date','2026-02-29'],['--scale','0'],['--time','-1'],['--unknown'],['--snapshot']):
        run([binary,*args],env=env,fail=True)
    for content in ('10 0 0 0 1 1 -\n9 0 0 0 1 1 -\n','0 0 0 0 1 1 ../escape\n','0 0 0 0 2 30 invalid\n','9999999999999999999999999 0 0 0 1 1 -\n'):
        path=work/'invalid.txt'; path.write_text(content)
        run([binary,'--fixtures',path,work],fail=True)
    return '22 original external GIFs; relocation with Unicode/spaces; missing/corrupt GIFs and invalid inputs rejected'


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--build-dir',type=Path,default=PORT/'build')
    parser.add_argument('--report',type=Path,default=ROOT/'evidence/cpp-faithful-comparison.json')
    args=parser.parse_args(); build=args.build_dir.resolve()
    work=build/'validation'; work.mkdir(parents=True,exist_ok=True)
    binary=build/'bin/flora'; probes=build/'bin/flora-probes'
    run(['cmake','--build',build,'--parallel']); run(['ctest','--test-dir',build,'--output-on-failure'])
    inventory=correspondence()
    classes,bytecode=compile_oracles(work)
    cpp=run([probes,'ctm']).stdout
    java=run(['java','-cp',str(bytecode)+os.pathsep+str(ROOT/'archive/classes'),'CtmReference']).stdout
    (work/'ctm-java.txt').write_text(java); (work/'ctm-cpp.txt').write_text(cpp)
    assert java==cpp,'Original Ctm bytecode differs; inspect ctm-java.txt and ctm-cpp.txt'
    numeric_result=numeric(work,classes,probes)
    print('Original Ctm bytecode and CFR easing states match',flush=True)
    cases={}
    for label,scenario in helpers.write_scenarios(work).items():
        java_dir=work/label/'java'; cpp_dir=work/label/'cpp'
        java_dir.mkdir(parents=True,exist_ok=True); cpp_dir.mkdir(parents=True,exist_ok=True)
        run(['java','-Djava.awt.headless=true','-cp',classes,'LegacyOracle',scenario,java_dir,ROOT/'archive/assets/ims'])
        run([binary,'--fixtures',scenario,cpp_dir])
        assert Image.open(java_dir/'decoded-assets.png').convert('RGB').tobytes()==Image.open(cpp_dir/'decoded-assets.ppm').convert('RGB').tobytes()
        frames={}
        for line in scenario.read_text().splitlines():
            if not line.strip() or line.startswith('#'): continue
            name=line.split()[6]
            if name!='-':
                frame=helpers.compare(java_dir/(name+'.png'),cpp_dir/(name+'.ppm'))
                frame['cpp_ppm_sha256']=frame.pop('c17_ppm_sha256'); frames[name]=frame
        cases[label]={'scenario_sha256':sha(scenario),'frames':frames}
        print(f'{label}: {len(frames)} exact geometry/color traces',flush=True)
    archives=[json.loads(line) for line in (ROOT/'archive/manifest.jsonl').read_text().splitlines()]
    for item in archives: assert sha(ROOT/item['local_path'])==item['sha256']
    resources_result=resources(binary,work)
    commands=json.loads((build/'compile_commands.json').read_text())
    assert all('-std=c++11' in c['command'] or '/std:' in c['command'] for c in commands)
    report={'date':'2026-10-02','platform':platform.platform(),'compiler':run(['c++','--version']).stdout.splitlines()[0],
        'sanitized':any('-fsanitize=address,undefined' in c['command'] for c in commands),
        'method_correspondence':inventory,'numeric':numeric_result,
        'ctm_bytecode':'Exact matrix float bits, points, stack restoration/bounds, growth, fixed-point wrap; actual archived Ctm.class',
        'oracle':'CFR classes with test clock/date injection and fill tracing; headless AWT Panel bridge; transformations in this validator',
        'cases':cases,'resources':resources_result,'original_hashes_verified':len(archives),
        'source_sha256':{str(p.relative_to(ROOT)):sha(p) for p in sorted((PORT/'src').glob('*'))},
        'oracle_source_sha256':{p.name:sha(p) for p in sorted((work/'oracle-src').glob('*.java'))},
        'limits':['AWT edge coverage differs; under 1.5% pixels and only within the documented contour band.',
                  'Controlled time samples do not establish historical JVM cadence or native live timing identity.',
                  'SDL main-thread lifecycle replaces unsafe applet threading; only macOS arm64 executed.']}
    args.report.write_text(json.dumps(report,indent=2)+'\n')
    total=sum(len(c['frames']) for c in cases.values())
    worst=max(f['different_percent'] for c in cases.values() for f in c['frames'].values())
    print(f'PASS: {sum(len(c["methods"]) for c in inventory.values())} recovered methods, {numeric_result["samples"]} numeric samples, {total} frames, worst raster {worst:.6f}%')

if __name__=='__main__': main()
