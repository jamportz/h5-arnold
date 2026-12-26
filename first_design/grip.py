"""grip.py -- the hand's joints in Python (the same as plugin/hand.h), and a pinch: angles that bring the thumb's pad and a finger's pad together."""
import numpy as np
from scipy.optimize import minimize
r_ = np.pi / 180; u = lambda v: np.asarray(v, float) / np.linalg.norm(v)
def turn(v, k, a): c, s = np.cos(a), np.sin(a); return v * c + np.cross(k, v) * s + k * (k @ v) * (1 - c)
L = [(3.10, 2.25, 1.70), (3.35, 2.45, 1.75), (2.85, 2.10, 1.60)]
def solve(a):
    F, A = [], []
    for k in range(3):
        s = a[k * 4 + 3] * r_; b = 0; d = np.array([np.sin(s), np.cos(s), 0]); ax = np.array([np.cos(s), -np.sin(s), 0]); p = [np.array([2.45 - 2.45 * k, 8.35 if k == 1 else 7.95, 0.05])]
        for i in range(3): b += a[k * 4 + i] * r_; p.append(p[-1] + turn(d, ax, b) * L[k][i])
        F.append(p); A.append(ax)
    e, p = a[14] * r_, a[15] * r_; d = np.array([np.sin(e) * np.cos(p), np.cos(e), np.sin(e) * np.sin(p)]); inn = u([-0.55, 0.35, 0.55]); ax = u(np.cross(d, inn))
    T = [np.array([2.25, 1.55, 0.45])]; T.append(T[-1] + d * 2.75); T.append(T[-1] + turn(d, ax, a[12] * r_) * 2.75); T.append(T[-1] + turn(d, ax, (a[12] + a[13]) * r_) * 1.75)
    return F, A, T, ax
def pad(j, ax): y = u(j[3] - j[2]); return u(np.cross(ax, y)), y
def pinch(gap=1.80, rest=(44, 58, 34, 2, 30, 38, 24, 0, 22, 30, 18, -7, 14, 28, 42, 60), w=0.004):
    """rest: the hand as it would like to be; gap: from the middle of one fingertip to the other's (their radii, the stem and a little squash)"""
    x0 = np.array(rest, float); free = [0, 1, 2, 3, 12, 13, 14, 15]; lo = np.array([0, 5, 0, -12, -10, 0, 15, 0]); hi = np.array([85, 95, 70, 14, 45, 70, 80, 100])
    def cost(v):
        a = x0.copy(); a[free] = v; F, A, T, tax = solve(a); q = T[3] - F[0][3]; l = np.linalg.norm(q); n1, y1 = pad(F[0], A[0]); n2, y2 = pad(T, tax); q = q / l
        return (l - gap) ** 2 + 0.9 * (1 - n1 @ q) + 0.9 * (1 + n2 @ q)  + w * np.sum((v - x0[free]) ** 2) * 0.1 + 10 * np.sum(np.maximum(lo - v, 0) ** 2 + np.maximum(v - hi, 0) ** 2)
    best = min((minimize(cost, x0[free] + np.random.default_rng(i).normal(0, 9, len(free)), method='Nelder-Mead', options=dict(maxiter=6000, xatol=1e-3, fatol=1e-7)) for i in range(8)), key=lambda m: m.fun)
    a = x0.copy(); a[free] = best.x; F, A, T, tax = solve(a); q = u(T[3] - F[0][3]); n1, y1 = pad(F[0], A[0]); n2, y2 = pad(T, tax)
    return dict(angles=[round(float(v), 2) for v in a], at=0.5 * (F[0][3] + T[3]) - 0.05 * q, line=q, along=u(y1 + y2), gap=float(np.linalg.norm(T[3] - F[0][3])), facing=(float(n1 @ q), float(-n2 @ q)), cost=float(best.fun))
if __name__ == '__main__':
    p = pinch(); print({k: (np.round(v, 2).tolist() if isinstance(v, np.ndarray) else v) for k, v in p.items()})
