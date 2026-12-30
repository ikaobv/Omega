#!/usr/bin/env python3
"""Generates banner.bnr, the animated 3D banner shown by the 3DS HOME menu.

Usage: banner.py PYCGFX_DIR RIGHTEOUS_TTF [--cgfx FILE]

- PYCGFX_DIR: clone of https://github.com/skyfloogle/pycgfx (MIT)
- RIGHTEOUS_TTF: Righteous-Regular.ttf, from Google Fonts (OFL)
- Python packages: numpy, pillow, fonttools, mapbox_earcut, gltflib

The banner keeps the sound of the current banner.bnr. See
docs/build/3ds-cia.md.

Units are those of the HOME menu camera, at (0, 1, 44.786) with a vertical
field of view of 30 degrees: at z = 0 the screen measures 40 x 24, that is,
10 pixels per unit.
"""

import argparse
import json
import math
import os
import struct
import sys
import tempfile
from io import BytesIO

import mapbox_earcut
import numpy as np
from fontTools.pens.recordingPen import DecomposingRecordingPen
from fontTools.ttLib import TTFont
from PIL import Image, ImageDraw, ImageFont

ASSETS = os.path.dirname(os.path.abspath(__file__))
MAX_CGFX_SIZE = 0x80000

# The HOME menu plays 60 frames per second
FRAMES = 480

# Surface: z = cos(r) on a square, as in the logo. It has the same shape
# after a quarter turn, so a quarter turn is enough for a seamless loop.
CELLS = 18
STEPS = 36
SURFACE_HALF_SIDE = 7.4
SURFACE_HEIGHT = 1.8
SURFACE_TILT = math.radians(24)
SURFACE_Y = 4.6

# Text
TITLE = "Delta integrale"
TITLE_WIDTH = 21.5
TITLE_BASELINE = -4.6
TITLE_DEPTH = 1.4
SUBTITLE = "A fork of Omega and Epsilon"
SUBTITLE_WIDTH = 16
SUBTITLE_Y = -6.8
SWAY = math.radians(18)

RED = (216, 36, 52)
BLUE = (62, 72, 160)
LINE = (34, 26, 52)
TITLE_FRONT = (214, 32, 48)
TITLE_SIDE = (128, 14, 30)
SUBTITLE_COLOR = (56, 58, 66)

SURFACE_TEXTURE_SIZE = 128
CELL_PIXELS = SURFACE_TEXTURE_SIZE // CELLS

# Second texture: the subtitle and, below it, the colors of the title
LABEL_SIZE = (256, 64)
SUBTITLE_ROWS = 40
FRONT_UV = (0.25, 56 / 64)
SIDE_UV = (0.75, 56 / 64)


def surface(x, y):
    """Height of the logo's function, with x and y between -1 and 1"""
    return np.cos(np.pi * np.sqrt(2) * np.hypot(x, y))


def surface_texture():
    side = SURFACE_TEXTURE_SIZE
    image = Image.new("RGB", (side, side), LINE)
    draw = ImageDraw.Draw(image)
    p = CELL_PIXELS
    for j in range(CELLS):
        for i in range(CELLS):
            x, y = (2 * (k + 0.5) / CELLS - 1 for k in (i, j))
            t = (float(surface(x, y)) + 1) / 2
            color = tuple(round(b + (r - b) * t) for r, b in zip(RED, BLUE))
            draw.rectangle((i * p + 1, j * p + 1, i * p + p - 1, j * p + p - 1), color)
    return image


def surface_mesh():
    n = STEPS + 1
    u, v = np.meshgrid(np.linspace(-1, 1, n), np.linspace(-1, 1, n))
    r = np.hypot(u, v)
    k = np.pi * np.sqrt(2)
    # Derivative of cos(k r), divided by r
    slope = np.where(r > 1e-9, -k * np.sin(k * r) / np.maximum(r, 1e-9), 0)
    scale = SURFACE_HEIGHT / SURFACE_HALF_SIDE
    normals = np.stack([-slope * u * scale, np.ones_like(u), -slope * v * scale], -1)
    normals /= np.linalg.norm(normals, axis=-1, keepdims=True)
    positions = np.stack(
        [u * SURFACE_HALF_SIDE, surface(u, v) * SURFACE_HEIGHT, v * SURFACE_HALF_SIDE],
        -1,
    )
    # Show a corner to the camera, as in the logo
    c = math.sqrt(0.5)
    turn = np.array([[c, 0, c], [0, 1, 0], [-c, 0, c]])
    used = (CELLS * CELL_PIXELS + 1) / SURFACE_TEXTURE_SIZE
    texcoords = np.stack([(u + 1) / 2 * used, (v + 1) / 2 * used], -1)
    faces = []
    for j in range(STEPS):
        for i in range(STEPS):
            a, b, d, e = j * n + i, j * n + i + 1, (j + 1) * n + i, (j + 1) * n + i + 1
            faces += [(a, d, b), (b, d, e)]
    return (
        positions.reshape(-1, 3) @ turn.T,
        normals.reshape(-1, 3) @ turn.T,
        texcoords.reshape(-1, 2),
        np.array(faces),
    )


def bezier(points, steps):
    """Points of a Bezier curve of any degree, without the first one"""
    result = []
    for s in range(1, steps + 1):
        t = s / steps
        level = [np.array(p, float) for p in points]
        while len(level) > 1:
            level = [(1 - t) * a + t * b for a, b in zip(level, level[1:])]
        result.append(tuple(level[0]))
    return result


def glyph_contours(font, text, curve_steps=4):
    """Contours of each glyph, as arrays of points"""
    glyphs, cmap, metrics = font.getGlyphSet(), font.getBestCmap(), font["hmtx"]
    result, x = [], 0
    for char in text:
        name = cmap[ord(char)]
        pen = DecomposingRecordingPen(glyphs)
        glyphs[name].draw(pen)
        contours, current = [], []
        for op, args in pen.value:
            if op in ("moveTo", "lineTo"):
                current.append(args[0])
            elif op == "qCurveTo":
                controls, end = args[:-1], args[-1]
                for k, control in enumerate(controls):
                    stop = end
                    if k + 1 < len(controls):
                        stop = tuple((a + b) / 2 for a, b in zip(control, controls[k + 1]))
                    current += bezier([current[-1], control, stop], curve_steps)
            elif op == "curveTo":
                current += bezier([current[-1], *args], 2 * curve_steps)
            else:
                points = [
                    p for k, p in enumerate(current) if math.dist(p, current[k - 1]) > 1
                ]
                if len(points) > 2:
                    contours.append(np.array(points, float) + (x, 0))
                current = []
        result.append(contours)
        x += metrics[name][0]
    return result


def signed_area(points):
    x, y = points.T
    return 0.5 * float(np.sum(x * np.roll(y, -1) - np.roll(x, -1) * y))


def inside(point, polygon):
    x, y = point
    odd = False
    for (x0, y0), (x1, y1) in zip(polygon, np.roll(polygon, -1, 0)):
        if (y0 > y) != (y1 > y) and x < (x1 - x0) * (y - y0) / (y1 - y0) + x0:
            odd = not odd
    return odd


def title_mesh(font):
    glyphs = glyph_contours(font, TITLE)
    points = np.concatenate([c for contours in glyphs for c in contours])
    left, right = points[:, 0].min(), points[:, 0].max()
    scale = TITLE_WIDTH / (right - left)
    center = np.array([(left + right) / 2, 0])
    z = TITLE_DEPTH / 2
    positions, normals, texcoords, faces = [], [], [], []

    def add(vertices, vertex_normals, uv, triangles):
        base = len(positions)
        positions.extend(vertices)
        normals.extend(vertex_normals)
        texcoords.extend([uv] * len(vertices))
        faces.extend(tuple(base + int(k) for k in t) for t in triangles)

    for contours in glyphs:
        contours = [(c - center) * scale + (0, TITLE_BASELINE) for c in contours]
        depth = [sum(inside(c[0], o) for o in contours if o is not c) for c in contours]
        # Outer contours counterclockwise and holes clockwise
        contours = [
            c if (signed_area(c) > 0) == (d % 2 == 0) else c[::-1]
            for c, d in zip(contours, depth)
        ]
        for c, d in zip(contours, depth):
            if d % 2 == 0:
                rings = [c] + [
                    o
                    for o, e in zip(contours, depth)
                    if e == d + 1 and inside(o[0], c)
                ]
                flat = np.concatenate(rings)
                ends = np.cumsum([len(r) for r in rings]).astype(np.uint32)
                triangles = mapbox_earcut.triangulate_float64(flat, ends).reshape(-1, 3)
                for side in (1, -1):
                    add(
                        [(x, y, side * z) for x, y in flat],
                        [(0, 0, side)] * len(flat),
                        FRONT_UV,
                        [
                            t if side * signed_area(flat[t]) > 0 else t[::-1]
                            for t in triangles
                        ],
                    )
            # Sides, smooth on curves and with sharp corners
            edges = np.roll(c, -1, 0) - c
            out = np.stack([edges[:, 1], -edges[:, 0]], -1)
            out /= np.linalg.norm(out, axis=1, keepdims=True)
            for k in range(len(c)):
                following = (k + 1) % len(c)
                ends = []
                for neighbor in (out[k - 1], out[following]):
                    normal = out[k]
                    if neighbor @ out[k] > 0.8:
                        normal = (neighbor + out[k]) / np.linalg.norm(neighbor + out[k])
                    ends.append((*normal, 0))
                (ax, ay), (bx, by) = c[k], c[following]
                add(
                    [(ax, ay, z), (ax, ay, -z), (bx, by, -z), (bx, by, z)],
                    [ends[0], ends[0], ends[1], ends[1]],
                    SIDE_UV,
                    [(0, 1, 2), (0, 2, 3)],
                )
    return tuple(np.array(a) for a in (positions, normals, texcoords, faces))


def label_texture(font_path):
    size = 40
    while True:
        font = ImageFont.truetype(font_path, size)
        box = font.getbbox(SUBTITLE)
        if box[2] - box[0] <= LABEL_SIZE[0] - 4 and box[3] - box[1] < SUBTITLE_ROWS:
            break
        size -= 1
    mask = Image.new("L", LABEL_SIZE, 0)
    ImageDraw.Draw(mask).text(
        (LABEL_SIZE[0] / 2, SUBTITLE_ROWS / 2), SUBTITLE, 255, font, anchor="mm"
    )
    image = Image.new("RGBA", LABEL_SIZE, SUBTITLE_COLOR)
    image.putalpha(mask)
    draw = ImageDraw.Draw(image)
    draw.rectangle((0, 48, 127, 63), TITLE_FRONT + (255,))
    draw.rectangle((128, 48, 255, 63), TITLE_SIDE + (255,))
    return image


def subtitle_mesh():
    w = SUBTITLE_WIDTH / 2
    h = SUBTITLE_WIDTH * SUBTITLE_ROWS / LABEL_SIZE[0] / 2
    v = SUBTITLE_ROWS / LABEL_SIZE[1]
    y, z = SUBTITLE_Y, TITLE_DEPTH / 2
    return (
        np.array([(-w, y + h, z), (-w, y - h, z), (w, y - h, z), (w, y + h, z)]),
        np.array([(0, 0, 1)] * 4),
        np.array([(0, 0), (0, v), (1, v), (1, 0)]),
        np.array([(0, 1, 2), (0, 2, 3)]),
    )


def make_glb(meshes, images, path):
    """Writes a .glb; meshes are (name, geometry, image, blend, two sides)"""
    blob, views, accessors = bytearray(), [], []

    def view(data):
        blob.extend(b"\0" * (-len(blob) % 4))
        views.append({"buffer": 0, "byteOffset": len(blob), "byteLength": len(data)})
        blob.extend(data)
        return len(views) - 1

    def accessor(array, kind, component):
        dtype = {5126: "<f4", 5123: "<u2"}[component]
        accessors.append(
            {
                "bufferView": view(array.astype(dtype).tobytes()),
                "byteOffset": 0,
                "componentType": component,
                "count": len(array),
                "type": kind,
            }
        )
        if kind == "VEC3":
            accessors[-1]["min"] = array.min(0).tolist()
            accessors[-1]["max"] = array.max(0).tolist()
        return len(accessors) - 1

    gltf_meshes, materials = [], []
    for name, (positions, normals, uvs, faces), image, blend, double in meshes:
        assert len(positions) * (2 if double else 1) < 65536
        primitive = {
            "attributes": {
                "POSITION": accessor(positions, "VEC3", 5126),
                "NORMAL": accessor(normals, "VEC3", 5126),
                "TEXCOORD_0": accessor(uvs, "VEC2", 5126),
            },
            "indices": accessor(faces.reshape(-1), "SCALAR", 5123),
            "material": len(materials),
        }
        gltf_meshes.append({"name": name, "primitives": [primitive]})
        materials.append(
            {
                "name": name + "Material",
                "alphaMode": "BLEND" if blend else "OPAQUE",
                "doubleSided": double,
                "pbrMetallicRoughness": {
                    "baseColorTexture": {"index": image},
                    "roughnessFactor": 1,
                },
            }
        )
    gltf_images = []
    for name, image in images:
        png = BytesIO()
        image.save(png, "PNG")
        gltf_images.append(
            {"name": name, "mimeType": "image/png", "bufferView": view(png.getvalue())}
        )
    # The rotations are placeholders: see set_animation
    times = accessor(np.array([0, FRAMES / 60]), "SCALAR", 5126)
    still = accessor(np.array([(0, 0, 0, 1)] * 2), "VEC4", 5126)
    document = {
        "asset": {"version": "2.0"},
        "scene": 0,
        "scenes": [{"nodes": [0, 2]}],
        "nodes": [
            {
                "name": "SurfaceTilt",
                "translation": [0, SURFACE_Y, 0],
                "rotation": [
                    math.sin(SURFACE_TILT / 2),
                    0,
                    0,
                    math.cos(SURFACE_TILT / 2),
                ],
                "children": [1],
            },
            {"name": "Surface", "mesh": 0},
            {"name": "Text", "children": [3, 4]},
            {"name": "Title", "mesh": 1},
            {"name": "Subtitle", "mesh": 2},
        ],
        "meshes": gltf_meshes,
        "materials": materials,
        "textures": [{"source": k, "sampler": 0} for k in range(len(images))],
        "samplers": [
            {"magFilter": 9729, "minFilter": 9729, "wrapS": 33071, "wrapT": 33071}
        ],
        "images": gltf_images,
        "animations": [
            {
                "samplers": [{"input": times, "output": still}],
                "channels": [
                    {"sampler": 0, "target": {"node": n, "path": "rotation"}}
                    for n in (1, 2)
                ],
            }
        ],
        "accessors": accessors,
        "bufferViews": views,
    }
    blob.extend(b"\0" * (-len(blob) % 4))
    document["buffers"] = [{"byteLength": len(blob)}]
    text = json.dumps(document).encode()
    text += b" " * (-len(text) % 4)
    with open(path, "wb") as f:
        f.write(b"glTF" + struct.pack("<II", 2, 28 + len(text) + len(blob)))
        f.write(struct.pack("<I", len(text)) + b"JSON" + text)
        f.write(struct.pack("<I", len(blob)) + b"BIN\0" + blob)


def surface_angle(frame):
    return math.pi / 2 * frame / FRAMES


def text_angle(frame):
    return SWAY * math.sin(2 * math.pi * frame / FRAMES)


def set_animation(cgfx, key_class):
    """Writes the angles directly: going through quaternions is ambiguous at
    the 90 degrees of the last frame of the surface"""
    animation = cgfx.data.skeletal_animations["COMMON"]
    for name, angle, step in (
        ("Surface", surface_angle, FRAMES),
        ("Text", text_angle, FRAMES // 32),
    ):
        bone = animation.member_animations_data[name]
        for curve, value in (
            (bone.rot_x, lambda frame: 0),
            (bone.rot_y, angle),
            (bone.rot_z, lambda frame: 0),
        ):
            curve.segments[0].keys[:] = [
                key_class(frame, value(frame)) for frame in range(0, FRAMES + 1, step)
            ]


def set_lighting(cgfx, vector_class, color_class):
    # From above and behind the camera
    direction = np.array([-0.25, -0.65, -0.72])
    direction /= np.linalg.norm(direction)
    light = cgfx.data.lights["TheLight"]
    light.position_or_direction = vector_class(*(float(v) for v in direction))
    materials = cgfx.data.models["COMMON"].materials
    for name in materials:
        ambient, diffuse = (1, 0) if "Subtitle" in name else (0.66, 0.38)
        color = materials[name].material_color
        color.ambient = color_class(ambient, ambient, ambient, 1)
        color.diffuse = color_class(diffuse, diffuse, diffuse, 1)
        # No specular highlights: they wash the colors out
        color.constant[0] = color_class(0, 0, 0, 1)


def lz11_compress(data):
    """LZ11, looking only at the last 64 matches of each 3 bytes"""
    out = bytearray(b"\x11" + len(data).to_bytes(3, "little"))
    table, position = {}, 0
    while position < len(data):
        flag_at, flags = len(out), 0
        out.append(0)
        for bit in range(8):
            if position >= len(data):
                break
            best, source = 1, 0
            limit = min(0x1000, len(data) - position)
            for k in reversed(table.get(data[position : position + 3], [])[-64:]):
                if position - k > 0x1000:
                    break
                length = 3
                while length < limit and data[k + length] == data[position + length]:
                    length += 1
                if length > best and length <= limit:
                    best, source = length, k
                    if best == limit:
                        break
            if best == 1:
                out.append(data[position])
            else:
                flags |= 0x80 >> bit
                back = position - source - 1
                if best <= 0x10:
                    out += ((best - 1) << 12 | back).to_bytes(2, "big")
                elif best <= 0x110:
                    out += ((best - 0x11) << 12 | back).to_bytes(3, "big")
                else:
                    out += (1 << 28 | (best - 0x111) << 12 | back).to_bytes(4, "big")
            for k in range(position, min(position + best, len(data) - 2)):
                table.setdefault(data[k : k + 3], []).append(k)
            position += best
        out[flag_at] = flags
    return bytes(out)


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("pycgfx")
    parser.add_argument("font")
    parser.add_argument("--cgfx", help="also write the uncompressed model here")
    args = parser.parse_args()

    # The converter is the main.py of pycgfx
    sys.path.insert(0, args.pycgfx)
    import gltflib
    import main as pycgfx
    from cgfx.canm import StepLinear64Key
    from cgfx.shared import ColorFloat, Vector3

    with tempfile.TemporaryDirectory() as folder:
        glb = os.path.join(folder, "banner.glb")
        make_glb(
            [
                ("Surface", surface_mesh(), 0, False, True),
                ("Title", title_mesh(TTFont(args.font)), 1, False, False),
                ("Subtitle", subtitle_mesh(), 1, True, False),
            ],
            [("surface", surface_texture()), ("label", label_texture(args.font))],
            glb,
        )
        model = pycgfx.convert_gltf(gltflib.GLTF.load(glb, load_file_resources=True))
    set_animation(model, StepLinear64Key)
    set_lighting(model, Vector3, ColorFloat)
    data = pycgfx.write(model)
    if len(data) > MAX_CGFX_SIZE:
        sys.exit(f"The model has {len(data)} bytes; the maximum is {MAX_CGFX_SIZE}")
    if args.cgfx:
        with open(args.cgfx, "wb") as f:
            f.write(data)

    path = os.path.join(ASSETS, "banner.bnr")
    with open(path, "rb") as f:
        old = f.read()
    sound = old[struct.unpack_from("<I", old, 0x84)[0] :]
    assert old[:4] == b"CBMD" and sound[:4] == b"CWAV"
    compressed = lz11_compress(data)
    header = bytearray(0x88)
    header[:4] = b"CBMD"
    struct.pack_into("<I", header, 8, len(header))
    padding = b"\0" * (-(len(header) + len(compressed)) % 16)
    struct.pack_into("<I", header, 0x84, len(header) + len(compressed) + len(padding))
    with open(path, "wb") as f:
        f.write(header + compressed + padding + sound)
    print(f"Model: {len(data)} bytes, {len(compressed)} compressed")


if __name__ == "__main__":
    main()
