import bpy
import bmesh
import math
import os
import random

BASE_DIR = os.path.dirname(bpy.data.filepath) if bpy.data.filepath else os.getcwd()
OUT_DIR = os.path.join(BASE_DIR, "eage_assets", "asylum_v02")
MOD_DIR = os.path.join(OUT_DIR, "modules")
TEX_DIR = os.path.join(OUT_DIR, "textures")

RANDOM_SEED = 20261202


def clear_scene():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    for obj in list(bpy.data.objects):
        bpy.data.objects.remove(obj, do_unlink=True)
    for mesh in list(bpy.data.meshes):
        bpy.data.meshes.remove(mesh, do_unlink=True)
    for mat in list(bpy.data.materials):
        bpy.data.materials.remove(mat, do_unlink=True)
    for img in list(bpy.data.images):
        bpy.data.images.remove(img, do_unlink=True)


def ensure_dirs():
    os.makedirs(OUT_DIR, exist_ok=True)
    os.makedirs(MOD_DIR, exist_ok=True)
    os.makedirs(TEX_DIR, exist_ok=True)


def generate_textures():
    rng = random.Random(RANDOM_SEED)

    def make_png(name, size, pixel_fn, has_alpha=False):
        img = bpy.data.images.new(name=name, width=size, height=size, alpha=has_alpha)
        pixels = [0.0] * (size * size * 4)
        for y in range(size):
            v = y / float(size)
            for x in range(size):
                u = x / float(size)
                rgba = pixel_fn(u, v)
                idx = (y * size + x) * 4
                pixels[idx] = max(0.0, min(1.0, rgba[0]))
                pixels[idx + 1] = max(0.0, min(1.0, rgba[1]))
                pixels[idx + 2] = max(0.0, min(1.0, rgba[2]))
                pixels[idx + 3] = max(0.0, min(1.0, rgba[3] if len(rgba) > 3 else 1.0))
        img.pixels = pixels
        filepath = os.path.join(TEX_DIR, f"{name}.png")
        img.filepath_raw = filepath
        img.file_format = 'PNG'
        img.save()
        return img

    def brick_fn(u, v):
        rows = 16.0
        cols = 8.0
        row_idx = int(v * rows)
        v_local = (v * rows) % 1.0
        u_shifted = (u * cols + (0.5 if row_idx % 2 == 1 else 0.0))
        col_idx = int(u_shifted)
        u_local = u_shifted % 1.0

        mortar = (v_local < 0.11) or (u_local < 0.06)
        grain = rng.uniform(-0.04, 0.04)
        grime = 0.09 * math.sin(u * 13.0) * math.cos(v * 9.0) + max(0.0, (0.28 - v)) * 0.25

        if mortar:
            base = 0.28 + grain * 0.6 - grime * 0.4
            return (base * 0.95, base * 0.94, base * 0.90)

        brick_var = ((row_idx * 37 + col_idx * 17) % 11) / 11.0 * 0.08
        r = 0.34 + brick_var + grain - grime
        g = 0.19 + brick_var * 0.5 + grain * 0.7 - grime
        b = 0.15 + brick_var * 0.4 + grain * 0.6 - grime
        return (r, g, b)

    def concrete_fn(u, v):
        grain = rng.uniform(-0.045, 0.045)
        joint = 0.05 if (abs((u * 4.0) % 1.0 - 0.5) < 0.01 or abs((v * 4.0) % 1.0 - 0.5) < 0.01) else 0.0
        leak = 0.07 * math.sin(u * 21.0 + v * 4.0) * (1.0 - v)
        base = 0.33 + grain - joint - leak
        return (base * 0.96, base * 0.97, base * 0.99)

    def plaster_fn(u, v):
        grain = rng.uniform(-0.035, 0.035)
        damp = max(0.0, (0.30 - v) / 0.30) * 0.15
        stain = 0.06 * math.sin(u * 15.0 + v * 6.0) * math.cos(v * 17.0)
        peel = 0.08 if (math.sin(u * 29.0) * math.sin(v * 31.0) > 0.78) else 0.0
        r = 0.33 + stain + grain - damp * 0.7 - peel
        g = 0.36 + stain + grain - damp * 0.5 - peel * 0.9
        b = 0.32 + stain + grain - damp * 0.8 - peel
        return (r, g, b)

    def tile_fn(u, v):
        grid = 12.0
        gu = (u * grid) % 1.0
        gv = (v * grid) % 1.0
        grout = (gu < 0.07) or (gv < 0.07)
        grain = rng.uniform(-0.03, 0.03)
        dirt = max(0.0, (0.35 - v)) * 0.22 + 0.05 * math.sin(u * 19.0 + v * 11.0)
        if grout:
            g_col = 0.14 + grain * 0.5
            return (g_col, g_col * 1.05, g_col)
        return (0.42 + grain - dirt, 0.47 + grain - dirt * 0.8, 0.45 + grain - dirt)

    def rust_fn(u, v):
        grain = rng.uniform(-0.045, 0.045)
        mask = 0.5 + 0.5 * math.sin(u * 14.0 + v * 8.0) * math.cos(u * 6.0 - v * 15.0)
        mix = max(0.0, min(1.0, (mask - 0.32) * 1.6))
        r = 0.16 + (0.38 - 0.16) * mix + grain
        g = 0.17 + (0.16 - 0.17) * mix + grain * 0.6
        b = 0.18 + (0.08 - 0.18) * mix + grain * 0.4
        return (r, g, b)

    def wood_fn(u, v):
        grain = rng.uniform(-0.025, 0.025)
        ring = 0.045 * math.sin(v * math.pi * 24.0 + 1.3 * math.sin(u * math.pi * 4.0))
        return (0.20 + ring + grain, 0.13 + ring * 0.7 + grain * 0.7, 0.08 + ring * 0.4 + grain * 0.5)

    def asphalt_fn(u, v):
        grain = rng.uniform(-0.05, 0.05)
        crack = 0.07 if abs(math.sin(u * 9.0 + math.sin(v * 7.0))) < 0.03 else 0.0
        base = 0.14 + grain - crack
        return (base, base * 1.01, base * 1.03)

    def glass_fn(u, v):
        edge_dirt = max(abs(u - 0.5), abs(v - 0.5)) * 2.0
        streak = 0.15 * math.sin(u * 23.0) * (1.0 - v)
        alpha = max(0.28, min(0.78, 0.32 + 0.32 * (edge_dirt ** 2) + streak))
        return (0.24, 0.28, 0.27, alpha)

    def lamp_fn(u, v):
        edge = max(abs(u - 0.5), abs(v - 0.5)) * 2.0
        glow = max(0.25, 1.0 - 0.45 * (edge ** 2))
        return (0.96 * glow, 0.90 * glow, 0.74 * glow)

    make_png("tex_asylum_brick", 1024, brick_fn)
    make_png("tex_asylum_concrete", 1024, concrete_fn)
    make_png("tex_asylum_plaster", 1024, plaster_fn)
    make_png("tex_asylum_tile", 512, tile_fn)
    make_png("tex_asylum_rust", 512, rust_fn)
    make_png("tex_asylum_wood", 512, wood_fn)
    make_png("tex_asylum_asphalt", 1024, asphalt_fn)
    make_png("tex_asylum_glass", 512, glass_fn, has_alpha=True)
    make_png("tex_asylum_lamp", 256, lamp_fn)


def build_material(name, img_name, roughness=0.8, metallic=0.0, emission=0.0, transparent=False):
    mat = bpy.data.materials.new(name=name)
    mat.use_nodes = True
    nodes = mat.node_tree.nodes
    links = mat.node_tree.links
    nodes.clear()

    out = nodes.new("ShaderNodeOutputMaterial")
    out.location = (420, 0)

    bsdf = nodes.new("ShaderNodeBsdfPrincipled")
    bsdf.location = (100, 0)
    bsdf.inputs["Roughness"].default_value = roughness
    bsdf.inputs["Metallic"].default_value = metallic
    links.new(bsdf.outputs["BSDF"], out.inputs["Surface"])

    img = bpy.data.images.get(img_name)
    if img:
        tex = nodes.new("ShaderNodeTexImage")
        tex.location = (-260, 0)
        tex.image = img
        links.new(tex.outputs["Color"], bsdf.inputs["Base Color"])

        if transparent:
            links.new(tex.outputs["Alpha"], bsdf.inputs["Alpha"])
            if hasattr(mat, "blend_method"):
                mat.blend_method = 'BLEND'

        if emission > 0.0:
            if "Emission Color" in bsdf.inputs:
                links.new(tex.outputs["Color"], bsdf.inputs["Emission Color"])
                bsdf.inputs["Emission Strength"].default_value = emission
            elif "Emission" in bsdf.inputs:
                links.new(tex.outputs["Color"], bsdf.inputs["Emission"])

    return mat


def create_material_library():
    return {
        "brick": build_material("Mat_Brick_Facade", "tex_asylum_brick", roughness=0.88, metallic=0.0),
        "concrete": build_material("Mat_Concrete_Raw", "tex_asylum_concrete", roughness=0.85, metallic=0.05),
        "plaster": build_material("Mat_Plaster_Dirty", "tex_asylum_plaster", roughness=0.82, metallic=0.0),
        "tile": build_material("Mat_Tile_Bathroom", "tex_asylum_tile", roughness=0.55, metallic=0.05),
        "rust": build_material("Mat_Rust_Metal", "tex_asylum_rust", roughness=0.65, metallic=0.65),
        "wood": build_material("Mat_Dark_Wood", "tex_asylum_wood", roughness=0.76, metallic=0.0),
        "asphalt": build_material("Mat_Asphalt_Ground", "tex_asylum_asphalt", roughness=0.92, metallic=0.0),
        "glass": build_material("Mat_Dirty_Glass", "tex_asylum_glass", roughness=0.22, metallic=0.05, transparent=True),
        "lamp": build_material("Mat_Lamp_Emissive", "tex_asylum_lamp", roughness=0.20, metallic=0.0, emission=3.5),
    }


def add_box(bm, center, size, mat_index=0):
    cx, cy, cz = center
    sx, sy, sz = size
    res = bmesh.ops.create_cube(bm, size=1.0)
    verts = res["verts"]
    for v in verts:
        v.co.x = v.co.x * sx + cx
        v.co.y = v.co.y * sy + cy
        v.co.z = v.co.z * sz + cz

    vert_set = set(verts)
    for f in bm.faces:
        if all(v in vert_set for v in f.verts):
            f.material_index = mat_index


def assign_box_uv(bm, scale=0.45):
    uv_layer = bm.loops.layers.uv.verify()
    for f in bm.faces:
        n = f.normal
        ax, ay, az = abs(n.x), abs(n.y), abs(n.z)
        for loop in f.loops:
            co = loop.vert.co
            if az >= ax and az >= ay:
                u, v = co.x * scale, co.y * scale
            elif ax >= ay and ax >= az:
                u, v = co.y * scale, co.z * scale
            else:
                u, v = co.x * scale, co.z * scale
            loop[uv_layer].uv = (u, v)


def build_object(name, build_fn, mat_lib, mat_keys, uv_scale=0.45, location=(0.0, 0.0, 0.0), rot_z=0.0):
    mesh = bpy.data.meshes.new(name + "_Mesh")
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(obj)

    for k in mat_keys:
        mesh.materials.append(mat_lib[k])

    bm = bmesh.new()
    build_fn(bm)
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    assign_box_uv(bm, scale=uv_scale)
    bm.to_mesh(mesh)
    bm.free()

    obj.location = location
    obj.rotation_euler = (0.0, 0.0, rot_z)
    return obj


def geo_ext_shell_walls(bm):
    add_box(bm, (0.0, 0.0, 0.20), (26.6, 16.6, 0.40), mat_index=1)
    t = 0.45
    win_xs = [-10.0, -6.0, 6.0, 10.0]

    pillars = [
        (-12.0, 2.0),
        (-8.0, 2.4),
        (-3.25, 3.9),
        (3.25, 3.9),
        (8.0, 2.4),
        (12.0, 2.0),
    ]
    for px, pw in pillars:
        add_box(bm, (px, -7.775, 4.20), (pw, t, 7.60), mat_index=0)

    for wx in win_xs:
        add_box(bm, (wx, -7.775, 0.85), (1.60, t, 0.90), mat_index=0)
        add_box(bm, (wx, -7.775, 4.00), (1.60, t, 2.20), mat_index=0)
        add_box(bm, (wx, -7.775, 7.35), (1.60, t, 1.30), mat_index=0)

    add_box(bm, (0.0, -7.775, 3.95), (2.60, t, 1.90), mat_index=0)
    add_box(bm, (0.0, -7.775, 7.35), (2.60, t, 1.30), mat_index=0)

    add_box(bm, (-1.45, -8.10, 1.80), (0.30, 0.35, 2.80), mat_index=1)
    add_box(bm, (1.45, -8.10, 1.80), (0.30, 0.35, 2.80), mat_index=1)
    add_box(bm, (0.0, -8.15, 3.25), (3.30, 0.50, 0.35), mat_index=1)
    add_box(bm, (0.0, -8.45, 0.12), (3.20, 0.70, 0.24), mat_index=1)
    add_box(bm, (0.0, -8.85, 0.06), (3.40, 0.50, 0.12), mat_index=1)

    back_pillars = [(-12.0, 2.0), (-8.0, 2.4), (-3.5, 3.4), (0.0, 2.0), (3.5, 3.4), (8.0, 2.4), (12.0, 2.0)]
    for px, pw in back_pillars:
        add_box(bm, (px, 7.775, 4.20), (pw, t, 7.60), mat_index=0)
    for wx in [-10.0, -6.0, -1.4, 1.4, 6.0, 10.0]:
        add_box(bm, (wx, 7.775, 0.85), (1.60, t, 0.90), mat_index=0)
        add_box(bm, (wx, 7.775, 4.00), (1.60, t, 2.20), mat_index=0)
        add_box(bm, (wx, 7.775, 7.35), (1.60, t, 1.30), mat_index=0)

    for sx in (-12.775, 12.775):
        add_box(bm, (sx, -6.4, 4.20), (t, 3.2, 7.60), mat_index=0)
        add_box(bm, (sx, 0.0, 4.20), (t, 6.4, 7.60), mat_index=0)
        add_box(bm, (sx, 6.4, 4.20), (t, 3.2, 7.60), mat_index=0)
        for wy in (-4.0, 4.0):
            add_box(bm, (sx, wy, 0.85), (t, 1.60, 0.90), mat_index=0)
            add_box(bm, (sx, wy, 4.00), (t, 1.60, 2.20), mat_index=0)
            add_box(bm, (sx, wy, 7.35), (t, 1.60, 1.30), mat_index=0)

    add_box(bm, (0.0, 0.0, 4.05), (26.35, 16.35, 0.22), mat_index=1)
    add_box(bm, (0.0, 0.0, 8.05), (26.50, 16.50, 0.28), mat_index=1)


def geo_ext_roof(bm):
    add_box(bm, (-7.5, 0.0, 3.92), (10.2, 15.2, 0.20), mat_index=0)
    add_box(bm, (7.5, 0.0, 3.92), (10.2, 15.2, 0.20), mat_index=0)
    add_box(bm, (0.0, -5.6, 3.92), (4.8, 4.0, 0.20), mat_index=0)
    add_box(bm, (0.0, 4.4, 3.92), (4.8, 6.4, 0.20), mat_index=0)

    add_box(bm, (0.0, 0.0, 8.22), (26.4, 16.4, 0.25), mat_index=0)

    add_box(bm, (0.0, -7.95, 8.75), (26.4, 0.35, 0.85), mat_index=0)
    add_box(bm, (0.0, 7.95, 8.75), (26.4, 0.35, 0.85), mat_index=0)
    add_box(bm, (-13.0, 0.0, 8.75), (0.35, 15.6, 0.85), mat_index=0)
    add_box(bm, (13.0, 0.0, 8.75), (0.35, 15.6, 0.85), mat_index=0)

    add_box(bm, (-6.5, 2.0, 9.55), (4.2, 3.4, 2.4), mat_index=0)
    add_box(bm, (-6.5, 2.0, 10.82), (4.5, 3.7, 0.18), mat_index=1)


def geo_window_barred(bm):
    add_box(bm, (0.0, 0.0, 0.76), (1.58, 0.14, 0.08), mat_index=0)
    add_box(bm, (0.0, 0.0, -0.76), (1.58, 0.14, 0.08), mat_index=0)
    add_box(bm, (-0.75, 0.0, 0.0), (0.08, 0.14, 1.44), mat_index=0)
    add_box(bm, (0.75, 0.0, 0.0), (0.08, 0.14, 1.44), mat_index=0)
    add_box(bm, (0.0, 0.0, 0.0), (0.05, 0.10, 1.44), mat_index=0)
    add_box(bm, (0.0, 0.0, 0.15), (1.44, 0.10, 0.05), mat_index=0)
    add_box(bm, (0.0, 0.0, 0.0), (1.42, 0.02, 1.42), mat_index=1)
    for bx in (-0.52, -0.26, 0.0, 0.26, 0.52):
        add_box(bm, (bx, -0.09, 0.0), (0.025, 0.025, 1.48), mat_index=2)
    add_box(bm, (0.0, -0.09, -0.35), (1.48, 0.03, 0.03), mat_index=2)
    add_box(bm, (0.0, -0.09, 0.35), (1.48, 0.03, 0.03), mat_index=2)


def geo_stairwell(bm):
    steps_half = 9
    step_h = 0.20
    step_d = 0.28
    for i in range(steps_half):
        z = 0.4 + (i + 0.5) * step_h
        y = -2.4 + i * step_d
        add_box(bm, (-1.1, y, z), (1.35, step_d + 0.02, step_h), mat_index=0)

    add_box(bm, (0.0, 0.45, 2.12), (3.6, 1.3, 0.20), mat_index=0)

    for i in range(steps_half):
        z = 2.2 + (i + 0.5) * step_h
        y = -0.25 - i * step_d
        add_box(bm, (1.1, y, z), (1.35, step_d + 0.02, step_h), mat_index=0)

    for px, py, pz in [(-0.42, -2.4, 0.9), (-0.42, -0.1, 2.7), (0.42, -0.1, 2.7), (0.42, -2.4, 4.5)]:
        add_box(bm, (px, py, pz), (0.05, 0.05, 1.0), mat_index=1)
    add_box(bm, (0.0, -0.25, 2.7), (0.90, 0.05, 0.05), mat_index=1)


def geo_int_reception(bm):
    add_box(bm, (0.0, -5.5, 0.35), (8.4, 4.2, 0.12), mat_index=0)
    add_box(bm, (-4.2, -6.5, 2.1), (0.25, 2.0, 3.4), mat_index=1)
    add_box(bm, (4.2, -6.5, 2.1), (0.25, 2.0, 3.4), mat_index=1)
    for gx in (-2.2, -1.8, -1.4, -1.0, -0.6, -0.2, 0.2, 0.6, 1.0, 1.4, 1.8, 2.2):
        add_box(bm, (gx, -4.6, 2.35), (0.025, 0.025, 1.5), mat_index=2)
    add_box(bm, (0.0, -4.6, 3.12), (4.6, 0.08, 0.08), mat_index=2)


def geo_int_corridor_wing(bm):
    add_box(bm, (0.0, 0.0, 0.36), (25.0, 3.6, 0.10), mat_index=0)

    segments_south = [
        (-11.2, 2.6), (-7.7, 2.2), (-4.0, 3.0),
        (4.0, 3.0), (7.7, 2.2), (11.2, 2.6)
    ]
    for sx, sw in segments_south:
        add_box(bm, (sx, -1.8, 2.1), (sw, 0.22, 3.4), mat_index=1)
    for dx in (-9.35, -6.05, 6.05, 9.35):
        add_box(bm, (dx, -1.8, 3.15), (1.15, 0.22, 1.30), mat_index=1)

    segments_north = [
        (-11.2, 2.6), (-7.7, 2.2), (-4.2, 2.6), (-1.2, 1.4),
        (1.2, 1.4), (4.2, 2.6), (7.7, 2.2), (11.2, 2.6)
    ]
    for sx, sw in segments_north:
        add_box(bm, (sx, 1.8, 2.1), (sw, 0.22, 3.4), mat_index=1)
    for dx in (-9.35, -6.05, -2.4, 2.4, 6.05, 9.35):
        add_box(bm, (dx, 1.8, 3.15), (1.15, 0.22, 1.30), mat_index=1)

    add_box(bm, (-8.5, -1.67, 0.95), (8.0, 0.03, 1.1), mat_index=2)
    add_box(bm, (8.5, -1.67, 0.95), (8.0, 0.03, 1.1), mat_index=2)
    add_box(bm, (-8.5, 1.67, 0.95), (8.0, 0.03, 1.1), mat_index=2)
    add_box(bm, (8.5, 1.67, 0.95), (8.0, 0.03, 1.1), mat_index=2)


def geo_int_partitions_and_wet_rooms(bm):
    for wx in (-8.2, -4.4, -0.5, 4.4, 8.2):
        add_box(bm, (wx, 4.7, 2.1), (0.22, 5.6, 3.4), mat_index=0)

    for wx in (-8.2, -4.4, 4.4, 8.2):
        add_box(bm, (wx, -4.7, 2.1), (0.22, 5.6, 3.4), mat_index=0)

    add_box(bm, (-2.45, 4.7, 0.42), (3.6, 5.5, 0.04), mat_index=1)
    add_box(bm, (-4.28, 4.7, 1.5), (0.04, 5.5, 2.2), mat_index=1)
    add_box(bm, (-0.62, 4.7, 1.5), (0.04, 5.5, 2.2), mat_index=1)
    add_box(bm, (-3.1, 6.2, 1.4), (0.08, 2.2, 2.0), mat_index=1)
    add_box(bm, (-1.8, 6.2, 1.4), (0.08, 2.2, 2.0), mat_index=1)

    add_box(bm, (2.45, 4.7, 0.42), (3.6, 5.5, 0.05), mat_index=2)


def geo_door_wood_single(bm):
    add_box(bm, (0.525, 0.0, 1.075), (1.05, 0.07, 2.15), mat_index=0)
    add_box(bm, (0.525, 0.0, 1.55), (0.34, 0.09, 0.42), mat_index=1)
    add_box(bm, (0.525, 0.0, 1.55), (0.28, 0.02, 0.36), mat_index=2)
    add_box(bm, (0.02, 0.0, 0.35), (0.04, 0.09, 0.14), mat_index=1)
    add_box(bm, (0.02, 0.0, 1.80), (0.04, 0.09, 0.14), mat_index=1)
    add_box(bm, (0.94, 0.0, 1.02), (0.12, 0.16, 0.05), mat_index=1)


def geo_door_metal_tech(bm):
    add_box(bm, (0.525, 0.0, 1.075), (1.05, 0.09, 2.15), mat_index=0)
    for rz in (0.35, 1.08, 1.80):
        add_box(bm, (0.525, 0.0, rz), (0.98, 0.12, 0.08), mat_index=0)
    add_box(bm, (0.92, 0.0, 1.05), (0.14, 0.18, 0.12), mat_index=1)


def geo_door_main_leaf(bm):
    add_box(bm, (0.625, 0.0, 1.275), (1.25, 0.10, 2.55), mat_index=0)
    add_box(bm, (0.625, 0.0, 1.75), (0.75, 0.02, 1.15), mat_index=2)
    for gx in (0.38, 0.625, 0.87):
        add_box(bm, (gx, 0.0, 1.75), (0.025, 0.12, 1.15), mat_index=1)
    add_box(bm, (1.10, 0.0, 1.15), (0.06, 0.22, 0.45), mat_index=1)


def geo_vent_ducts(bm):
    add_box(bm, (0.0, 0.0, 3.48), (23.5, 0.55, 0.36), mat_index=0)
    for vx in range(-10, 12, 3):
        add_box(bm, (float(vx), 0.0, 3.48), (0.08, 0.62, 0.42), mat_index=0)
        add_box(bm, (float(vx), 0.0, 3.74), (0.06, 0.06, 0.18), mat_index=0)
    for bx in (-6.0, 6.0):
        add_box(bm, (bx, -3.5, 3.48), (0.38, 6.8, 0.28), mat_index=0)
        add_box(bm, (bx, 3.5, 3.48), (0.38, 6.8, 0.28), mat_index=0)


def geo_reception_desk(bm):
    add_box(bm, (0.0, 0.0, 0.55), (3.8, 0.80, 1.10), mat_index=0)
    add_box(bm, (0.0, 0.0, 1.13), (3.95, 0.95, 0.07), mat_index=1)
    add_box(bm, (-1.55, -0.85, 0.55), (0.75, 1.40, 1.10), mat_index=0)
    add_box(bm, (1.55, -0.85, 0.55), (0.75, 1.40, 1.10), mat_index=0)


def geo_office_desk(bm):
    add_box(bm, (0.0, 0.0, 0.74), (1.50, 0.75, 0.05), mat_index=0)
    add_box(bm, (0.48, 0.0, 0.36), (0.46, 0.70, 0.70), mat_index=0)
    for hz in (0.20, 0.40, 0.58):
        add_box(bm, (0.48, -0.36, hz), (0.14, 0.03, 0.03), mat_index=1)
    add_box(bm, (-0.68, -0.32, 0.36), (0.05, 0.05, 0.72), mat_index=1)
    add_box(bm, (-0.68, 0.32, 0.36), (0.05, 0.05, 0.72), mat_index=1)


def geo_chair(bm):
    add_box(bm, (0.0, 0.0, 0.45), (0.46, 0.44, 0.04), mat_index=0)
    add_box(bm, (0.0, 0.20, 0.72), (0.44, 0.04, 0.24), mat_index=0)
    for lx, ly in [(-0.19, -0.18), (0.19, -0.18), (-0.19, 0.18), (0.19, 0.18)]:
        h = 0.84 if ly > 0 else 0.44
        add_box(bm, (lx, ly, h * 0.5), (0.035, 0.035, h), mat_index=1)


def geo_metal_locker(bm):
    add_box(bm, (0.0, 0.0, 0.925), (0.85, 0.50, 1.85), mat_index=0)
    add_box(bm, (-0.06, -0.26, 0.95), (0.03, 0.04, 0.16), mat_index=0)
    add_box(bm, (0.06, -0.26, 0.95), (0.03, 0.04, 0.16), mat_index=0)


def geo_hospital_bed(bm):
    for lx, ly in [(-0.92, -0.40), (0.92, -0.40), (-0.92, 0.40), (0.92, 0.40)]:
        add_box(bm, (lx, ly, 0.25), (0.05, 0.05, 0.50), mat_index=0)
    add_box(bm, (0.0, 0.0, 0.48), (1.94, 0.86, 0.06), mat_index=0)
    add_box(bm, (-0.95, 0.0, 0.72), (0.05, 0.90, 0.95), mat_index=0)
    add_box(bm, (0.95, 0.0, 0.58), (0.05, 0.90, 0.66), mat_index=0)
    add_box(bm, (0.0, 0.0, 0.58), (1.82, 0.78, 0.14), mat_index=1)


def geo_bathroom_fixtures(bm):
    add_box(bm, (0.0, 0.0, 0.82), (0.58, 0.44, 0.16), mat_index=0)
    add_box(bm, (0.0, 0.12, 0.42), (0.16, 0.16, 0.68), mat_index=0)
    add_box(bm, (0.0, 0.16, 0.96), (0.04, 0.12, 0.12), mat_index=1)
    add_box(bm, (1.1, 0.05, 0.22), (0.38, 0.52, 0.42), mat_index=0)
    add_box(bm, (1.1, 0.22, 0.64), (0.40, 0.18, 0.42), mat_index=0)


def geo_tech_boiler(bm):
    add_box(bm, (0.0, 0.0, 0.10), (1.8, 1.2, 0.20), mat_index=1)
    add_box(bm, (-0.35, 0.0, 1.15), (0.85, 0.85, 1.90), mat_index=0)
    add_box(bm, (0.48, 0.0, 0.95), (0.55, 0.65, 1.50), mat_index=0)
    add_box(bm, (-0.35, 0.0, 2.75), (0.24, 0.24, 1.35), mat_index=0)


def geo_ceiling_lamp(bm):
    add_box(bm, (0.0, 0.0, 0.0), (1.10, 0.26, 0.09), mat_index=0)
    add_box(bm, (0.0, 0.0, -0.05), (1.02, 0.20, 0.02), mat_index=1)


def geo_ext_grounds_parking_fence(bm):
    add_box(bm, (0.0, -2.0, -0.05), (56.0, 46.0, 0.10), mat_index=0)
    add_box(bm, (0.0, -10.5, 0.02), (28.0, 4.0, 0.06), mat_index=1)
    add_box(bm, (0.0, -22.2, 0.08), (36.0, 0.25, 0.16), mat_index=1)
    add_box(bm, (-18.0, -17.5, 0.08), (0.25, 9.6, 0.16), mat_index=1)
    add_box(bm, (18.0, -17.5, 0.08), (0.25, 9.6, 0.16), mat_index=1)

    for px in range(-15, 16, 3):
        if abs(px) < 3:
            continue
        add_box(bm, (float(px), -21.2, 0.08), (1.8, 0.22, 0.14), mat_index=1)

    fence_min_x, fence_max_x = -26.5, 26.5
    fence_min_y, fence_max_y = -24.0, 20.0
    fence_h = 2.4

    for fx in range(-26, 28, 4):
        if -3 <= fx <= 3:
            continue
        add_box(bm, (float(fx), fence_min_y, fence_h * 0.5), (0.35, 0.35, fence_h), mat_index=1)
        if fx + 4 <= 26 and not (-3 <= fx + 2 <= 3):
            cx = fx + 2.0
            add_box(bm, (cx, fence_min_y, 0.35), (3.7, 0.06, 0.08), mat_index=2)
            add_box(bm, (cx, fence_min_y, 2.15), (3.7, 0.06, 0.08), mat_index=2)
            for bx in (-1.4, -0.7, 0.0, 0.7, 1.4):
                add_box(bm, (cx + bx, fence_min_y, 1.25), (0.03, 0.03, 1.90), mat_index=2)

    add_box(bm, (-3.3, fence_min_y, 1.4), (0.50, 0.50, 2.8), mat_index=1)
    add_box(bm, (3.3, fence_min_y, 1.4), (0.50, 0.50, 2.8), mat_index=1)

    for fx in range(-26, 28, 4):
        add_box(bm, (float(fx), fence_max_y, fence_h * 0.5), (0.35, 0.35, fence_h), mat_index=1)
        if fx + 4 <= 26:
            add_box(bm, (fx + 2.0, fence_max_y, 1.25), (3.7, 0.05, 2.0), mat_index=2)

    for fy in range(-24, 22, 4):
        for sx in (fence_min_x, fence_max_x):
            add_box(bm, (sx, float(fy), fence_h * 0.5), (0.35, 0.35, fence_h), mat_index=1)
            if fy + 4 <= 20:
                add_box(bm, (sx, fy + 2.0, 1.25), (0.05, 3.7, 2.0), mat_index=2)


def geo_street_lamp(bm):
    add_box(bm, (0.0, 0.0, 0.35), (0.36, 0.36, 0.70), mat_index=0)
    add_box(bm, (0.0, 0.0, 2.80), (0.14, 0.14, 4.40), mat_index=0)
    add_box(bm, (0.45, 0.0, 5.05), (1.05, 0.10, 0.10), mat_index=0)
    add_box(bm, (0.85, 0.0, 4.92), (0.55, 0.28, 0.12), mat_index=0)
    add_box(bm, (0.85, 0.0, 4.85), (0.46, 0.22, 0.02), mat_index=1)


def export_selection_obj(filepath):
    if hasattr(bpy.ops.wm, "obj_export"):
        bpy.ops.wm.obj_export(
            filepath=filepath,
            export_selected_objects=True,
            export_materials=True,
            export_uv=True,
            export_normals=True,
            path_mode='RELATIVE',
            forward_axis='NEGATIVE_Z',
            up_axis='Y',
        )
    else:
        bpy.ops.export_scene.obj(
            filepath=filepath,
            use_selection=True,
            use_materials=True,
            use_uvs=True,
            use_normals=True,
            path_mode='RELATIVE',
            axis_forward='-Z',
            axis_up='Y',
        )


def export_single_module(name, build_fn, mat_lib, mat_keys, uv_scale=0.45):
    obj = build_object(name, build_fn, mat_lib, mat_keys, uv_scale=uv_scale)
    bpy.ops.object.select_all(action='DESELECT')
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj
    export_selection_obj(os.path.join(MOD_DIR, f"{name}.obj"))
    bpy.data.objects.remove(obj, do_unlink=True)


def assemble_full_building(mat_lib):
    assembled = []

    assembled.append(build_object("Asylum_Ext_Shell", geo_ext_shell_walls, mat_lib, ["brick", "concrete"], 0.35))
    assembled.append(build_object("Asylum_Ext_Roof", geo_ext_roof, mat_lib, ["concrete", "rust"], 0.35))
    assembled.append(build_object("Asylum_Stairwell", geo_stairwell, mat_lib, ["concrete", "rust"], 0.5))
    assembled.append(build_object("Asylum_Grounds_Fence", geo_ext_grounds_parking_fence, mat_lib, ["asphalt", "concrete", "rust"], 0.25))
    assembled.append(build_object("Asylum_Int_Reception", geo_int_reception, mat_lib, ["concrete", "plaster", "rust"], 0.5))

    for floor_idx, z_off in enumerate((0.0, 3.60)):
        tag = f"F{floor_idx}"
        assembled.append(build_object(f"Asylum_Corridor_{tag}", geo_int_corridor_wing, mat_lib, ["concrete", "plaster", "rust"], 0.5, (0.0, 0.0, z_off)))
        assembled.append(build_object(f"Asylum_Partitions_{tag}", geo_int_partitions_and_wet_rooms, mat_lib, ["plaster", "tile", "concrete"], 0.5, (0.0, 0.0, z_off)))
        assembled.append(build_object(f"Asylum_VentDucts_{tag}", geo_vent_ducts, mat_lib, ["rust"], 0.8, (0.0, 0.0, z_off)))

        for lx in (-9.5, -4.5, 4.5, 9.5):
            assembled.append(build_object(f"Asylum_Lamp_Corr_{tag}_{lx}", geo_ceiling_lamp, mat_lib, ["rust", "lamp"], 2.0, (lx, 0.0, 3.30 + z_off)))
            assembled.append(build_object(f"Asylum_Lamp_RoomS_{tag}_{lx}", geo_ceiling_lamp, mat_lib, ["rust", "lamp"], 2.0, (lx, -4.8, 3.65 + z_off)))
            assembled.append(build_object(f"Asylum_Lamp_RoomN_{tag}_{lx}", geo_ceiling_lamp, mat_lib, ["rust", "lamp"], 2.0, (lx, 4.8, 3.65 + z_off)))

        for dx in (-9.875, -6.575, 5.525, 8.825):
            assembled.append(build_object(f"Asylum_DoorS_{tag}_{dx}", geo_door_wood_single, mat_lib, ["wood", "rust", "glass"], 1.0, (dx, -1.8, 0.40 + z_off)))
        for dx in (-9.875, -6.575, -2.925, 5.525, 8.825):
            assembled.append(build_object(f"Asylum_DoorN_{tag}_{dx}", geo_door_wood_single, mat_lib, ["wood", "rust", "glass"], 1.0, (dx, 1.8, 0.40 + z_off)))
        assembled.append(build_object(f"Asylum_DoorTech_{tag}", geo_door_metal_tech, mat_lib, ["rust", "concrete"], 1.0, (1.875, 1.8, 0.40 + z_off)))

        for bx in (-10.3, -6.3, 6.3, 10.3):
            assembled.append(build_object(f"Asylum_BedS_{tag}_{bx}", geo_hospital_bed, mat_lib, ["rust", "plaster"], 1.0, (bx, -5.8, 0.40 + z_off), math.pi * 0.5))
            assembled.append(build_object(f"Asylum_BedN_{tag}_{bx}", geo_hospital_bed, mat_lib, ["rust", "plaster"], 1.0, (bx, 5.8, 0.40 + z_off), -math.pi * 0.5))

        assembled.append(build_object(f"Asylum_BathFix_{tag}", geo_bathroom_fixtures, mat_lib, ["tile", "rust"], 1.2, (-3.6, 6.8, 0.44 + z_off)))
        assembled.append(build_object(f"Asylum_TechBoiler_{tag}", geo_tech_boiler, mat_lib, ["rust", "concrete"], 0.8, (2.4, 5.5, 0.44 + z_off)))

    assembled.append(build_object("Asylum_MainDoor_L", geo_door_main_leaf, mat_lib, ["wood", "rust", "glass"], 1.0, (-1.25, -7.78, 0.40), 0.0))
    assembled.append(build_object("Asylum_MainDoor_R", geo_door_main_leaf, mat_lib, ["wood", "rust", "glass"], 1.0, (1.25, -7.78, 0.40), math.pi))

    assembled.append(build_object("Asylum_ReceptionDesk", geo_reception_desk, mat_lib, ["wood", "concrete"], 0.8, (0.0, -5.6, 0.42)))
    assembled.append(build_object("Asylum_ReceptionChair", geo_chair, mat_lib, ["wood", "rust"], 1.2, (0.0, -6.4, 0.42)))
    assembled.append(build_object("Asylum_OfficeDesk_1", geo_office_desk, mat_lib, ["wood", "rust"], 1.0, (-2.8, -6.2, 0.42)))
    assembled.append(build_object("Asylum_OfficeChair_1", geo_chair, mat_lib, ["wood", "rust"], 1.2, (-2.8, -6.9, 0.42)))
    assembled.append(build_object("Asylum_Locker_1", geo_metal_locker, mat_lib, ["rust"], 1.0, (3.4, -6.8, 0.42)))
    assembled.append(build_object("Asylum_Locker_2", geo_metal_locker, mat_lib, ["rust"], 1.0, (2.4, -6.8, 0.42)))

    for z_win in (2.10, 5.90):
        for wx in (-10.0, -6.0, 6.0, 10.0):
            assembled.append(build_object(f"Asylum_WinFront_{z_win}_{wx}", geo_window_barred, mat_lib, ["wood", "glass", "rust"], 1.0, (wx, -7.78, z_win), 0.0))
        for wx in (-10.0, -6.0, -1.4, 1.4, 6.0, 10.0):
            assembled.append(build_object(f"Asylum_WinBack_{z_win}_{wx}", geo_window_barred, mat_lib, ["wood", "glass", "rust"], 1.0, (wx, 7.78, z_win), math.pi))
        for wy in (-4.0, 4.0):
            assembled.append(build_object(f"Asylum_WinLeft_{z_win}_{wy}", geo_window_barred, mat_lib, ["wood", "glass", "rust"], 1.0, (-12.78, wy, z_win), -math.pi * 0.5))
            assembled.append(build_object(f"Asylum_WinRight_{z_win}_{wy}", geo_window_barred, mat_lib, ["wood", "glass", "rust"], 1.0, (12.78, wy, z_win), math.pi * 0.5))

    for lx, ly, rot in [(-6.5, -13.5, 0.0), (6.5, -13.5, math.pi), (-14.0, -21.5, math.pi * 0.5), (14.0, -21.5, math.pi * 0.5)]:
        assembled.append(build_object(f"Asylum_StreetLamp_{lx}_{ly}", geo_street_lamp, mat_lib, ["rust", "lamp"], 1.0, (lx, ly, 0.0), rot))

    bpy.ops.object.select_all(action='DESELECT')
    for obj in assembled:
        obj.select_set(True)
    bpy.context.view_layer.objects.active = assembled[0]
    export_selection_obj(os.path.join(OUT_DIR, "asylum_complete_building.obj"))


def main():
    ensure_dirs()
    clear_scene()
    generate_textures()
    mat_lib = create_material_library()

    standalone_modules = [
        ("mod_ext_shell_walls", geo_ext_shell_walls, ["brick", "concrete"], 0.35),
        ("mod_ext_roof", geo_ext_roof, ["concrete", "rust"], 0.35),
        ("mod_window_barred", geo_window_barred, ["wood", "glass", "rust"], 1.0),
        ("mod_stairwell", geo_stairwell, ["concrete", "rust"], 0.5),
        ("mod_int_reception", geo_int_reception, ["concrete", "plaster", "rust"], 0.5),
        ("mod_int_corridor", geo_int_corridor_wing, ["concrete", "plaster", "rust"], 0.5),
        ("mod_int_partitions_wet", geo_int_partitions_and_wet_rooms, ["plaster", "tile", "concrete"], 0.5),
        ("door_wood_single", geo_door_wood_single, ["wood", "rust", "glass"], 1.0),
        ("door_metal_tech", geo_door_metal_tech, ["rust", "concrete"], 1.0),
        ("door_main_leaf", geo_door_main_leaf, ["wood", "rust", "glass"], 1.0),
        ("prop_vent_ducts", geo_vent_ducts, ["rust"], 0.8),
        ("prop_reception_desk", geo_reception_desk, ["wood", "concrete"], 0.8),
        ("prop_office_desk", geo_office_desk, ["wood", "rust"], 1.0),
        ("prop_chair", geo_chair, ["wood", "rust"], 1.2),
        ("prop_metal_locker", geo_metal_locker, ["rust"], 1.0),
        ("prop_hospital_bed", geo_hospital_bed, ["rust", "plaster"], 1.0),
        ("prop_bathroom_fixtures", geo_bathroom_fixtures, ["tile", "rust"], 1.2),
        ("prop_tech_boiler", geo_tech_boiler, ["rust", "concrete"], 0.8),
        ("prop_ceiling_lamp", geo_ceiling_lamp, ["rust", "lamp"], 2.0),
        ("ext_grounds_parking_fence", geo_ext_grounds_parking_fence, ["asphalt", "concrete", "rust"], 0.25),
        ("ext_street_lamp", geo_street_lamp, ["rust", "lamp"], 1.0),
    ]

    for mod_name, fn, mat_keys, uv_scale in standalone_modules:
        export_single_module(mod_name, fn, mat_lib, mat_keys, uv_scale=uv_scale)

    assemble_full_building(mat_lib)

    bpy.ops.wm.save_as_mainfile(filepath=os.path.join(OUT_DIR, "asylum_v02_master.blend"))
    print(f"[EAGE] Asylum Environment V0.2 gotowe w: {OUT_DIR}")


if __name__ == "__main__":
    main()
