import bpy, sys, os, math
from mathutils import Vector

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
DESIGN_DIR = os.path.dirname(SCRIPT_DIR)
COMP_DIR = os.path.join(DESIGN_DIR, "components")
sys.path.insert(0, SCRIPT_DIR)
sys.path.insert(0, COMP_DIR)

import config
from knob import build as build_knob
from panel import build as build_panel
from screw import build as build_screw
from switch import build as build_switch

# Panel elegido: B (gunmetal). Perilla elegida: A (bakelita + tapa aluminio + marca roja).
# Layout desde el borde superior (top), como el mockup v3.
W = 0.36
H_CLOSED = 0.21
H_EXPANDED = 0.30
D = 0.018


def clean_scene():
    bpy.ops.object.select_all(action='SELECT')
    bpy.ops.object.delete(use_global=False)
    for block in [bpy.data.meshes, bpy.data.materials, bpy.data.curves]:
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
        bsdf.inputs["Emission Strength"].default_value = 1.5
    return m


_FONT = [None]
def _load_font():
    if _FONT[0] is None:
        for path in (r"C:\Windows\Fonts\ARIALNB.TTF", r"C:\Windows\Fontsrialbd.ttf"):
            try:
                _FONT[0] = bpy.data.fonts.load(path)
                break
            except Exception:
                pass
    return _FONT[0]


def add_text(name, text, location, size=0.01, color=(0.85, 0.83, 0.80, 1)):
    bpy.ops.object.text_add(location=location)
    t = bpy.context.active_object
    t.name = name[:60]
    t.data.body = text
    t.data.size = size
    t.data.align_x = 'CENTER'
    f = _load_font()
    if f:
        t.data.font = f
    t.data.extrude = 0.0004
    t.visible_shadow = False
    t.rotation_euler = (math.radians(90), 0, 0)
    t.data.materials.append(mat("MAT_Text_" + name[:36], color, metallic=0.0, roughness=0.8))
    return t


def add_box(name, location, scale, material, bevel=0.001, rot_y=0.0):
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
    bpy.ops.mesh.primitive_cylinder_add(vertices=32, radius=radius, depth=depth, location=location)
    o = bpy.context.active_object
    o.name = name[:60]
    o.rotation_euler.x = math.radians(90)
    o.data.materials.append(material)
    return o


def setup_light():
    # Una sola dirección principal (clave arriba-derecha) + relleno mínimo
    bpy.ops.object.light_add(type='AREA', location=(0.35, -0.55, 0.55))
    key = bpy.context.active_object
    key.name = "KeyLight"
    key.data.energy = 20.0
    key.data.size = 0.30
    target = Vector((0, 0, -0.05))
    key.rotation_euler = (target - Vector(key.location)).to_track_quat('-Z', 'Y').to_euler()

    bpy.ops.object.light_add(type='AREA', location=(-0.45, -0.35, 0.15))
    fill = bpy.context.active_object
    fill.name = "FillLight"
    fill.data.energy = 0.6
    fill.data.size = 0.6
    fill.rotation_euler = (target - Vector(fill.location)).to_track_quat('-Z', 'Y').to_euler()


def setup_render(fast=True):
    s = bpy.context.scene
    r = config.RENDER_FAST if fast else config.RENDER_FINAL
    s.render.engine = r["engine"]
    s.render.resolution_x = 1600
    s.render.resolution_y = 900
    s.render.resolution_percentage = 100
    if "EEVEE" in r["engine"]:
        try:
            s.eevee.taa_render_samples = r["samples"]
        except Exception:
            pass
    else:
        s.cycles.samples = r["samples"]
    s.render.image_settings.file_format = 'PNG'
    s.render.film_transparent = False
    world = s.world
    if world is None:
        world = bpy.data.worlds.new("World")
        s.world = world
    world.use_nodes = True
    bg = world.node_tree.nodes.get("Background")
    if bg:
        bg.inputs[0].default_value = (0.05, 0.05, 0.05, 1)
        bg.inputs[1].default_value = 0.35


def knob_scale(prefix, cx, cz, front, tick_mat, dark_mat, min_lab, max_lab):
    """Escala serigrafiada: marcas 270° y números en los extremos, como el rack."""
    for i in range(11):
        a_deg = -135 + i * 27
        a = math.radians(a_deg)
        r = 0.0335
        tx = cx + math.sin(a) * r
        tz = cz + math.cos(a) * r
        major = (i % 5 == 0) or i in (0, 10)
        add_box(f"{prefix}_Tick{i}", (tx, front - 0.0035, tz),
                (0.0013, 0.001, 0.0065 if major else 0.004),
                tick_mat, bevel=0.0, rot_y=-a)
    for lab, a_deg in [(min_lab, -135), (max_lab, 135)]:
        a = math.radians(a_deg)
        r = 0.0425
        add_text(f"{prefix}_Num{lab}", lab,
                 (cx + math.sin(a) * r, front - 0.004, cz + math.cos(a) * r),
                 size=0.0050, color=(0.82, 0.80, 0.75, 1))


def build_plugin(origin, expanded, name_prefix):
    ox, oy, oz = origin
    H = H_EXPANDED if expanded else H_CLOSED
    top = oz + H / 2.0
    front = oy - D / 2.0
    P = name_prefix

    build_panel(name=f"{P}_Panel", location=(ox, oy, oz), width=W, height=H, depth=D, variant="B")

    # Tornillos con arandela oscura en las esquinas de las orejas
    washer_mat = mat(f"{P}_Washer", (0.10, 0.10, 0.10, 1), metallic=0.6, roughness=0.35)
    for sx, tz, label, ang in [(-W/2 + 0.006, top - 0.016, "TL", 35),
                               (W/2 - 0.006, top - 0.016, "TR", 120),
                               (-W/2 + 0.006, oz - H/2 + 0.016, "BL", 80),
                               (W/2 - 0.006, oz - H/2 + 0.016, "BR", -20)]:
        add_disc(f"{P}_Wash_{label}", (ox + sx, front - 0.0006, tz), 0.0043, 0.0012, washer_mat)
        build_screw(name=f"{P}_Screw_{label}", location=(ox + sx, front - 0.0012, tz),
                    radius=0.0033, height=0.0020, slot_angle_deg=ang)

    # Título serigrafiado con filetes laterales + subtítulo (tratamiento tipo rack, identidad propia)
    ink = mat(f"{P}_Ink", (0.82, 0.80, 0.75, 1), metallic=0.1, roughness=0.5)
    title_z = top - 0.019
    add_box(f"{P}_RuleL", (ox - 0.098, front - 0.002, title_z + 0.002), (0.085, 0.0012, 0.0016), ink, bevel=0.0)
    add_box(f"{P}_RuleR", (ox + 0.098, front - 0.002, title_z + 0.002), (0.085, 0.0012, 0.0016), ink, bevel=0.0)
    add_text(f"{P}_Title", "AUTOLEVEL", (ox, front - 0.003, title_z), size=0.0155)
    add_text(f"{P}_Sub", "A U T O   G A I N", (ox, front - 0.003, title_z - 0.010), size=0.0054,
             color=(0.62, 0.60, 0.55, 1))

    frame_mat = mat(f"{P}_FrameMat", (0.15, 0.15, 0.15, 1), metallic=0.7, roughness=0.28)
    screen_mat = mat(f"{P}_ScreenMat", (0.12, 0.14, 0.12, 1), roughness=0.25)
    disp_cz = top - 0.074
    disp_h = 0.068

    # ---------------- HISTORIAL ----------------
    hist_cx = ox - 0.064
    add_box(f"{P}_HistFrame", (hist_cx, front - 0.002, disp_cz), (0.165, 0.006, disp_h), frame_mat, bevel=0.0015)
    add_box(f"{P}_HistScreen", (hist_cx, front - 0.0055, disp_cz), (0.152, 0.002, disp_h - 0.012), screen_mat, bevel=0.0005)
    add_text(f"{P}_HistLbl", "HISTORIAL", (hist_cx - 0.055, front - 0.0075, disp_cz + disp_h/2 - 0.010),
             size=0.0044, color=(0.85, 0.88, 0.78, 1))
    add_text(f"{P}_HistUnit", "dB", (hist_cx + 0.063, front - 0.0075, disp_cz + disp_h/2 - 0.010),
             size=0.0040, color=(0.55, 0.62, 0.55, 1))
    # grilla
    grid_mat = mat(f"{P}_Grid", (0.20, 0.24, 0.20, 1), roughness=0.4)
    for gi, gz in enumerate([-0.018, -0.002, 0.014]):
        add_box(f"{P}_GridH{gi}", (hist_cx, front - 0.0068, disp_cz + gz), (0.142, 0.0008, 0.0009), grid_mat, bevel=0.0)
    for gi in range(7):
        gx = hist_cx - 0.063 + gi * 0.021
        add_box(f"{P}_GridV{gi}", (gx, front - 0.0068, disp_cz - 0.004), (0.0009, 0.0008, 0.046), grid_mat, bevel=0.0)
    # barras de nivel + objetivo punteado
    bar_mat = mat(f"{P}_BarMat", (0.45, 0.72, 0.38, 1), roughness=0.35, emission=(0.18, 0.42, 0.12, 1))
    for i in range(22):
        bx = hist_cx - 0.063 + i * 0.0060
        bh = 0.008 + (0.5 + 0.5 * math.sin(i * 12.9898) * math.cos(i * 4.1414)) * 0.030
        add_box(f"{P}_Bar{i}", (bx, front - 0.0072, disp_cz - 0.022 + bh/2),
                (0.0032, 0.001, bh), bar_mat, bevel=0.0)
    tgt_mat = mat(f"{P}_Tgt", (0.95, 0.72, 0.25, 1), roughness=0.3, emission=(0.8, 0.5, 0.1, 1))
    for i in range(16):
        tx = hist_cx - 0.066 + i * 0.0088
        add_box(f"{P}_Tgt{i}", (tx, front - 0.0072, disp_cz + 0.002), (0.005, 0.001, 0.0014), tgt_mat, bevel=0.0)

    # ---------------- VÚMETRO ANALÓGICO DE GANANCIA ----------------
    vu_cx = ox + 0.104
    add_box(f"{P}_VUFrame", (vu_cx, front - 0.002, disp_cz), (0.115, 0.006, disp_h), frame_mat, bevel=0.0015)
    add_box(f"{P}_VUScreen", (vu_cx, front - 0.0055, disp_cz), (0.102, 0.002, disp_h - 0.012),
            mat(f"{P}_VUFace", (0.87, 0.79, 0.58, 1), roughness=0.55), bevel=0.0005)
    add_text(f"{P}_VULbl", "GANANCIA", (vu_cx, front - 0.0078, disp_cz - 0.0295),
             size=0.0052, color=(0.12, 0.09, 0.06, 1))
    pivot_z = disp_cz - 0.020
    pivot = (vu_cx, front - 0.0078, pivot_z)
    dark_ink = mat(f"{P}_VUInk", (0.08, 0.07, 0.06, 1), roughness=0.5)
    red_ink = mat(f"{P}_VURed", (0.55, 0.10, 0.06, 1), roughness=0.5)
    for i in range(11):
        a_deg = -50 + i * 10
        a = math.radians(a_deg)
        r = 0.036
        tx = vu_cx + math.sin(a) * r
        tz = pivot_z + math.cos(a) * r
        major = (i % 2 == 0)
        add_box(f"{P}_VUTick{i}", (tx, front - 0.0072, tz),
                (0.0012, 0.001, 0.007 if major else 0.0045),
                red_ink if a_deg >= 40 else dark_ink, bevel=0.0, rot_y=-a)
    for lab, a_deg in [("-24", -48), ("-12", -24), ("0", 0), ("+12", 24), ("+24", 48)]:
        a = math.radians(a_deg)
        r = 0.0435
        add_text(f"{P}_VUNum{lab}", lab,
                 (vu_cx + math.sin(a) * r, front - 0.0074, pivot_z + math.cos(a) * r),
                 size=0.0058, color=(0.55, 0.10, 0.06, 1) if a_deg == 48 else (0.08, 0.07, 0.05, 1))
    # aguja apuntando a ~+6 (18°)
    na = math.radians(18)
    nlen = 0.041
    add_box(f"{P}_Needle",
            (vu_cx + math.sin(na) * nlen * 0.42, front - 0.0082, pivot_z + math.cos(na) * nlen * 0.42),
            (0.0016, 0.001, nlen), mat(f"{P}_NeedleM", (0.12, 0.08, 0.06, 1), roughness=0.4),
            bevel=0.0, rot_y=-na)
    add_disc(f"{P}_Pivot", pivot, 0.0050, 0.0022, dark_ink)

    # ---------------- FILA DE CONTROLES ----------------
    knob_cz = top - 0.148
    knob_y = front - 0.002
    light_ink = mat(f"{P}_TickMat", (0.78, 0.76, 0.71, 1), metallic=0.2, roughness=0.5)

    # Interruptores Fijar / Unidad (placas con palanca)
    for tag, sx, lbl1, lbl2, on in [
            ("Fix", ox - 0.140, "FIJAR", "GANANCIA", False),
            ("Unit", ox - 0.100, "UNIDAD", "LUFS / RMS", True)]:
        build_switch(name=f"{P}_Sw{tag}", location=(sx, front - 0.002, knob_cz), on=on)
        add_text(f"{P}_{tag}Lbl1", lbl1, (sx, front - 0.006, knob_cz - 0.026), size=0.0054)
        add_text(f"{P}_{tag}Lbl2", lbl2, (sx, front - 0.006, knob_cz - 0.032), size=0.0054)
    led_mat = mat(f"{P}_LedOff", (0.32, 0.09, 0.06, 1), metallic=0.1, roughness=0.3)
    bpy.ops.mesh.primitive_uv_sphere_add(radius=0.0032, location=(ox - 0.140, front - 0.004, knob_cz + 0.024))
    led = bpy.context.active_object
    led.name = f"{P}_Led"
    led.data.materials.append(led_mat)
    add_disc(f"{P}_LedBezel", (ox - 0.140, front - 0.002, knob_cz + 0.024), 0.0045, 0.0015,
             mat(f"{P}_Bezel", (0.12, 0.12, 0.12, 1), metallic=0.7, roughness=0.3))

    # Perillas principales con escala serigrafiada y números
    for kname, kx, kval, ang, mn, mx in [
            ("Objetivo", ox - 0.028, "-18", -25, "-40", "-6"),
            ("Lookahead", ox + 0.045, "1 s", 20, "0", "5"),
            ("Velocidad", ox + 0.118, "0.5 s", 60, "0", "3")]:
        build_knob(name=f"{P}_Knob_{kname}", location=(kx, knob_y, knob_cz),
                   radius=0.024, variant="A", angle_deg=ang)
        knob_scale(f"{P}_KS_{kname}", kx, knob_cz, front, light_ink, light_ink, mn, mx)
        add_text(f"{P}_KL_{kname}", kname.upper() + "  " + kval, (kx, front - 0.006, knob_cz - 0.050),
                 size=0.0056)

    # Botón Avanzado
    adv_btn_z = top - 0.198
    add_box(f"{P}_AdvBtnBox", (ox - 0.120, front - 0.003, adv_btn_z),
            (0.068, 0.004, 0.0135),
            mat(f"{P}_BtnMat", (0.62, 0.62, 0.60, 1), metallic=0.5, roughness=0.35), bevel=0.001)
    add_text(f"{P}_AdvBtn", ("^  AVANZADO" if expanded else "v  AVANZADO"),
             (ox - 0.120, front - 0.009, adv_btn_z), size=0.0062, color=(0.08, 0.08, 0.08, 1))

    # ---------------- AVANZADO (crece hacia abajo) ----------------
    if expanded:
        div_z = top - 0.210
        add_box(f"{P}_Divider", (ox, front - 0.003, div_z), (0.31, 0.001, 0.0012),
                mat(f"{P}_DivMat", (0.42, 0.42, 0.42, 1), metallic=0.5, roughness=0.4), bevel=0.0)
        adv_cz = top - 0.250
        for kname, kx, kval, ang, mn, mx, lid in [
                ("RangoMax", ox - 0.035, "12 dB", 35, "0", "24", "RANGO MAXIMO"),
                ("Umbral", ox + 0.075, "-50 dB", -40, "-70", "-30", "UMBRAL DE SILENCIO")]:
            build_knob(name=f"{P}_Knob_{kname}", location=(kx, knob_y, adv_cz),
                       radius=0.021, variant="A", angle_deg=ang)
            knob_scale(f"{P}_KS_{kname}", kx, adv_cz, front, light_ink, light_ink, mn, mx)
            add_text(f"{P}_KL_{kname}", lid + "  " + kval, (kx, front - 0.006, adv_cz - 0.045),
                     size=0.0054)


def main():
    clean_scene()
    setup_render(fast=True)
    setup_light()

    build_plugin(origin=(-0.205, 0, 0.0), expanded=False, name_prefix="Closed")
    build_plugin(origin=(0.205, 0, -0.045), expanded=True, name_prefix="Open")

    add_text("LblClosed", "CERRADO", (-0.205, -0.02, -0.150), size=0.012, color=(0.9, 0.9, 0.88, 1))
    add_text("LblOpen", "EXPANDIDO", (0.205, -0.02, -0.235), size=0.012, color=(0.9, 0.9, 0.88, 1))

    # Cámara frontal ortográfica recta (como la foto del rack), sin deformación
    bpy.ops.object.camera_add(location=(0.0, -1.0, -0.068))
    cam = bpy.context.active_object
    cam.rotation_euler = (math.radians(90), 0, 0)
    cam.data.type = 'ORTHO'
    cam.data.ortho_scale = 0.82
    bpy.context.scene.camera = cam

    out = os.path.join(DESIGN_DIR, "renders", "preview.png")
    bpy.context.scene.render.filepath = out
    bpy.ops.render.render(write_still=True)
    print("RENDERED:", out)


if __name__ == "__main__":
    main()
