import bpy
import math

# Interruptor basculante frontal: placa rectangular, ranura vertical y
# palanca con punta desplazada arriba (on) o abajo (off) para leerse de frente.
# location = centro de la placa sobre el panel.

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

def build(name="Switch", location=(0, 0, 0), on=False):
    clean_name(name)
    x, y, z = location

    # placa
    bpy.ops.mesh.primitive_cube_add(size=1, location=(x, y - 0.001, z))
    base = bpy.context.active_object
    base.name = name
    base.scale = (0.017, 0.004, 0.029)
    bpy.ops.object.modifier_add(type='BEVEL')
    base.modifiers["Bevel"].width = 0.0015
    base.modifiers["Bevel"].segments = 2
    bpy.ops.object.modifier_apply(modifier="Bevel")
    base.data.materials.append(_mat("MAT_SwitchBase", (0.14, 0.14, 0.14, 1), metallic=0.4, roughness=0.35))
    front_y = y - 0.003

    # ranura vertical oscura
    groove_name = name + "_Groove"
    clean_name(groove_name)
    bpy.ops.mesh.primitive_cube_add(size=1, location=(x, front_y - 0.0006, z))
    groove = bpy.context.active_object
    groove.name = groove_name
    groove.scale = (0.0042, 0.0012, 0.019)
    groove.data.materials.append(_mat("MAT_SwitchGroove", (0.03, 0.03, 0.03, 1), metallic=0.1, roughness=0.6))

    # palanca inclinada
    lever_name = name + "_Lever"
    clean_name(lever_name)
    offset = 0.0062 if on else -0.0062
    tilt = -0.42 if on else 0.42
    bpy.ops.mesh.primitive_cylinder_add(
        vertices=32, radius=0.0024, depth=0.012,
        location=(x, front_y - 0.0035, z + offset * 0.55))
    lever = bpy.context.active_object
    lever.name = lever_name
    lever.rotation_euler.x = math.radians(90) + tilt
    lever.data.materials.append(_mat("MAT_SwitchLever", (0.80, 0.80, 0.78, 1), metallic=0.6, roughness=0.28))

    # punta
    tip_name = name + "_Tip"
    clean_name(tip_name)
    bpy.ops.mesh.primitive_uv_sphere_add(
        radius=0.0036,
        location=(x, front_y - 0.0085, z + offset))
    tip = bpy.context.active_object
    tip.name = tip_name
    tip.data.materials.append(_mat("MAT_SwitchTip", (0.75, 0.75, 0.73, 1), metallic=0.6, roughness=0.25))

    for obj in [groove, lever, tip]:
        obj.select_set(True)
    base.select_set(True)
    bpy.context.view_layer.objects.active = base
    bpy.ops.object.parent_set(type='OBJECT', keep_transform=True)
    return base

if __name__ == "__main__":
    bpy.ops.object.select_all(action='SELECT')
    bpy.ops.object.delete(use_global=False)
    build(name="SwitchOff", location=(-0.02, 0, 0), on=False)
    build(name="SwitchOn", location=(0.02, 0, 0), on=True)
