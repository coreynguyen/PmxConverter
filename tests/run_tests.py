#!/usr/bin/env python3
"""pmxconv regression tests.

    python3 tests/run_tests.py path/to/pmxconv-cli [--corpus DIR]

Self-contained cases use generated OBJ files (no third-party models in the
repo). --corpus DIR additionally converts every model found under DIR and
validates each output with tools/pmxcheck.py, then re-reads the output PMX and
checks the round trip is lossless.
"""
import os, shutil, subprocess, sys, tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, '..', 'tools'))
from pmxcheck import parse  # noqa: E402

EXE = os.path.abspath(sys.argv[1]) if len(sys.argv) > 1 else None
CORPUS = sys.argv[sys.argv.index('--corpus') + 1] if '--corpus' in sys.argv else None
EXTS = ('.xps', '.mesh', '.ascii', '.pmx', '.obj', '.smd', '.3ds', '.yobj')
fails = 0


def run(*args, ok=True):
    r = subprocess.run([EXE, '-q', '--no-settings', *args], capture_output=True, text=True, errors='replace')
    if ok and r.returncode != 0:
        raise AssertionError(f'exit {r.returncode}: {r.stdout}{r.stderr}')
    return r


def check(name, fn):
    global fails
    try:
        fn()
        print(f'  ok    {name}')
    except Exception as e:  # noqa: BLE001
        fails += 1
        print(f'  FAIL  {name}: {e}')


def valid(path):
    d = parse(path, quiet=True)
    if d['errs']:
        raise AssertionError(f'{os.path.basename(path)}: ' + '; '.join(d['errs'][:3]))
    return d


PENTAGON = """# pentagon + triangle, v//n corners, negative indices
v 0 0 0
v 1 0 0
v 1.3 1 0
v 0.5 1.6 0
v -0.3 1 0
vn 0 0 1
usemtl a
f 1//1 2//1 3//1 4//1 5//1
f -5//-1 -4//-1 -3//-1
"""

QUAD_UV = """v 0 0 0
v 1 0 0
v 1 1 0
v 0 1 0
vt 0 0
vt 1 0
vt 1 1
vt 0 1
vn 0 0 1
usemtl m
f 1/1/1 2/2/1 3/3/1 4/4/1
"""


def tri_area(a, b, c):
    return abs((b[0] - a[0]) * (c[1] - a[1]) - (c[0] - a[0]) * (b[1] - a[1])) / 2


def main():
    if not EXE or not os.path.exists(EXE):
        print(__doc__)
        return 2
    tmp = tempfile.mkdtemp(prefix='pmxconv_test_')
    try:
        print(f'pmxconv tests ({EXE})')

        def pentagon():
            p = os.path.join(tmp, 'pentagon.obj'); open(p, 'w').write(PENTAGON)
            run('-o', tmp, p)
            d = valid(os.path.join(tmp, 'pentagon_new.pmx'))
            V, F = d['V'], d['F']
            assert len(F) == 12, f'{len(F) // 3} triangles, want 4'
            area = sum(tri_area(V[F[k]][0], V[F[k + 1]][0], V[F[k + 2]][0]) for k in range(0, 9, 3)) / 100.0
            assert abs(area - 1.78) < 1e-3, f'pentagon area {area} (fan triangulation broken)'
            assert all(abs(v[3][2] - 1.0) < 1e-6 for v in V), 'v//n normals lost'
        check('obj: 5-gon fan, v//n, negative indices', pentagon)

        def quad():
            p = os.path.join(tmp, 'quad.obj'); open(p, 'w').write(QUAD_UV)
            run('-o', tmp, p)
            d = valid(os.path.join(tmp, 'quad_new.pmx'))
            uvs = sorted({v[4] for v in d['V']})
            assert len(uvs) == 4, f'uvs {uvs}'
        check('obj: quad with uv', quad)

        def roundtrip():
            src = os.path.join(tmp, 'quad_new.pmx')
            rt = os.path.join(tmp, 'rt'); os.makedirs(rt, exist_ok=True)
            run('-o', rt, src)
            a, b = valid(src), valid(os.path.join(rt, 'quad_new_new.pmx'))
            assert [v[0] for v in a['V']] == [v[0] for v in b['V']] and a['F'] == b['F'], 'geometry changed'
            assert [x[1] for x in a['B']] == [x[1] for x in b['B']], 'bones changed'
        check('pmx: read -> write round trip', roundtrip)

        def merge():
            md = os.path.join(tmp, 'merge'); os.makedirs(md, exist_ok=True)
            run('--merge', '-o', md, os.path.join(tmp, 'pentagon.obj'), os.path.join(tmp, 'quad.obj'))
            d = valid(os.path.join(md, 'pentagon_merged.pmx'))
            assert len(d['F']) == 12 + 6 and len(d['M']) >= 2, f"faces {len(d['F'])}"
            assert max(d['F']) < len(d['V'])
        check('merge: two inputs, indices offset', merge)

        def unicode_path():
            ud = os.path.join(tmp, 'テスト フォルダ'); os.makedirs(ud, exist_ok=True)
            p = os.path.join(ud, 'モデル_é.obj'); shutil.copy(os.path.join(tmp, 'quad.obj'), p)
            run(p)
            valid(os.path.join(ud, 'モデル_é_new.pmx'))
        check('unicode file and folder names', unicode_path)

        def no_overwrite():
            nd = os.path.join(tmp, 'now'); os.makedirs(nd, exist_ok=True)
            q = os.path.join(tmp, 'quad.obj')
            run('-o', nd, q); run('--no-overwrite', '-o', nd, q)
            assert os.path.exists(os.path.join(nd, 'quad_new (2).pmx')), os.listdir(nd)
        check('--no-overwrite numbers outputs', no_overwrite)

        def corrupt():
            src = open(os.path.join(tmp, 'quad_new.pmx'), 'rb').read()
            for cut in (3, 20, 60, len(src) // 2, len(src) - 3):
                p = os.path.join(tmp, f'cut{cut}.pmx'); open(p, 'wb').write(src[:cut])
                r = run(p, ok=False)
                assert r.returncode == 1, f'truncated at {cut}: exit {r.returncode} {r.stderr[-200:]}'
            p = os.path.join(tmp, 'empty.xps'); open(p, 'wb').write(b'')
            assert run(p, ok=False).returncode == 1
        check('truncated / empty inputs fail cleanly', corrupt)

        if CORPUS:
            n = 0
            for root, _, names in os.walk(CORPUS):
                for nm in sorted(names):
                    if not nm.lower().endswith(EXTS) or nm.lower().endswith(('_new.pmx', '_merged.pmx')):
                        continue
                    path = os.path.join(root, nm); n += 1
                    out = os.path.join(tmp, 'corpus', str(n)); os.makedirs(out)

                    def one(path=path, out=out):
                        run('-o', out, path)
                        res = [f for f in os.listdir(out) if f.endswith('.pmx')]
                        a = valid(os.path.join(out, res[0]))
                        rt = os.path.join(out, 'rt'); os.makedirs(rt)
                        run('-o', rt, os.path.join(out, res[0]))
                        b = valid(os.path.join(rt, os.listdir(rt)[0]))
                        assert len(a['V']) == len(b['V']) and a['F'] == b['F'], 'round trip changed geometry'
                    check(f'corpus: {os.path.relpath(path, CORPUS)}', one)
    finally:
        shutil.rmtree(tmp, ignore_errors=True)
    print('all passed' if not fails else f'{fails} failed')
    return 1 if fails else 0


if __name__ == '__main__':
    sys.exit(main())
