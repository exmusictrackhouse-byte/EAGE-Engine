import bpy
import bmesh
import math
import os
import random

BASE_DIR = os.path.dirname(bpy.data.filepath) if bpy.data.filepath else os.getcwd()
OUT_DIR = os.path.join(BASE_DIR, "eage_assets", "asylum_hospital")
TEX_DIR = os.path.join(OUT_DIR, "textures")

TEX_RES_LARGE = 1024
TEX_RES_SMALL = 512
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
    os.makedirs(TEX_DIR, exist_ok=True)


def generate_textures():
    rng = random.Random(RANDOM_SEED)
    paths = {}

    def make_image(name, size, pixel_fn):
        img = bpy.data.images.new(name=name, width=size, height=size, alpha=False)
        pixels = [0.0] * (size * size * 4)
        for y in range(size):
            v = y / float(size)
            for x in range(size):
                u = x / float(size)
                r, g, b = pixel_fn(u, v, x, y, size)
                idx = (y * size + x) * 4
                pixels[idx] = max(0.0, min(1.0, r))
                pixels[idx + 1] = max(0.0, min(1.0, g))
                pixels[idx + 2] = max(0.0, min(1.0, b))
                pixels[idx + 3] = 1.0
        img.pixels = pixels
        filepath = os.path.join(TEX_DIR, f"{name}.png")
        img.filepath_raw = filepath
        img.file_format = 'PNG'
        img.save()
        paths[name] = filepath
        return img

    def concrete_fn(u, v, x, y, s):
        grain = rng.uniform(-0.045, 0.045)
        seam_x = 0.06 if (abs((u * 4.0) % 1.0 - 0.5) < 0.012) else 0.0
        seam_y = 0.06 if (abs((v * 4.0) % 1.0 - 0.5) < 0.012) else 0.0
        streak = 0.08 * math.sin(u * math.pi * 14.0) * (1.0 - v)
        base = 0.34 + grain - seam_x - seam_y - streak
        return (base * 0.96, base * 0.97, base * 1.0)

    def dirty_wall_fn(u, v, x, y, s):
        grain = rng.uniform(-0.04, 0.04)
        damp_bottom = max(0.0, (0.32 - v) / 0.32) * 0.14
        patch = 0.05 * math.sin(u * 18.0 + v * 7.0) * math.cos(v * 13.0)
        r = 0.30 + patch + grain - damp_bottom * 0.7
        g = 0.32 + patch + grain - damp_bottom * 0.5
        b = 0.29 + patch + grain - damp_bottom * 0.8
        return (r, g, b)

    def rust_metal_fn(u, v, x, y, s):
        grain = rng.uniform(-0.05, 0.05)
        rust_mask = 0.5 + 0.5 * math.sin(u * 12.0 + v * 9.0) * math.cos(u * 5.0 - v * 16.0)
        rust_mix = max(0.0, min(1.0, (rust_mask - 0.35) * 1.6))
        dark_r, dark_g, dark_b = 0.12, 0.13, 0.14
        rust_r, rust_g, rust_b = 0.36, 0.14, 0.06
        r = dark_r + (rust_r - dark_r) * rust_mix + grain
        g = dark_g + (rust_g - dark_g) * rust_mix + grain * 0.6
        b = dark_b + (rust_b - dark_b) * rust_mix + grain * 0.4
        return (r, g, b)

    def dark_wood_fn(u, v, x, y, s):
        grain = rng.uniform(-0.025, 0.025)
        ring = 0.045 * math.sin(v * math.pi * 26.0 + 1.5 * math.sin(u * math.pi * 4.0))
        r = 0.18 + ring + grain
        g = 0.12 + ring * 0.7 + grain * 0.7
        b = 0.08 + ring * 0.4 + grain * 0.5
        return (r, g, b)

    def lamp_emissive_fn(u, v, x, y, s):
        edge = max(abs(u - 0.5), abs(v - 0.5)) * 2.0
        glow = max(0.2, 1.0 - 0.5 * (edge ** 2))
        return (0.95 * glow, 0.88 * glow, 0.72 * glow)

    make_image("tex_concrete_diffuse", TEX_RES_LARGE, concrete_fn)
    make_image("tex_dirty_wall_diffuse", TEX_RES_LARGE, dirty_wall_fn)
    make_image("tex_rust_metal_diffuse", TEX_RES_SMALL, rust_metal_fn)
    make_image("tex_dark_wood_diffuse", TEX_RES_SMALL, dark_wood_fn)
    make_image("tex_lamp_emissive", TEX_RES_SMALL, lamp_emissive_fn)

    return paths


def create_material(name, image_name, roughness=0.75, metallic=0.0, emission_strength=0.0):
    mat = bpy.data.materials.new(name=name)
    mat.use_nodes = True
    nodes = mat.node_tree.nodes
    links = mat.node_tree.links
    nodes.clear()

    out_node = nodes.new("ShaderNodeOutputMaterial")
    out_node.location = (400, 0)

    bsdf = nodes.new("ShaderNodeBsdfPrincipled")
    bsdf.location = (100, 0)
    bsdf.inputs["Roughness"].default_value = roughness
    bsdf.inputs["Metallic"].default_value = metallic
    links.new(bsdf.outputs["BSDF"], out_node.inputs["Surface"])

    img = bpy.data.images.get(image_name)
    if img is not None:
        tex_node = nodes.new("ShaderNodeTexImage")
        tex_node.location = (-250, 0)
        tex_node.image = img
        links.new(tex_node.outputs["Color"], bsdf.inputs["Base Color"])

        if emission_strength > 0.0:
            if "Emission Color" in bsdf.inputs:
                links.new(tex_node.outputs["Color"], bsdf.inputs["Emission Color"])
                bsdf.inputs["Emission Strength"].default_value = emission_strength
            elif "Emission" in bsdf.inputs:
                links.new(tex_node.outputs["Color"], bsdf.inputs["Emission"])

    return mat


def create_materials():
    return {
        "concrete": create_material("Mat_Asylum_Concrete", "tex_concrete_diffuse", roughness=0.88, metallic=0.05),
        "wall": create_material("Mat_Asylum_DirtyWall", "tex_dirty_wall_diffuse", roughness=0.82, metallic=0.0),
        "rust": create_material("Mat_Asylum_RustMetal", "tex_rust_metal_diffuse", roughness=0.65, metallic=0.65),
        "wood": create_material("Mat_Asylum_DarkWood", "tex_dark_wood_diffuse", roughness=0.78, metallic=0.0),
        "lamp": create_material("Mat_Asylum_LampGlow", "tex_lamp_emissive", roughness=0.25, metallic=0.0, emission_strength=3.5),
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


def assign_box_uv(bm, scale=0.5):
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


def build_module_object(name, build_fn, materials, mat_order, uv_scale=0.5):
    mesh = bpy.data.meshes.new(name + "_Mesh")
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(obj)

    for m_key in mat_order:
        mesh.materials.append(materials[m_key])

    bm = bmesh.new()
    build_fn(bm)
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    assign_box_uv(bm, scale=uv_scale)
    bm.to_mesh(mesh)
    bm.free()

    bpy.context.view_layer.objects.active = obj
    obj.select_set(True)
    return obj


def build_ext_facade_main(bm):
    wall_t = 0.5
    h = 8.0
    add_box(bm, (0.0, 0.0, 0.2), (24.6, 14.6, 0.4), mat_index=0)
    add_box(bm, (0.0, 6.75, h * 0.5 + 0.4), (24.0, wall_t, h), mat_index=1)
    add_box(bm, (-11.75, 0.0, h * 0.5 + 0.4), (wall_t, 13.0, h), mat_index=1)
    add_box(bm, (11.75, 0.0, h * 0.5 + 0.4), (wall_t, 13.0, h), mat_index=1)

    pillar_xs = [-10.5, -6.5, -2.5, 2.5, 6.5, 10.5]
    for px in pillar_xs:
        add_box(bm, (px, -6.75, h * 0.5 + 0.4), (1.4, wall_t, h), mat_index=1)

    add_box(bm, (0.0, -6.75, 1.3), (22.0, wall_t, 1.8), mat_index=0)
    add_box(bm, (0.0, -6.75, 3.8), (22.0, wall_t, 1.0), mat_index=0)
    add_box(bm, (0.0, -6.75, 5.3), (22.0, wall_t, 1.0), mat_index=0)
    add_box(bm, (0.0, -6.75, 7.9), (22.0, wall_t, 1.0), mat_index=0)

    add_box(bm, (0.0, -7.1, 4.35), (24.4, 0.8, 0.25), mat_index=0)
    add_box(bm, (0.0, -7.1, 8.4), (24.6, 0.9, 0.35), mat_index=0)


def build_ext_roof(bm):
    add_box(bm, (0.0, 0.0, 8.65), (24.6, 14.6, 0.3), mat_index=0)
    parapet_h = 0.9
    parapet_t = 0.4
    z_p = 8.8 + parapet_h * 0.5
    add_box(bm, (0.0, -7.1, z_p), (24.6, parapet_t, parapet_h), mat_index=0)
    add_box(bm, (0.0, 7.1, z_p), (24.6, parapet_t, parapet_h), mat_index=0)
    add_box(bm, (-12.1, 0.0, z_p), (parapet_t, 13.8, parapet_h), mat_index=0)
    add_box(bm, (12.1, 0.0, z_p), (parapet_t, 13.8, parapet_h), mat_index=0)

    add_box(bm, (-5.5, 2.5, 10.1), (4.5, 3.5, 2.6), mat_index=1)
    add_box(bm, (-5.5, 2.5, 11.5), (4.8, 3.8, 0.25), mat_index=2)


def build_int_corridor_ward(bm):
    length_y = 16.0
    width_x = 3.2
    height_z = 3.6
    wall_t = 0.25

    add_box(bm, (0.0, 0.0, -0.1), (width_x + 0.6, length_y, 0.2), mat_index=0)
    add_box(bm, (0.0, 0.0, height_z + 0.1), (width_x + 0.6, length_y, 0.2), mat_index=0)

    add_box(bm, (-1.6, -5.5, height_z * 0.5), (wall_t, 5.0, height_z), mat_index=1)
    add_box(bm, (-1.6, -1.8, 2.95), (wall_t, 2.4, 1.3), mat_index=1)
    add_box(bm, (-1.6, 1.5, 4.2), (wall_t, 4.2, height_z), mat_index=1)
    add_box(bm, (-1.6, 5.2, 2.95), (wall_t, 2.4, 1.3), mat_index=1)
    add_box(bm, (-1.6, 7.2, height_z * 0.5), (wall_t, 1.6, height_z), mat_index=1)

    add_box(bm, (1.6, 0.0, height_z * 0.5), (wall_t, length_y, height_z), mat_index=1)
    add_box(bm, (1.46, 0.0, 0.6), (0.04, length_y, 1.2), mat_index=2)

    add_box(bm, (-1.45, 0.0, 0.08), (0.05, length_y, 0.16), mat_index=2)
    add_box(bm, (1.45, 0.0, 0.08), (0.05, length_y, 0.16), mat_index=2)


def build_int_cell_room(bm):
    w, d, h = 4.2, 4.0, 3.4
    t = 0.25

    add_box(bm, (0.0, 0.0, -0.1), (w + t * 2, d + t * 2, 0.2), mat_index=0)
    add_box(bm, (0.0, 0.0, h + 0.1), (w + t * 2, d + t * 2, 0.2), mat_index=0)

    add_box(bm, (0.0, d * 0.5, h * 0.5), (w, t, h), mat_index=1)
    add_box(bm, (-w * 0.5, 0.0, h * 0.5), (t, d, h), mat_index=1)
    add_box(bm, (w * 0.5, 0.0, h * 0.5), (t, d, h), mat_index=1)

    add_box(bm, (-1.3, -d * 0.5, h * 0.5), (1.6, t, h), mat_index=1)
    add_box(bm, (1.55, -d * 0.5, h * 0.5), (0.9, t, h), mat_index=1)
    add_box(bm, (0.05, -d * 0.5, 2.8), (2.2, t, 1.2), mat_index=1)

    add_box(bm, (0.05, -d * 0.5, 1.1), (1.05, 0.12, 2.2), mat_index=3)
    add_box(bm, (0.52, -d * 0.56, 1.0), (0.08, 0.08, 0.18), mat_index=2)


def build_prop_bed_frame(bm):
    leg_positions = [(-0.92, -0.40), (0.92, -0.40), (-0.92, 0.40), (0.92, 0.40)]
    for lx, ly in leg_positions:
        add_box(bm, (lx, ly, 0.25), (0.06, 0.06, 0.50), mat_index=0)

    add_box(bm, (0.0, -0.40, 0.50), (1.96, 0.05, 0.06), mat_index=0)
    add_box(bm, (0.0, 0.40, 0.50), (1.96, 0.05, 0.06), mat_index=0)
    for px in (-0.85, -0.42, 0.0, 0.42, 0.85):
        add_box(bm, (px, 0.0, 0.50), (0.04, 0.82, 0.04), mat_index=0)

    add_box(bm, (-0.95, 0.0, 0.72), (0.06, 0.92, 0.96), mat_index=0)
    add_box(bm, (0.95, 0.0, 0.58), (0.06, 0.92, 0.68), mat_index=0)
    add_box(bm, (0.0, 0.0, 0.60), (1.84, 0.80, 0.14), mat_index=1)


def build_prop_ceiling_lamp(bm):
    add_box(bm, (0.0, 0.0, 0.0), (0.90, 0.28, 0.10), mat_index=0)
    add_box(bm, (0.0, 0.0, -0.055), (0.82, 0.22, 0.02), mat_index=1)


def export_obj(obj, filepath):
    bpy.ops.object.select_all(action='DESELECT')
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj

    if hasattr(bpy.ops.wm, "obj_export"):
        bpy.ops.wm.obj_export(
            filepath=filepath,
            export_selected_objects=True,
            export_materials=True,
            export_uv=True,
            export_normals=True,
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
            axis_forward='-Z',
            axis_up='Y',
        )


def main():
    ensure_dirs()
    clear_scene()
    generate_textures()
    materials = create_materials()

    modules = [
        ("asylum_ext_facade_main", build_ext_facade_main, ["concrete", "wall"], 0.35),
        ("asylum_ext_roof", build_ext_roof, ["concrete", "wall", "rust"], 0.35),
        ("asylum_int_corridor_ward", build_int_corridor_ward, ["concrete", "wall", "rust"], 0.5),
        ("asylum_int_cell_room", build_int_cell_room, ["concrete", "wall", "rust", "wood"], 0.5),
        ("asylum_prop_bed_frame", build_prop_bed_frame, ["rust", "concrete"], 1.0),
        ("asylum_prop_ceiling_lamp", build_prop_ceiling_lamp, ["rust", "lamp"], 2.0),
    ]

    for mod_name, fn, mat_order, uv_scale in modules:
        obj = build_module_object(mod_name, fn, materials, mat_order, uv_scale=uv_scale)
        out_obj_path = os.path.join(OUT_DIR, f"{mod_name}.obj")
        export_obj(obj, out_obj_path)

    bpy.ops.wm.save_as_mainfile(filepath=os.path.join(OUT_DIR, "asylum_modules_source.blend"))
    print(f"[EAGE] Wygenerowano moduły szpitala w: {OUT_DIR}")


if __name__ == "__main__":
    main()
