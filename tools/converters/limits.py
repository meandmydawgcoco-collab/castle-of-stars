"""limits.py: Mario 64 never lets Mario step where there is no floor below; Odyssey does. So: invisible walls on every floor
edge that has no floor at any height beyond it (where there is a higher one, a real wall leads up to it)."""
import numpy as np
def floor_at(F, x, z, top):
    """is there any floor of F (n,3,3) under x z, no higher than top?"""
    a, b, c = F[:, 0], F[:, 1], F[:, 2]; d = (b[:, 2] - c[:, 2]) * (a[:, 0] - c[:, 0]) + (c[:, 0] - b[:, 0]) * (a[:, 2] - c[:, 2])
    u = ((b[:, 2] - c[:, 2]) * (x - c[:, 0]) + (c[:, 0] - b[:, 0]) * (z - c[:, 2])) / d; v = ((c[:, 2] - a[:, 2]) * (x - c[:, 0]) + (a[:, 0] - c[:, 0]) * (z - c[:, 2])) / d
    w = 1 - u - v; e = -1e-6; hit = (u >= e) & (v >= e) & (w >= e); return bool((hit & (u * a[:, 1] + v * b[:, 1] + w * c[:, 1] <= top + 1)).any())
def walls(tri, up=6000.0, step=4.0, piece=16.0):
    n = np.cross(tri[:, 1] - tri[:, 0], tri[:, 2] - tri[:, 0]); L = np.linalg.norm(n, axis=1); F = tri[(L > 1e-6) & (n[:, 1] > 0.01 * L)]; out = []; top = tri[:, :, 1].max() + up
    for t in F:
        for i in range(3):
            p, q, o = t[i], t[(i + 1) % 3], t[(i + 2) % 3]; e = (q - p)[[0, 2]]; l = np.hypot(*e)
            if l < 1: continue
            s = np.array([e[1], -e[0]]) / l; s = -s if s @ (o - p)[[0, 2]] > 0 else s; k = max(int(np.ceil(l / piece)), 1); open_ = []
            for j in range(k):
                m = p + (q - p) * (j + .5) / k; open_.append(not floor_at(F, m[0] + s[0] * step, m[2] + s[1] * step, np.inf))
            j = 0
            while j < k:
                if not open_[j]: j += 1; continue
                g = j
                while g < k and open_[g]: g += 1
                a, b = p + (q - p) * j / k, p + (q - p) * g / k; A, B = a.copy(), b.copy(); A[1] = B[1] = top; quad = [[a, b, B], [a, B, A]]
                if np.cross(b - a, B - a)[[0, 2]] @ s > 0: quad = [[b, a, A], [b, A, B]]
                out += quad; j = g
    return np.array(out).reshape(-1, 3, 3)
