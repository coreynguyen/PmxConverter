#!/usr/bin/env python3
"""Independent PMX 2.0/2.1 structural validator + summary/dumper.
usage: pmxcheck.py file.pmx [--dump]
Checks: full consumption, index ranges, weight sums, face count %3,
material face total, string decodability, NaNs.
"""
import struct, sys, math, json

class R:
    def __init__(s, b): s.b = b; s.p = 0
    def take(s, n):
        if s.p + n > len(s.b): raise EOFError(f"read past end @{s.p} need {n}")
        v = s.b[s.p:s.p+n]; s.p += n; return v
    def u8(s): return s.take(1)[0]
    def i8(s): return struct.unpack('<b', s.take(1))[0]
    def u16(s): return struct.unpack('<H', s.take(2))[0]
    def i16(s): return struct.unpack('<h', s.take(2))[0]
    def i32(s): return struct.unpack('<i', s.take(4))[0]
    def f32(s): return struct.unpack('<f', s.take(4))[0]
    def vec(s, n): return struct.unpack('<%df' % n, s.take(4*n))

def parse(path, dump=False, quiet=False):
    b = open(path, 'rb').read(); r = R(b); errs = []; warn = []
    def E(m):
        errs.append(m)
    if r.take(4) != b'PMX ': raise ValueError('not PMX')
    ver = r.f32(); nflags = r.u8(); fl = list(r.take(nflags))
    enc, nuv, vsz, tsz, msz, bsz, mosz, rsz = fl[:8]
    def txt():
        n = r.i32()
        if n < 0 or n > 1 << 20: raise ValueError(f"bad str len {n} @{r.p}")
        raw = r.take(n)
        try: return raw.decode('utf-16-le' if enc == 0 else 'utf-8')
        except Exception as e: E(f"string decode @{r.p}: {e}"); return raw.decode('utf-16-le' if enc==0 else 'utf-8', 'replace')
    def idx(sz, signed=True):
        if sz == 1: return r.i8() if signed else r.u8()
        if sz == 2: return r.i16() if signed else r.u16()
        return r.i32()
    name = [txt() for _ in range(4)]
    nv = r.i32(); V = []
    wtypes = [0]*5
    for i in range(nv):
        pos = r.vec(3); nrm = r.vec(3); uv = r.vec(2); ext = [r.vec(4) for _ in range(nuv)]
        wt = r.u8()
        if wt > 4: raise ValueError(f"vertex {i} weight type {wt}")
        wtypes[wt] += 1
        if wt == 0: bones = [idx(bsz)]; ws = [1.0]
        elif wt == 1: bones = [idx(bsz), idx(bsz)]; w = r.f32(); ws = [w, 1-w]
        elif wt in (2, 4): bones = [idx(bsz) for _ in range(4)]; ws = list(r.vec(4))
        else: bones = [idx(bsz), idx(bsz)]; w = r.f32(); ws=[w,1-w]; r.vec(9)
        edge = r.f32()
        if any(map(math.isnan, pos + nrm + uv)): E(f"NaN in vertex {i}")
        V.append((pos, bones, ws, nrm, uv))
    nf = r.i32()
    if nf % 3: E(f"face index count {nf} not multiple of 3")
    F = [idx(vsz, False) for _ in range(nf)]
    bad = sum(1 for x in F if x < 0 or x >= nv)
    if bad: E(f"{bad} face indices out of range (nv={nv})")
    degen = sum(1 for k in range(0, nf - 2, 3) if len({F[k], F[k+1], F[k+2]}) < 3)
    nt = r.i32(); T = [txt() for _ in range(nt)]
    nm = r.i32(); M = []; ftot = 0
    for i in range(nm):
        jn, en = txt(), txt(); r.vec(4); r.vec(3); r.f32(); r.vec(3); r.u8(); r.vec(4); r.f32()
        ti = idx(tsz); si = idx(tsz); r.u8(); share = r.u8()
        toon = r.u8() if share else idx(tsz)
        cm = txt(); fc = r.i32(); ftot += fc
        for t in (ti, si) + (() if share else (toon,)):
            if t >= nt or t < -1: E(f"material {i} tex idx {t} out of range")
        if fc % 3: E(f"material {i} face count {fc} not /3")
        M.append((jn, en, ti, fc))
    if ftot != nf: E(f"material face total {ftot} != {nf}")
    nb = r.i32(); B = []
    for i in range(nb):
        jn, en = txt(), txt(); p = r.vec(3); par = idx(bsz); layer = r.i32(); f = r.u16()
        if f & 1: idx(bsz)
        else: r.vec(3)
        if f & 0x300: idx(bsz); r.f32()
        if f & 0x400: r.vec(3)
        if f & 0x800: r.vec(6)
        if f & 0x2000: r.i32()
        if f & 0x20:
            tgt = idx(bsz); r.i32(); r.f32(); nl = r.i32()
            if tgt >= nb or tgt < 0: E(f"bone {i} IK target {tgt} bad")
            for _ in range(nl):
                li = idx(bsz); lim = r.u8()
                if li >= nb or li < 0: E(f"bone {i} IK link {li} bad")
                if lim: r.vec(6)
        if par >= nb or par < -1: E(f"bone {i} parent {par} out of range")
        B.append((jn, en, par, p))
    for i, v in enumerate(V):
        for bi in v[1]:
            if bi >= nb or bi < -1: E(f"vertex {i} bone idx {bi} out of range (nb={nb})"); break
    wsum_bad = sum(1 for v in V if abs(sum(v[2]) - 1.0) > 1e-3)
    nmo = r.i32(); MO = []
    for i in range(nmo):
        jn, en = txt(), txt(); pan = r.u8(); typ = r.u8(); n = r.i32()
        for _ in range(n):
            if typ == 0: idx(mosz); r.f32()
            elif typ == 1:
                vi = idx(vsz, False); r.vec(3)
                if vi >= nv: E(f"morph {i} vertex {vi} oob")
            elif typ == 2: idx(bsz); r.vec(7)
            elif 3 <= typ <= 7: idx(vsz, False); r.vec(4)
            elif typ == 8: idx(msz); r.u8(); r.vec(28)
            elif typ == 9: idx(mosz); r.f32()
            elif typ == 10: idx(rsz); r.u8(); r.vec(6)
            else: raise ValueError(f"morph type {typ}")
        MO.append((jn, en, typ, n))
    nd = r.i32(); D = []
    for i in range(nd):
        jn, en = txt(), txt(); sp = r.u8(); n = r.i32()
        for _ in range(n):
            t = r.u8(); x = idx(bsz) if t == 0 else idx(mosz)
            if t == 0 and not (0 <= x < nb): E(f"frame {i} bone {x} oob")
            if t == 1 and not (0 <= x < nmo): E(f"frame {i} morph {x} oob")
        D.append((jn, en, n))
    nr = r.i32()
    for i in range(nr):
        txt(); txt(); bi = idx(bsz); r.u8(); r.u16(); r.u8(); r.vec(9); r.vec(5); r.u8()
        if bi >= nb: E(f"rigid {i} bone {bi} oob")
    nj = r.i32()
    for i in range(nj):
        txt(); txt(); t = r.u8(); a = idx(rsz); c = idx(rsz); r.vec(24)
        if a >= nr or c >= nr: E(f"joint {i} body oob")
    if r.p != len(b): E(f"trailing bytes: consumed {r.p} of {len(b)}")
    if not quiet: print(f"{path}: ver={ver:.1f} enc={'utf16' if enc==0 else 'utf8'} uv+={nuv} idx(v,t,m,b,mo,r)={vsz},{tsz},{msz},{bsz},{mosz},{rsz}")
    if not quiet: print(f"  name={name[0]!r}/{name[1]!r}")
    if not quiet: print(f"  verts={nv} wtypes={wtypes} wsum_bad={wsum_bad} faces={nf//3} degen={degen} tex={nt} mats={nm} bones={nb} morphs={nmo} frames={nd} rigid={nr} joints={nj}")
    if dump:
        print('  textures:', T)
        print('  bones:', [(b_[0], b_[1], b_[2]) for b_ in B][:400])
        print('  mats:', M)
        print('  frames:', D)
    if not quiet:
        for e in errs[:30]: print('  ERR', e)
        print('  RESULT', 'OK' if not errs else f'FAIL ({len(errs)} errors)')
    return dict(V=V, F=F, T=T, M=M, B=B, MO=MO, D=D, nr=nr, nj=nj, nuv=nuv, errs=errs, name=name)

def main():
    d = parse(sys.argv[1], '--dump' in sys.argv)
    return 1 if d['errs'] else 0

if __name__ == '__main__':
    try: sys.exit(main())
    except Exception as ex:
        print(f"{sys.argv[1]}: PARSE FAIL {type(ex).__name__}: {ex}"); sys.exit(3)
