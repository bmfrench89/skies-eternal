"""The Dragon Pearl's seven cameras: one for each beat, an eye and a target a frame.

A camera file is one node with two motions, the eye's places and the target's (new_model.py's
camera_file; the battle's MOTION CAMERA reads them). A beat of N frames needs N + 1 keys, since
frame 0 is never shown. The angle of view is always 60 degrees, up and down, and the picture
stays level.
"""

import struct

import numpy as np

import pearl_layout as L
from pearl_file import new_model, ninja, nw
from pearl_flight import LENGTH, Flight, blur, through

HIGH = np.array(L.HIGH)
# beat: [(frame, eye, target)], a smooth curve through them, softened over a few frames
KEYS = {
    # From above, where the whole sigil shows as it opens, down to a low place before her as the
    # pearl wakes at her feet and rises over her head.
    "sigil": [(0, (4, 47, 27), (0, 0, 3)), (13, (3, 44, 30), (0, 1, 4)), (30, (-9, 18, 42), (0, 13, 3)),
              (44, (-13, 7, 43), (0, 17, 2))],
    # Behind her, looking past her at the enemies: gold leaves the sigil on her left, silver on
    # her right, and the pearl draws the eye up.
    "flight": [(44, (-5, 15, -33), (0, 15, 20)), (56, (-5, 17, -36), (0, 23, 34)), (78, (-3, 20, -40), (0, 33, 52))],
    # Round the pearl on the enemies' side, Aika and her sigil small below, and back as the
    # dragons leave the coil over the picture's edges.
    "coil": [(78, (33, 33, 92), (0, 38, 55)), (96, (4, 42, 104), (0, 39, 55)), (112, (-20, 40, 109), (0, 39, 55))],
    # Before the enemy line, round Aika with room for her arms: gold comes down on her left, and
    # the view goes with its head, a little ahead of it.
    "gold sweep": [(112, (17, 14, 9), (54, 20, 62)), (117, (14, 14.5, 12.5), (45, 13, 58)),
                   (122, (8.5, 15, 16), (25, 12, 56)), (128, (1, 15.5, 17.5), (2, 13, 55)),
                   (136, (-7, 16, 16), (-12, 13.5, 55)), (146, (-13, 17, 12), (-18, 14.5, 55))],
    # From behind the line, with Aika in the distance: gold wheels round and comes back, silver
    # meets it.
    "silver sweep": [(146, (-30, 20, 107), (-58, 15, 46)), (151, (-27, 20, 109), (-50, 16, 45)),
                     (157, (-20, 20, 111), (-28, 14, 48)), (164, (-11, 20, 112), (-6, 13, 49)),
                     (173, (2, 19.5, 111), (4, 12.5, 49)), (183, (13, 19, 110), (8, 14, 49))],
    # Low by her side, up at the ring.
    "ring": [(183, (-25, 4.5, -19), (0, 31, 55)), (212, (-20, 3.5, -26), (0, 35, 55)),
             (240, (-15, 4, -32), (0, 36, 55))],
    # Wide, from behind her on the other side: the fall, the burst, the light going out.
    "fall": [(240, (24, 13, -27), (0, 32, 55)), (252, (25, 14, -29), (0, 17, 55)), (264, (27, 18, -33), (0, 15, 55)),
             (280, (29, 22, -38), (0, 14, 55))],
}
FARTHEST_TURN = 12.0        # degrees a frame that a view may turn
# How near an eye may come. The battle thins out whoever stands near a camera's eye, but never the
# one whose move it is, so Aika's own arm would swing through the picture.
AIKA_ROOM = 16.0            # from her middle, along the ground: an arm with the boomerang in it
DRAGON_ROOM = 16.0          # from a dragon's spine: its mane and claws reach 11


def path(beat):
    """(eyes, targets) of a beat, a row a frame from its first to its last."""
    name, first, last, _ = beat
    times = np.arange(first, last + 1, 1.0)
    keys = KEYS[name]
    return tuple(blur(through([(k[0], k[i]) for k in keys], times), 2.0) for i in (1, 2))


def watcher():
    """The eye that sees the models' row of each frame, 0 to the last beat's end.

    The effect clock moves the models, then the camera, and the picture is drawn with the camera
    of the frame before: a beat's first picture is still its predecessor's last view."""
    eyes = np.zeros((L.BEATS[-1][2] + 2, 3))
    for beat in L.BEATS:
        rows = path(beat)[0]
        eyes[beat[1] + 1:beat[2] + 2] = rows
    eyes[0] = eyes[1]
    return eyes


def clearance():
    """(from Aika, from a dragon's spine): the least that any eye keeps, over the whole scene.
    Stops when that is not room enough."""
    eyes = watcher()
    aika, spine = float(np.hypot(eyes[:, 0], eyes[:, 2]).min()), np.inf
    for flight in (Flight(tone, L.OUT, L.GONE) for tone in ("gold", "silver")):
        for f in range(L.OUT, L.GONE + 1):
            neck = flight.head(f)       # the head goes 10 units before it; the track has a sample every half unit
            body = flight.track[int(2 * max(flight.start, neck - LENGTH)):int(2 * min(flight.end, neck + 10)) + 1]
            if len(body):
                spine = min(spine, float(np.linalg.norm(body - eyes[f], axis=1).min()))
    if aika < AIKA_ROOM or spine < DRAGON_ROOM:
        raise ValueError(f"an eye comes {aika:.1f} units near Aika, {spine:.1f} near a dragon")
    return aika, spine


def camera_file(beat):
    """The beat's camera as the file MOTION CAMERA reads."""
    return path_file(f"e{beat[3]}", path(beat))


def path_file(name, rows_of_both):
    """A camera's eyes and targets, a row a frame, as that file (new_model.camera_file, without a glTF)."""
    chunks = []
    for rows in rows_of_both:
        chunks.append(nw.nmdm(len(rows), 3, 2, [{"pos": [(f, [float(v) for v in row])
                                                         for f, row in enumerate(rows)]}]))
    root = nw.WNode(0x06, (0.0, 0.0, 0.0), (0, 0, 0), (1.0, 1.0, 1.0))
    body, motions_at = new_model._lists_and_model(name, nw.njcm([root]), nw.njtl([]), [], len(chunks))
    patch = nw.Patch(body)
    for k, chunk in enumerate(chunks):
        patch.set_word(motions_at + 4 + 4 * k, patch.append(chunk))
    out = bytearray(patch.build([]))
    out += bytes(-len(out) % 32)            # an empty table of pictures: an offset of 0 stops the game
    struct.pack_into(">I", out, 0x10, len(out))
    return bytes(out + bytes(8))


def check(beat, data):
    """The file reads back to the path, its length is the beat's, and the view never jumps.
    Returns the greatest turn of the view, in degrees a frame."""
    record = ninja.ModelFile(data, f"e{beat[3]}").records[0]
    eyes, targets = path(beat)
    frames = beat[2] - beat[1]
    if len(record.motions) != 2 or any(m.frames != frames + 1 or len(m.nodes[0]["pos"]) != frames + 1
                                       for m in record.motions):
        raise ValueError(f"{beat[0]}: not {frames + 1} keys")
    for f in range(frames + 1):
        eye, target = new_model.sample_camera(record, 0, f)
        if max(np.abs(np.subtract(eye, eyes[f])).max(), np.abs(np.subtract(target, targets[f])).max()) > 1e-3:
            raise ValueError(f"{beat[0]}: frame {f} reads back elsewhere")
    view = targets - eyes
    view /= np.linalg.norm(view, axis=1)[:, None]
    turn = float(np.degrees(np.arccos(np.clip((view[1:] * view[:-1]).sum(1), -1, 1))).max())
    if turn > FARTHEST_TURN:
        raise ValueError(f"{beat[0]}: the view turns {turn:.1f} degrees in a frame")
    return turn
