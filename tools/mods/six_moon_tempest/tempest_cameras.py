"""The five cameras of Six-Moon Tempest, one .glb of a single animated camera node each,
for `models.py new` (docs/modding/models.md "A camera for MOTION CAMERA").

    python tempest_cameras.py OUT_DIR

Each camera is an eye path and a target path in the layout's space (tempest_layout.py),
a cubic Bezier through its control points, walked with an ease in and out (smootherstep),
a key every frame, 0 to the beat's length (frame 0 is never shown, so N frames need N+1).
The glb stores translation and a level (no roll) rotation looking at the target.
"""

import json
import struct
import sys
from pathlib import Path

import numpy as np

import tempest_layout as L

# beat name -> (eye control points, target control points). 2 points is a straight line,
# 3 a quadratic curve, 4 a cubic.
CAMERAS = {
    # Low in front of Vyse (he faces +Z, so the camera is towards the enemies and looks back
    # at him), by the sigil, looking up his body and then the column of light into the sky.
    "draw": (
        [(-9, 2.5, 26), (-12, 3.5, 30)],
        [(0, 6, 0), (0, 44, 0)],
    ),
    # Behind him and over his right shoulder, above his head, looking out at the enemy line;
    # the view tilts up from the enemies to the arc of moons as they rise.
    "rise": (
        [(-8, 25, -24), (-7, 26, -28)],
        [(0, 18, L.ENEMY_Z), (0, 38, L.ENEMY_Z)],
    ),
    # Sweeping along the enemy line from the left to the right, from in front of it, the
    # target walking the line as the blades fall (moons are green to silver, left to right).
    "moonfall": (
        [(-52, 20, 12), (-14, 26, -30), (14, 26, -30), (52, 24, 12)],
        [(-26, 22, L.ENEMY_Z), (26, 18, L.ENEMY_Z)],
    ),
    # Low by Vyse's side, drifting a little, looking up at the full moon as the moons spiral
    # into it.
    "convergence": (
        [(-16, 3, 12), (14, 5, 18)],
        [(0, 36, L.ENEMY_Z), L.FULL_MOON],
    ),
    # A wide shot from Vyse's left and behind, across the whole slash (left of the line to
    # right of it), pulling a little back and up.
    "tempest": (
        [(30, 22, -5), (24, 26, -20)],
        [(0, 12, L.ENEMY_Z), (0, 11, L.ENEMY_Z + 2)],
    ),
}

TARGET_DISTANCE = 60.0      # how far past the eye the file's target lies (only its direction counts)


def smootherstep(u):
    return u * u * u * (u * (u * 6 - 15) + 10)


def bezier(points, u):
    p = np.array(points, float)
    while len(p) > 1:
        p = p[:-1] + (p[1:] - p[:-1]) * u
    return p[0]


def paths(name):
    """(eyes, targets) a frame, 0 to the beat's length."""
    beat = next(b for b in L.BEATS if b[0] == name)
    n = beat[2] - beat[1]
    eye_pts, tgt_pts = CAMERAS[name]
    us = [smootherstep(f / n) for f in range(n + 1)]
    return (np.array([bezier(eye_pts, u) for u in us]), np.array([bezier(tgt_pts, u) for u in us]))


def quaternion(forward):
    """xyzw of a level camera (it looks down its -Z, +Y up) looking along `forward`."""
    f = forward / np.linalg.norm(forward)
    right = np.cross(f, (0.0, 1.0, 0.0))
    right /= np.linalg.norm(right)
    up = np.cross(right, f)
    m = np.column_stack([right, up, -f])
    t = np.trace(m)
    if t > 0:
        s = np.sqrt(t + 1) * 2
        q = [(m[2, 1] - m[1, 2]) / s, (m[0, 2] - m[2, 0]) / s, (m[1, 0] - m[0, 1]) / s, s / 4]
    else:
        i = int(np.argmax(np.diag(m)))
        j, k = (i + 1) % 3, (i + 2) % 3
        s = np.sqrt(1 + m[i, i] - m[j, j] - m[k, k]) * 2
        q = [0.0] * 4
        q[i] = s / 4
        q[j] = (m[j, i] + m[i, j]) / s
        q[k] = (m[k, i] + m[i, k]) / s
        q[3] = (m[k, j] - m[j, k]) / s
    q = np.array(q)
    return q / np.linalg.norm(q)


def camera_glb(name):
    eyes, targets = paths(name)
    rots = []
    for e, t in zip(eyes, targets):
        q = quaternion(t - e)
        if rots and np.dot(q, rots[-1]) < 0:
            q = -q
        rots.append(q)
    times = np.arange(len(eyes), dtype="<f4") / L.FPS
    blob = bytearray()
    views, accessors = [], []

    def add(array, **acc):
        data = np.asarray(array, "<f4").tobytes()
        views.append({"buffer": 0, "byteOffset": len(blob), "byteLength": len(data)})
        blob.extend(data)
        accessors.append({"bufferView": len(views) - 1, "componentType": 5126, **acc})
        return len(accessors) - 1

    t_acc = add(times, count=len(times), type="SCALAR", min=[float(times.min())], max=[float(times.max())])
    e_acc = add(eyes, count=len(eyes), type="VEC3")
    r_acc = add(rots, count=len(rots), type="VEC4")
    j = {
        "asset": {"version": "2.0", "generator": "tempest_cameras.py"},
        "scene": 0, "scenes": [{"nodes": [0]}],
        "nodes": [{"name": name, "camera": 0, "extras": {"target_distance": TARGET_DISTANCE}}],
        "cameras": [{"type": "perspective", "perspective": {"yfov": np.radians(L.FOV_DEGREES), "znear": 1.0}}],
        "animations": [{"samplers": [{"input": t_acc, "output": e_acc, "interpolation": "LINEAR"},
                                     {"input": t_acc, "output": r_acc, "interpolation": "LINEAR"}],
                        "channels": [{"sampler": 0, "target": {"node": 0, "path": "translation"}},
                                     {"sampler": 1, "target": {"node": 0, "path": "rotation"}}]}],
        "buffers": [{"byteLength": len(blob)}], "bufferViews": views, "accessors": accessors,
    }
    js = json.dumps(j, separators=(",", ":")).encode()
    js += b" " * (-len(js) % 4)
    blob += bytes(-len(blob) % 4)
    total = 12 + 8 + len(js) + 8 + len(blob)
    return (struct.pack("<4sII", b"glTF", 2, total) + struct.pack("<I4s", len(js), b"JSON") + js
            + struct.pack("<I4s", len(blob), b"BIN\0") + bytes(blob))


def main():
    out = Path(sys.argv[1])
    out.mkdir(parents=True, exist_ok=True)
    for name, _, _, model_id in L.BEATS:
        (out / f"e{model_id:07d}.glb").write_bytes(camera_glb(name))
        print("wrote", out / f"e{model_id:07d}.glb")


if __name__ == "__main__":
    main()
