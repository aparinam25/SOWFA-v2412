#!/usr/bin/env python3
"""Compare rotor loads: standalone OpenFAST (BEM) vs SOWFA actuator line + OpenFAST.
Averages over t >= 40 s."""
def load(f):
    L = open(f).read().splitlines()
    i = [k for k, l in enumerate(L) if l.startswith('Time')][0]
    h = L[i].split()
    return h, [list(map(float, l.split())) for l in L[i + 2:] if l.strip()]

hr, r = load('reference/NREL5MW_ref.out')
hs, s = load('case/openfast/NREL5MW.0.out')
print(f"{'':10s} {'OpenFAST BEM':>14s} {'SOWFA ALM':>12s}   diff")
for c in ['RtAeroFxh', 'RtAeroPwr']:
    a = [x[hr.index(c)] for x in r if x[0] >= 40]
    b = [x[hs.index(c)] for x in s if x[0] >= 40]
    A, B = sum(a) / len(a), sum(b) / len(b)
    print(f"{c:10s} {A:14.4g} {B:12.4g}   {100 * (B - A) / A:+.1f}%")
print("\nNote: the default mesh is deliberately coarse (dx = D/7, eps = 36 m) so it")
print("runs in ~1 min; coarse actuator lines over-predict loads. Halving dx and eps")
print("moves the result toward the BEM reference (see README-v2412.md).")
