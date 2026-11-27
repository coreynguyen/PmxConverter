#!/usr/bin/env python3
"""Semantic PMX diff: compares geometry, skinning (as bone->weight maps),
materials, textures, bones. Ignores index widths / deform type encoding."""
import sys, math
sys.path.insert(0, __import__('os').path.dirname(__file__))
from pmxcheck import parse

def wmap(v, B):
    m = {}
    for b, w in zip(v[1], v[2]):
        if b is None or b < 0 or w <= 0: continue
        name = B[b][1] if b < len(B) else b
        m[name] = m.get(name, 0) + w
    t = sum(m.values()) or 1
    return {k: x / t for k, x in m.items()}

def close(a, b, eps=1e-4): return all(abs(x - y) <= eps * max(1, abs(x), abs(y)) for x, y in zip(a, b))

a = parse(sys.argv[1], quiet=True); b = parse(sys.argv[2], quiet=True)
rep = []
def R(m): rep.append(m)
if len(a['V']) != len(b['V']): R(f"vertex count {len(a['V'])} vs {len(b['V'])}")
else:
    pos = nrm = uv = sk = 0; worst = 0
    for i, (x, y) in enumerate(zip(a['V'], b['V'])):
        if not close(x[0], y[0]): pos += 1
        if not close(x[3], y[3]): nrm += 1
        if not close(x[4], y[4]): uv += 1
        wa, wb = wmap(x, a['B']), wmap(y, b['B'])
        keys = set(wa) | set(wb)
        d = max((abs(wa.get(k, 0) - wb.get(k, 0)) for k in keys), default=0)
        worst = max(worst, d)
        if d > 1e-3: sk += 1
    R(f"verts: pos_diff={pos} nrm_diff={nrm} uv_diff={uv} skin_diff={sk} worst_skin_delta={worst:.4f}")
R("faces: " + ("same" if a['F'] == b['F'] else f"DIFF ({len(a['F'])} vs {len(b['F'])})"))
R("textures: " + ("same" if a['T'] == b['T'] else f"DIFF {a['T'][:5]} vs {b['T'][:5]}"))
R("materials: " + ("same" if [(m[0], m[1], m[3]) for m in a['M']] == [(m[0], m[1], m[3]) for m in b['M']] else "DIFF"))
ba = [(x[0], x[1], x[2]) for x in a['B']]; bb = [(x[0], x[1], x[2]) for x in b['B']]
if ba == bb:
    bp = sum(1 for x, y in zip(a['B'], b['B']) if not close(x[3], y[3]))
    R(f"bones: same names/parents, pos_diff={bp}")
else:
    nd = sum(1 for x, y in zip(ba, bb) if x != y)
    R(f"bones: DIFF count {len(ba)} vs {len(bb)}, {nd} differ; first: " + str(next(((x, y) for x, y in zip(ba, bb) if x != y), None)))
R(f"morphs {len(a['MO'])} vs {len(b['MO'])}, frames {[f[2] for f in a['D']]} vs {[f[2] for f in b['D']]}, uv+ {a['nuv']} vs {b['nuv']}")
print('\n'.join('  ' + x for x in rep))
