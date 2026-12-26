"""Paint for clay: a picture where every point knows which spot of the body it lies on.

The skin was laid flat in Blender (sculpt_blender.py). `Sheet` turns that round: for each point of the picture it
finds the spot of the clay, its normal, how open it is and how far it bends, so a coat of paint is a function of
those. What no triangle covers takes the colour of its nearest neighbour, for the smaller sizes of the picture.
"""

import sys
from pathlib import Path

import numpy as np

HERE = Path(__file__).resolve().parent
PEARL = HERE.parents[1] / "dragon_pearl"
for folder in (HERE, PEARL):
    if str(folder) not in sys.path:
        sys.path.insert(0, str(folder))
from pearl_textures import mix, noise, opaque, smooth       # noqa: E402,F401  (for the painters)


def tone(*rgb):
    return np.array(rgb, float)


class Spots:
    """The points of one piece in the picture: where on it they are and what it looks like there."""

    def __init__(self, clay, rows, at):
        self.clay, self.rows, self.at = clay, rows, clay.onto(at, 3)
        self.way = clay.way(self.at, 0.05)
        self.open = clay.open_sky(self.at, self.way)
        self.near = clay.open_sky(self.at, self.way, reach=0.8, steps=3)
        self.bend = clay.hollow(self.at)

    def cloth(self, table, size, seed=0):
        """Noise that lies on the spot itself, not on the picture: no seam shows in it."""
        p = self.at / size
        n = len(table)
        out = 0.0
        for a, b in ((0, 1), (1, 2), (2, 0)):
            u, v = p[:, a] + 3.1 * seed, p[:, b] + 7.7 * seed
            out = out + table[(np.floor(v * n).astype(int)) % n, (np.floor(u * n).astype(int)) % n] \
                * np.abs(self.way[:, 3 - a - b])
        return out / np.abs(self.way).sum(1)


class Sheet:
    def __init__(self, skin, clays, size):
        """skin: what sculpt_blender.py wrote. clays: {piece: its clay}."""
        self.size, self.spots = size, {}
        taken = np.zeros((size, size), bool)
        for name, clay in clays.items():
            piece, rows, at = skin[name], [], []
            places = np.array(piece["places"])
            for face, flat in zip(piece["faces"], piece["uvs"]):
                q = np.array(flat) * size
                low = np.maximum(np.floor(q.min(0) - 0.5).astype(int), 0)
                high = np.minimum(np.ceil(q.max(0) + 0.5).astype(int), size)
                (xa, ya), (xb, yb), (xc, yc) = q
                area = (xb - xa) * (yc - ya) - (xc - xa) * (yb - ya)
                if abs(area) < 1e-9 or (high <= low).any():
                    continue
                x, y = np.meshgrid(np.arange(low[0], high[0]) + 0.5, np.arange(low[1], high[1]) + 0.5)
                b = ((x - xa) * (yc - ya) - (xc - xa) * (y - ya)) / area
                c = ((xb - xa) * (y - ya) - (x - xa) * (yb - ya)) / area
                w = np.stack([1 - b - c, b, c], axis=-1)
                own = (w >= -0.02).all(-1)
                yy, xx = np.nonzero(own)
                iy, ix = yy + low[1], xx + low[0]
                fresh = ~taken[iy, ix]
                taken[iy[fresh], ix[fresh]] = True
                rows.append(np.stack([iy[fresh], ix[fresh]], axis=1))
                at.append(w[yy[fresh], xx[fresh]] @ places[face])
            self.spots[name] = Spots(clay, np.concatenate(rows), np.concatenate(at))
        self.taken = taken

    def picture(self, coats, mipmaps=True):
        """coats: {piece: the colours of its spots, 0 to 1}."""
        n = self.size
        out, have = np.zeros((n, n, 3)), self.taken.copy()
        for name, colours in coats.items():
            r = self.spots[name].rows
            out[r[:, 0], r[:, 1]] = colours
        for _ in range(n):          # spread into what is empty
            if have.all():
                break
            total, count = np.zeros_like(out), np.zeros((n, n))
            for d in (-1, 1):
                for axis in (0, 1):
                    near = np.roll(have, d, axis)
                    total += np.roll(out, d, axis) * near[..., None]
                    count += near
            new = ~have & (count > 0)
            out[new] = total[new] / count[new][:, None]
            have |= new
        return opaque(np.clip(out, 0, 1), mipmaps=mipmaps)
