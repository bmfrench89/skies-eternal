# Puts the Six-Moon Ring hall into the Sanctum room's glTF, ready for models.py import.
# python hall_graft.py ROOM.glb HALL.glb TEXDIR OUT.glb
#   ROOM.glb  models.py's export of field/a028e.mld (the file the Ring's field is copied from)
#   HALL.glb  hall_build.py's export
#   TEXDIR    hall_textures.py's images
# The room's floor and walls (the `ground` record), its crystal flowers (`walluv`), its
# slab (`wall`) and its picture of the sky (`pchangemot`, where the altar's alcove opens)
# lose their geometry; the hall's meshes become nodes of `ground`'s tree. The
# hall's images replace the room's images of the same names, so the file keeps its textures'
# sizes and formats, and takes no more texture memory than the disc's. Nothing else changes:
# the effects, the trigger boxes and the records keep their bytes.
import json, struct, sys, os

ROOM, HALL, TEX, OUT = sys.argv[1:5]


def read_glb(path):
    d = open(path, "rb").read()
    assert d[:4] == b"glTF", path
    n = struct.unpack("<I", d[12:16])[0]
    j = json.loads(d[20:20 + n])
    rest = d[20 + n:]
    binary = b""
    if len(rest) >= 8:
        bn = struct.unpack("<I", rest[:4])[0]
        binary = rest[8:8 + bn]
    return j, bytearray(binary)


def write_glb(path, j, binary):
    js = json.dumps(j, separators=(",", ":")).encode()
    js += b" " * ((4 - len(js) % 4) % 4)
    binary = bytes(binary) + b"\0" * ((4 - len(binary) % 4) % 4)
    total = 12 + 8 + len(js) + 8 + len(binary)
    with open(path, "wb") as f:
        f.write(struct.pack("<III", 0x46546C67, 2, total))
        f.write(struct.pack("<II", len(js), 0x4E4F534A)); f.write(js)
        f.write(struct.pack("<II", len(binary), 0x004E4942)); f.write(binary)


room, rbin = read_glb(ROOM)
hall, hbin = read_glb(HALL)


def append_view(data):
    """A new buffer view in the room's binary, 4-aligned."""
    while len(rbin) % 4:
        rbin.append(0)
    off = len(rbin)
    rbin.extend(data)
    room["bufferViews"].append({"buffer": 0, "byteOffset": off, "byteLength": len(data)})
    return len(room["bufferViews"]) - 1


nodes = room["nodes"]


def record_node(name):
    hits = [i for i in room["scenes"][0]["nodes"] if nodes[i].get("name") == name]
    assert len(hits) == 1, (name, hits)
    return hits[0]


def holder_of(rec):
    hs = [c for c in nodes[rec].get("children", []) if "model_reference" in (nodes[c].get("extras") or {})]
    assert hs, nodes[rec].get("name")
    return hs[0]


# ---- empty the old geometry
ground = record_node("ground")
g_holder = holder_of(ground)
g_root = nodes[g_holder]["children"][0]
g_mid = nodes[g_root]["children"][0]
print("ground tree:", nodes[g_root]["name"], "->", nodes[g_mid]["name"], len(nodes[g_mid].get("children", [])), "children")
nodes[g_mid]["children"] = []
for name in ("walluv", "wall", "pchangemot"):
    rec = record_node(name)
    h = holder_of(rec)
    for r in nodes[h]["children"]:
        nodes[r].pop("mesh", None)
        nodes[r]["children"] = []
    print(name, "emptied")

# ---- the hall's images: replace the room's images of the same names
img_index = {im.get("name"): i for i, im in enumerate(room["images"])}
tex_of = {}
for fn in sorted(os.listdir(TEX)):
    if not fn.endswith(".png"):
        continue
    name = fn[:-4]
    if name not in img_index:
        # a texture of the file no material of the export used: the importer still finds
        # it by name in the file's texture archive
        room["images"].append({"name": name})
        img_index[name] = len(room["images"]) - 1
    view = append_view(open(os.path.join(TEX, fn), "rb").read())
    im = room["images"][img_index[name]]
    im.pop("uri", None)
    im["bufferView"] = view
    im["mimeType"] = "image/png"
    # a texture on it that repeats both ways
    room.setdefault("samplers", [])
    rep = next((k for k, s in enumerate(room["samplers"]) if s.get("wrapS", 10497) == 10497 and s.get("wrapT", 10497) == 10497), None)
    if rep is None:
        room["samplers"].append({"wrapS": 10497, "wrapT": 10497})
        rep = len(room["samplers"]) - 1
    room["textures"].append({"source": img_index[name], "sampler": rep})
    tex_of[name] = len(room["textures"]) - 1

# ---- materials, one a texture: unlit, the texture times the vertex colour
mat_of = {}
for name, t in tex_of.items():
    room["materials"].append({
        "name": "hall_" + name,
        "pbrMetallicRoughness": {"baseColorTexture": {"index": t}, "baseColorFactor": [1, 1, 1, 1],
                                 "metallicFactor": 0.0, "roughnessFactor": 1.0},
        "doubleSided": True,
        "extensions": {"KHR_materials_unlit": {}},
        "extras": {"vertex_normals": True},
    })
    mat_of[name] = len(room["materials"]) - 1
if "KHR_materials_unlit" not in room.setdefault("extensionsUsed", []):
    room["extensionsUsed"].append("KHR_materials_unlit")

# ---- the hall's meshes: accessors and views copied across
acc_map = {}


def copy_accessor(i):
    if i in acc_map:
        return acc_map[i]
    a = dict(hall["accessors"][i])
    bv = hall["bufferViews"][a["bufferView"]]
    start = bv.get("byteOffset", 0)
    data = bytes(hbin[start:start + bv["byteLength"]])
    nv = append_view(data)
    if "byteStride" in bv:
        room["bufferViews"][nv]["byteStride"] = bv["byteStride"]
    if "target" in bv:
        room["bufferViews"][nv]["target"] = bv["target"]
    a["bufferView"] = nv
    room["accessors"].append(a)
    acc_map[i] = len(room["accessors"]) - 1
    return acc_map[i]


hall_mat_tex = []
for m in hall["materials"]:
    name = m["name"].split(".")[0]
    if name.endswith("_a"):
        name = name[:-2]
    assert name in mat_of, m["name"]
    hall_mat_tex.append(name)

total_vertices = 0
base = len(nodes)
new_children = []
for k, hn in enumerate(hall["nodes"]):
    if "mesh" not in hn:
        continue
    mesh = hall["meshes"][hn["mesh"]]
    prims = []
    for p in mesh["primitives"]:
        at = {key: copy_accessor(v) for key, v in p["attributes"].items() if key in ("POSITION", "NORMAL", "TEXCOORD_0", "COLOR_0")}
        q = {"attributes": at, "indices": copy_accessor(p["indices"]), "material": mat_of[hall_mat_tex[p["material"]]]}
        prims.append(q)
        total_vertices += hall["accessors"][p["attributes"]["POSITION"]]["count"]
    room["meshes"].append({"name": "hall_" + hn["name"], "primitives": prims})
    idx = len(nodes)
    nodes.append({"name": f"ground.0.node{2 + len(new_children)}", "mesh": len(room["meshes"]) - 1,
                  "extras": {"ninja_flags": 7}})
    # Blender's exporter may move or turn a node; the hall's are built in place
    assert all(abs(x) < 1e-6 for x in hn.get("translation", [0, 0, 0])), hn
    assert hn.get("rotation", [0, 0, 0, 1]) in ([0, 0, 0, 1], [0.0, 0.0, 0.0, 1.0]), hn
    new_children.append(idx)
    print(f"  {hn['name']}: {sum(hall['accessors'][p['attributes']['POSITION']]['count'] for p in mesh['primitives'])} vertices")
nodes[g_mid]["children"] = new_children
room["buffers"] = [{"byteLength": len(rbin)}]
write_glb(OUT, room, rbin)
print(f"wrote {OUT}: {len(new_children)} hall nodes, {total_vertices} vertices, {len(tex_of)} images replaced")
