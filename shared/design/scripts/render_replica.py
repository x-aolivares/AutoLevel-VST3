import bpy, sys, os, math, random
from mathutils import Vector

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
DESIGN_DIR = os.path.dirname(SCRIPT_DIR)
COMP_DIR = os.path.join(DESIGN_DIR, "components")
sys.path.insert(0, SCRIPT_DIR)
sys.path.insert(0, COMP_DIR)

import config
from panel import build as build_panel
from screw import build as build_screw

# Réplica visual (ejercicio personal, sin distribución) de la unidad crema
# de la foto de referencia: composición, perillas grandes con ventana de
# puntero, perillas chicas, vúmetro analógico y tira de botones segmentados.
# Marca y etiquetas: AUTOLEVEL (no se copian logo ni nombre comercial).

W, H, D = 0.38, 0.20, 0.014
FRONT = -D / 2.0


def clean_scene():
    bpy.ops.object.select_all(action='SELECT')
    bpy.ops.object.delete(use_global=False)
    for block in [bpy.data.meshes, bpy.data.materials, bpy.data.curves, bpy.data.fonts]:
        for b in list(block):
            if b.users == 0:
                block.remove(b)


def mat(name, color, metallic=0.0, roughness=0.4, emission=None):
    m = bpy.data.materials.get(name)
    if m:
        return m
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    bsdf = m.node_tree.nodes.get("Principled BSDF")
    bsdf.inputs["Base Color"].default_value = color
    bsdf.inputs["Metallic"].default_value = metallic
    bsdf.inputs["Roughness"].default_value = roughness
    if emission:
        bsdf.inputs["Emission Color"].default_value = emission
        bsdf.inputs["Emission Strength"].default_value = 1.2
    return m


_FONT = [None, None]
def _font(bold=True):
    idx = 0 if bold else 1
    if _FONT[idx] is None:
        paths = (r"C:\Windows\Fonts\ARIALNB.TTF", r"C:\Windows\Fonts\arialbd.ttf") if bold \
            else (r"C:\Windows\Fonts\ARIALNI.TTF", r"C:\Windows\Fonts\ariali.ttf")
        for p in paths:
            try:
                _FONT[idx] = bpy.data.fonts.load(p)
                break
            except Exception:
                pass
    return _FONT[idx]


def add_text(name, text, location, size=0.01, color=(0.02, 0.018, 0.015, 1), bold=True):
    bpy.ops.object.text_add(location=location)
    t = bpy.context.active_object
    t.name = name[:60]
    t.data.body = text
    t.data.size = size
    t.data.align_x = 'CENTER'
    f = _font(bold)
    if f:
        t.data.font = f
    t.data.extrude = 0.0003
    t.rotation_euler = (math.radians(90), 0, 0)
    t.visible_shadow = False
    t.data.materials.append(mat("MAT_T_" + name[:34], color, roughness=0.7))
    return t


def add_box(name, location, scale, material, bevel=0.0, rot_y=0.0):
    bpy.ops.mesh.primitive_cube_add(size=1, location=location)
    o = bpy.context.active_object
    o.name = name[:60]
    o.scale = scale
    if rot_y:
        o.rotation_euler.y = rot_y
    if bevel > 0:
        bpy.ops.object.modifier_add(type='BEVEL')
        o.modifiers["Bevel"].width = bevel
        o.modifiers["Bevel"].segments = 2
        bpy.ops.object.modifier_apply(modifier="Bevel")
    if o.data.materials:
        o.data.materials[0] = material
    else:
        o.data.materials.append(material)
    return o


def add_disc(name, location, radius, depth, material):
    bpy.ops.mesh.primitive_cylinder_add(vertices=40, radius=radius, depth=depth, location=location)
    o = bpy.context.active_object
    o.name = name[:60]
    o.rotation_euler.x = math.radians(90)
    o.data.materials.append(material)
    return o


BAKELITE = None
def bakelite():
    global BAKELITE
    if BAKELITE is None:
        BAKELITE = mat("MAT_BakeliteBlk", (0.045, 0.045, 0.048, 1), metallic=0.08, roughness=0.38)
    return BAKELITE


def knurled_body(name, cx, cz, cy, radius, depth):
    bpy.ops.mesh.primitive_cylinder_add(vertices=64, radius=radius, depth=depth, location=(cx, cy, cz))
    body = bpy.context.active_object
    body.name = name
    body.rotation_euler.x = math.radians(90)
    bpy.ops.object.modifier_add(type='BEVEL')
    body.modifiers["Bevel"].width = 0.0012
    body.modifiers["Bevel"].segments = 2
    bpy.ops.object.modifier_apply(modifier="Bevel")
    body.data.materials.append(bakelite())
    # estrías en el borde (plano XZ)
    for i in range(40):
        a = (i / 40.0) * math.tau
        rx = cx + math.cos(a) * (radius - 0.0003)
        rz = cz + math.sin(a) * (radius - 0.0003)
        bpy.ops.mesh.primitive_cube_add(size=1, location=(rx, cy, rz))
        r = bpy.context.active_object
        r.name = f"{name}_K{i}"
        r.scale = (0.0026, depth * 0.82, 0.0016)
        r.rotation_euler.y = -a
        r.data.materials.append(bakelite())
    return body


def big_knob(name, cx, cz, radius, angle_deg, numbers, label):
    front_y = FRONT - 0.010
    knurled_body(name, cx, cz, front_y + 0.006, radius, 0.020)
    # ventana de puntero crema con borde oscuro (firma de la unidad de referencia)
    a = math.radians(angle_deg)
    dx, dz = math.sin(a), math.cos(a)
    wy = FRONT - 0.0152
    for tag, sx, sz, col, yy in [
            ("Border", radius * 0.58, radius * 1.10, (0.03, 0.03, 0.03, 1), wy + 0.0008),
            ("Window", radius * 0.46, radius * 0.98, (0.82, 0.80, 0.74, 1), wy)]:
        add_box(f"{name}_{tag}",
                (cx + dx * radius * 0.30, yy, cz + dz * radius * 0.30),
                (sx, 0.0016, sz), mat(f"{name}_{tag}M", col, roughness=0.35),
                bevel=0.0008, rot_y=-a)
    # números serigrafiados alrededor del arco superior
    for lab, adeg in numbers:
        aa = math.radians(adeg)
        r = radius + 0.0105
        add_text(f"{name}_N{lab}", lab,
                 (cx + math.sin(aa) * r, FRONT - 0.003, cz + math.cos(aa) * r),
                 size=0.0048, color=(0.02, 0.018, 0.015, 1))
    add_text(f"{name}_Lbl", label, (cx, FRONT - 0.004, cz - radius - 0.016),
             size=0.0062, color=(0.02, 0.018, 0.015, 1))


def small_knob(name, cx, cz, angle_deg, numbers, label):
    radius = 0.0155
    knurled_body(name, cx, cz, FRONT - 0.004, radius, 0.014)
    a = math.radians(angle_deg)
    dx, dz = math.sin(a), math.cos(a)
    add_box(f"{name}_Ptr", (cx + dx * radius * 0.42, FRONT - 0.0115, cz + dz * radius * 0.42),
            (0.0022, 0.0012, radius * 0.85),
            mat(f"{name}PtrM", (0.93, 0.91, 0.86, 1), roughness=0.35), bevel=0.0, rot_y=-a)
    add_disc(f"{name}_Hub", (cx, FRONT - 0.0115, cz), 0.0032, 0.0016,
             mat(f"{name}HubM", (0.10, 0.10, 0.10, 1), metallic=0.4, roughness=0.4))
    for lab, adeg in numbers:
        aa = math.radians(adeg)
        r = radius + 0.0075
        add_text(f"{name}_N{lab}", lab,
                 (cx + math.sin(aa) * r, FRONT - 0.003, cz + math.cos(aa) * r),
                 size=0.0038, color=(0.02, 0.018, 0.015, 1))
    add_text(f"{name}_Lbl", label, (cx, FRONT - 0.003, cz - radius - 0.008),
             size=0.0048, color=(0.02, 0.018, 0.015, 1))


def vu_meter(cx, cz):
    frame_m = mat("VU_Frame", (0.06, 0.06, 0.06, 1), metallic=0.4, roughness=0.4)
    add_box("VU_Frame", (cx, FRONT - 0.003, cz), (0.068, 0.007, 0.086), frame_m, bevel=0.002)
    add_box("VU_Face", (cx, FRONT - 0.007, cz), (0.060, 0.002, 0.077),
            mat("VU_FaceM", (0.88, 0.78, 0.52, 1), roughness=0.5), bevel=0.001)
    pivot_z = cz - 0.023
    ink = mat("VU_Ink", (0.02, 0.018, 0.015, 1), roughness=0.5)
    red = mat("VU_Red", (0.58, 0.10, 0.05, 1), roughness=0.5)
    # arco de ticks
    for i in range(14):
        adeg = -52 + i * 8
        a = math.radians(adeg)
        r = 0.036
        tx, tz = cx + math.sin(a) * r, pivot_z + math.cos(a) * r
        add_box(f"VU_T{i}", (tx, FRONT - 0.0085, tz), (0.0014, 0.001, 0.0075 if i % 2 == 0 else 0.0045),
                red if adeg >= 32 else ink, bevel=0.0, rot_y=-a)
    for lab, adeg in [("-24", -44), ("-12", -22), ("0", 0), ("+12", 22), ("+24", 44)]:
        a = math.radians(adeg)
        r = 0.040
        add_text(f"VU_N{lab}", lab, (cx + math.sin(a) * r, FRONT - 0.0088, pivot_z + math.cos(a) * r),
                 size=0.0052, color=(0.58, 0.10, 0.05, 1) if adeg == 48 else (0.02, 0.018, 0.015, 1))
    # aguja en 0 (+6° de vida)
    na = math.radians(6)
    nl = 0.036
    add_box("VU_Needle", (cx + math.sin(na) * nl * 0.42, FRONT - 0.0095, pivot_z + math.cos(na) * nl * 0.42),
            (0.0018, 0.001, nl), mat("VU_NeedM", (0.14, 0.10, 0.07, 1), roughness=0.4), bevel=0.0, rot_y=-na)
    add_disc("VU_Pivot", (cx, FRONT - 0.0095, pivot_z), 0.0058, 0.0024, ink)
    add_text("VU_Lbl", "GANANCIA", (cx, FRONT - 0.009, pivot_z - 0.011),
             size=0.0050, color=(0.16, 0.12, 0.08, 1))


def build():
    # marco negro trasero (borde de rack) + panel crema A
    add_box("Backing", (0, 0.0035, 0), (W + 0.014, 0.010, H + 0.014),
            mat("MAT_BackBlk", (0.02, 0.02, 0.022, 1), metallic=0.3, roughness=0.5), bevel=0.002)
    build_panel(name="Panel", location=(0, 0, 0), width=W, height=H, depth=D, variant="A")

    # tornillos en orejas y esquinas del marco
    for sx, sz, lab, ang in [(-W/2 + 0.006, H/2 - 0.016, "TL", 35), (W/2 - 0.006, H/2 - 0.016, "TR", 120),
                             (-W/2 + 0.006, -H/2 + 0.016, "BL", 80), (W/2 - 0.006, -H/2 + 0.016, "BR", -20),
                             (-W/2 + 0.006, 0.0, "ML", 10), (W/2 - 0.006, 0.0, "MR", 75)]:
        build_screw(name=f"Screw_{lab}", location=(sx, FRONT - 0.0012, sz),
                    radius=0.0034, height=0.0020, slot_angle_deg=ang)

    # título con filetes + subtítulo itálico
    ink = mat("MAT_InkDark", (0.02, 0.018, 0.015, 1), roughness=0.55)
    tz = H / 2 - 0.018
    add_box("RuleL", (-0.128, FRONT - 0.002, tz + 0.002), (0.085, 0.0012, 0.0018), ink)
    add_box("RuleR", (0.128, FRONT - 0.002, tz + 0.002), (0.085, 0.0012, 0.0018), ink)
    add_text("Title", "AUTOLEVEL", (0, FRONT - 0.003, tz), size=0.0155, color=(0.02, 0.018, 0.015, 1))
    add_text("Sub", "Auto gain circuits", (0, FRONT - 0.003, tz - 0.011), size=0.0060,
             color=(0.06, 0.05, 0.04, 1), bold=False)

    row_z = -0.006
    # perilla chica izquierda (equivalente visual a la de la unidad)
    small_knob("KnobFix", -0.158, row_z + 0.004, -20, [("0", -120), ("5", 120)], "FIJAR")

    # perilla grande izquierda = OBJETIVO
    big_knob("KnobObj", -0.092, row_z, 0.029, -28,
             [("-40", -135), ("-30", -85), ("-20", -35), ("-10", 40), ("-6", 95)], "OBJETIVO")

    # dos perillas chicas centrales
    small_knob("KnobLook", -0.022, row_z + 0.002, 10, [("0", -120), ("2.5", 0), ("5", 120)], "LOOKAHEAD")
    small_knob("KnobVel", 0.024, row_z + 0.002, 45, [("0", -120), ("1.5", 0), ("3", 120)], "VELOCIDAD")

    # perilla grande derecha = GANANCIA (posición del OUTPUT de referencia)
    big_knob("KnobGain", 0.078, row_z, 0.029, 18,
             [("-24", -130), ("-12", -70), ("0", 0), ("+12", 70), ("+24", 130)], "GANANCIA")

    # vúmetro a la derecha
    vu_meter(0.144, 0.016)

    # tira segmentada inferior (equivalente a AMP MODULES de la referencia)
    add_text("StripLbl", "CONTROL", (0.002, FRONT - 0.003, -0.052), size=0.0048, color=(0.02, 0.018, 0.015, 1))
    plate = mat("MAT_Plate", (0.16, 0.15, 0.13, 1), metallic=0.5, roughness=0.35)
    add_box("StripPlate", (0.002, FRONT - 0.0025, -0.068), (0.150, 0.004, 0.023), plate, bevel=0.0015)
    pill_m = mat("MAT_Pill", (0.55, 0.52, 0.47, 1), metallic=0.6, roughness=0.3)
    pill_d = mat("MAT_PillD", (0.25, 0.24, 0.22, 1), metallic=0.5, roughness=0.4)
    for i, lab in enumerate(["FIJAR", "LUFS", "RMS", "AVANZADO", "HIST.", "-18"]):
        px = -0.062 + i * 0.0255
        add_box(f"Pill{i}", (px, FRONT - 0.005, -0.073), (0.021, 0.002, 0.010),
                pill_m if lab == "FIJAR" else pill_d, bevel=0.0012)
        add_disc(f"PillDot{i}", (px, FRONT - 0.005, -0.060), 0.0011, 0.0012,
                 mat(f"MAT_Dot{i}", (0.85, 0.80, 0.70, 1), roughness=0.4))
        add_text(f"PillLbl{i}", lab, (px, FRONT - 0.0065, -0.073), size=0.0034,
                 color=(0.92, 0.90, 0.85, 1) if lab == "FIJAR" else (0.75, 0.73, 0.68, 1))


def main():
    clean_scene()
    s = bpy.context.scene
    s.render.engine = config.RENDER_FAST["engine"]
    s.render.resolution_x, s.render.resolution_y = 1600, 900
    s.render.resolution_percentage = 100
    try:
        s.eevee.taa_render_samples = config.RENDER_FAST["samples"]
    except Exception:
        pass
    s.render.image_settings.file_format = 'PNG'
    world = bpy.data.worlds.new("World") if s.world is None else s.world
    s.world = world
    world.use_nodes = True
    bg = world.node_tree.nodes.get("Background")
    bg.inputs[0].default_value = (0.05, 0.05, 0.05, 1)
    bg.inputs[1].default_value = 0.35

    bpy.ops.object.light_add(type='AREA', location=(0.22, -0.45, 0.40))
    key = bpy.context.active_object
    key.data.energy, key.data.size = 10.5, 0.30
    key.rotation_euler = ((Vector((0, 0, 0)) - Vector(key.location)).to_track_quat('-Z', 'Y').to_euler())
    bpy.ops.object.light_add(type='AREA', location=(-0.30, -0.30, 0.12))
    fill = bpy.context.active_object
    fill.data.energy, fill.data.size = 0.7, 0.5
    fill.rotation_euler = ((Vector((0, 0, 0)) - Vector(fill.location)).to_track_quat('-Z', 'Y').to_euler())

    build()

    bpy.ops.object.camera_add(location=(0.0, -1.0, 0.0))
    cam = bpy.context.active_object
    cam.rotation_euler = (math.radians(90), 0, 0)
    cam.data.type = 'ORTHO'
    cam.data.ortho_scale = 0.46
    s.camera = cam

    out = os.path.join(DESIGN_DIR, "renders", "replica.png")
    s.render.filepath = out
    bpy.ops.render.render(write_still=True)
    print("RENDERED:", out)


if __name__ == "__main__":
    main()
