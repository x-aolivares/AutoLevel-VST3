import bpy
import math

# Perilla construida con su eje en -Y (frente del panel, hacia la cámara).
# location = centro del cuerpo; el frente queda en location.y - depth/2.

def clean_name(name):
    obj = bpy.data.objects.get(name)
    if obj:
        bpy.data.objects.remove(obj, do_unlink=True)

def _mat(name, color, metallic=0.0, roughness=0.4):
    mat = bpy.data.materials.get(name)
    if mat is None:
        mat = bpy.data.materials.new(name)
        mat.use_nodes = True
        bsdf = mat.node_tree.nodes.get("Principled BSDF")
        bsdf.inputs["Base Color"].default_value = color
        bsdf.inputs["Metallic"].default_value = metallic
        bsdf.inputs["Roughness"].default_value = roughness
    return mat

def build(name="Knob", location=(0, 0, 0), radius=0.018, variant="A", angle_deg=0.0):
    clean_name(name)
    x, y, z = location
    depth = 0.012
    bpy.ops.mesh.primitive_cylinder_add(vertices=64, radius=radius, depth=depth, location=location)
    base = bpy.context.active_object
    base.name = name
    base.rotation_euler.x = math.radians(90)
    bpy.ops.object.modifier_add(type='BEVEL')
    base.modifiers["Bevel"].width = 0.001
    base.modifiers["Bevel"].segments = 3
    bpy.ops.object.modifier_apply(modifier="Bevel")

    if variant == "A":
        base_mat = _mat("MAT_KnobBakelite", (0.08, 0.07, 0.07, 1), metallic=0.05, roughness=0.35)
        cap_radius = radius * 0.62
        cap_mat = _mat("MAT_KnobAluminum", (0.82, 0.82, 0.80, 1), metallic=0.55, roughness=0.30)
        marker_color = (0.72, 0.12, 0.08, 1)
    elif variant == "B":
        base_mat = _mat("MAT_KnobAluminumSolid", (0.70, 0.70, 0.68, 1), metallic=1.0, roughness=0.22)
        cap_radius = radius * 0.85
        cap_mat = _mat("MAT_KnobAluminumDark", (0.35, 0.35, 0.34, 1), metallic=1.0, roughness=0.25)
        marker_color = (0.95, 0.95, 0.92, 1)
    else:
        base_mat = _mat("MAT_KnobBakeliteC", (0.10, 0.09, 0.09, 1), metallic=0.05, roughness=0.32)
        cap_radius = radius * 0.72
        cap_mat = _mat("MAT_KnobDome", (0.85, 0.85, 0.83, 1), metallic=0.55, roughness=0.25)
        marker_color = (0.95, 0.92, 0.85, 1)

    base.data.materials.append(base_mat)
    front_y = y - depth / 2.0

    # cap (frente, eje en Y)
    cap_name = name + "_Cap"
    clean_name(cap_name)
    bpy.ops.mesh.primitive_uv_sphere_add(
        segments=48, ring_count=24, radius=cap_radius,
        location=(x, front_y - 0.0005, z))
    cap = bpy.context.active_object
    cap.name = cap_name
    cap.scale = (1.0, 0.38, 1.0)
    cap.data.materials.append(cap_mat)
    cap_front_y = front_y - 0.0005 - cap_radius * 0.38

    # marker: línea en la cara frontal, del centro hacia arriba, rotada por angle_deg
    mark_name = name + "_Marker"
    clean_name(mark_name)
    a = math.radians(angle_deg)
    # dirección de la marca en el plano XZ (0 deg = arriba)
    dx, dz = math.sin(a), math.cos(a)
    mlen = cap_radius * 0.95
    bpy.ops.mesh.primitive_cube_add(
        size=1,
        location=(x + dx * cap_radius * 0.38, cap_front_y - 0.0004, z + dz * cap_radius * 0.38))
    marker = bpy.context.active_object
    marker.name = mark_name
    marker.scale = (0.0032, 0.0010, mlen)
    marker.rotation_euler.y = -a
    marker.data.materials.append(_mat("MAT_Marker_" + variant, marker_color, metallic=0.0, roughness=0.3))

    # estrias alrededor del borde, en el plano XZ
    if variant in ("A", "C"):
        for i in range(36):
            ang = (i / 36.0) * math.tau
            rname = f"{name}_Ridge_{i}"
            clean_name(rname)
            rx = x + math.cos(ang) * (radius - 0.0002)
            rz = z + math.sin(ang) * (radius - 0.0002)
            bpy.ops.mesh.primitive_cube_add(size=1, location=(rx, y, rz))
            r = bpy.context.active_object
            r.name = rname
            # largo en Y (profundidad), fino en tangencial
            r.scale = (0.0026, 0.006, 0.0018)
            r.rotation_euler.y = -ang
            r.data.materials.append(base_mat)

    hub_name = name + "_Hub"
    clean_name(hub_name)
    bpy.ops.mesh.primitive_cylinder_add(vertices=32, radius=cap_radius*0.20, depth=0.002,
                                        location=(x, cap_front_y - 0.0006, z))
    hub = bpy.context.active_object
    hub.name = hub_name
    hub.rotation_euler.x = math.radians(90)
    hub.data.materials.append(_mat("MAT_KnobHub", (0.06,0.06,0.06,1), metallic=0.3, roughness=0.4))

    for obj in bpy.data.objects:
        if obj.name.startswith(name + "_"):
            obj.select_set(True)
        else:
            obj.select_set(False)
    base.select_set(True)
    bpy.context.view_layer.objects.active = base
    bpy.ops.object.parent_set(type='OBJECT', keep_transform=True)
    return base

if __name__ == "__main__":
    bpy.ops.object.select_all(action='SELECT')
    bpy.ops.object.delete(use_global=False)
    build(name="KnobA", location=(-0.06, 0, 0), variant="A")
    build(name="KnobB", location=(0, 0, 0), variant="B")
    build(name="KnobC", location=(0.06, 0, 0), variant="C")
