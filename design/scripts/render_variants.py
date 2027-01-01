import bpy
import sys, os, math

# paths
SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
DESIGN_DIR = os.path.dirname(SCRIPT_DIR)
COMP_DIR = os.path.join(DESIGN_DIR, "components")
sys.path.insert(0, SCRIPT_DIR)
sys.path.insert(0, COMP_DIR)

import config
from knob import build as build_knob
from panel import build as build_panel

def clean_scene():
    bpy.ops.object.select_all(action='SELECT')
    bpy.ops.object.delete(use_global=False)
    for block in bpy.data.meshes:
        if block.users == 0: bpy.data.meshes.remove(block)
    for block in bpy.data.materials:
        if block.users == 0: bpy.data.materials.remove(block)

def setup_light():
    bpy.ops.object.light_add(type='AREA', location=config.LIGHT["key_location"])
    key = bpy.context.active_object
    key.name = "KeyLight"
    key.data.energy = config.LIGHT["key_energy"]
    key.data.size = config.LIGHT["key_size"]
    key.rotation_euler = (math.radians(55), 0, math.radians(25))

    bpy.ops.object.light_add(type='AREA', location=(-0.3, -0.2, 0.25))
    fill = bpy.context.active_object
    fill.name = "FillLight"
    fill.data.energy = config.LIGHT["fill_energy"]
    fill.data.size = 0.5
    fill.rotation_euler = (math.radians(70), 0, math.radians(-35))

def setup_camera(location, rotation_deg, lens=60, ortho=False, ortho_scale=0.6):
    bpy.ops.object.camera_add(location=location)
    cam = bpy.context.active_object
    cam.rotation_euler = tuple(math.radians(a) for a in rotation_deg)
    cam.data.lens = lens
    if ortho:
        cam.data.type = 'ORTHO'
        cam.data.ortho_scale = ortho_scale
    bpy.context.scene.camera = cam
    return cam

def add_label(text, location, size=0.02):
    bpy.ops.object.text_add(location=location)
    t = bpy.context.active_object
    t.data.body = text
    t.data.size = size
    t.data.align_x = 'CENTER'
    t.rotation_euler = (math.radians(90), 0, 0)
    mat = bpy.data.materials.get("MAT_Label")
    if mat is None:
        mat = bpy.data.materials.new("MAT_Label")
        mat.use_nodes = True
        mat.node_tree.nodes["Principled BSDF"].inputs["Base Color"].default_value = (0.9,0.9,0.88,1)
        mat.node_tree.nodes["Principled BSDF"].inputs["Roughness"].default_value = 1.0
    t.data.materials.append(mat)
    return t

def setup_render(fast=True):
    s = bpy.context.scene
    r = config.RENDER_FAST if fast else config.RENDER_FINAL
    s.render.engine = r["engine"]
    s.render.resolution_x = r["resolution_x"]
    s.render.resolution_y = r["resolution_y"]
    s.render.resolution_percentage = 100
    engine = r["engine"]
    if "EEVEE" in engine:
        try:
            s.eevee.taa_render_samples = r["samples"]
        except Exception:
            pass
    else:
        s.cycles.samples = r["samples"]
    s.render.image_settings.file_format = 'PNG'
    s.render.film_transparent = False
    # world
    world = s.world
    if world is None:
        world = bpy.data.worlds.new("World")
        s.world = world
    world.use_nodes = True
    bg = world.node_tree.nodes.get("Background")
    if bg:
        bg.inputs[0].default_value = (0.08, 0.08, 0.08, 1)
        bg.inputs[1].default_value = 0.5

def main():
    clean_scene()
    setup_render(fast=True)
    setup_light()

    knob_row_z = 0.16
    panel_row_z = -0.08
    xs = [-0.30, 0.0, 0.30]

    for variant, x in zip(["A", "B", "C"], xs):
        build_knob(name=f"Knob{variant}", location=(x, 0, knob_row_z), radius=0.040, variant=variant)
        add_label(variant, (x, -0.02, 0.060), size=0.035)

    for variant, x in zip(["A", "B", "C"], xs):
        build_panel(name=f"Panel{variant}", location=(x, 0, panel_row_z), width=0.26, height=0.14, depth=0.012, variant=variant)
        add_label(variant, (x, -0.02, -0.20), size=0.035)

    setup_camera(location=(0.0, -1.0, -0.02), rotation_deg=(90, 0, 0), ortho=True, ortho_scale=0.9)

    out = os.path.join(DESIGN_DIR, "renders", "variantes.png")
    bpy.context.scene.render.filepath = out
    bpy.ops.render.render(write_still=True)
    print("RENDERED:", out)

if __name__ == "__main__":
    main()
