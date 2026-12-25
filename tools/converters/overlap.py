"""which triangles touch a cube (separating axes), many at once"""
import numpy as np
def touch(tri, centre, half):
    """tri (n,3,3), centre (3,), half (3,) or number -> bool (n,)"""
    v = tri - centre; h = np.broadcast_to(np.asarray(half, float), 3)
    ok = np.all((v.min(1) <= h) & (v.max(1) >= -h), axis=1)
    e = np.roll(v, -1, 1) - v; n = np.cross(e[:, 0], e[:, 1])
    ok &= np.abs(np.einsum('ij,ij->i', n, v[:, 0])) <= np.abs(n) @ h + 1e-6
    for i in range(3):
        for a in range(3):
            ax = np.zeros((len(v), 3)); b, c = (a + 1) % 3, (a + 2) % 3; ax[:, b] = -e[:, i, c]; ax[:, c] = e[:, i, b]
            p = np.einsum('ij,ikj->ik', ax, v); r = np.abs(ax) @ h; ok &= (p.min(1) <= r + 1e-6) & (p.max(1) >= -r - 1e-6)
    return ok
