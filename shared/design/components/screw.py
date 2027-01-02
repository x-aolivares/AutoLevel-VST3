import bpy
import math

# Tornillo con eje en -Y (frente del panel). La ranura queda en la cara frontal.

def clean_name(name):
    obj = bpy.data.objects.get(name)
    if obj:
        bpy.data.objects.remove(obj, do_unlink=True)

def build(name="Screw", location=(0, 0, 0), radius=0.004, height=0.0018, slot_angle_deg=35.0):
    clean_name(name)
    x, y, z = location
    bpy.ops.mesh.primitive_cylinder_add(vertices=32, radius=radius, depth=height, location=location)
    screw = bpy.context.active_object
    screw.name = name
    screw.rotation_euler.x = math.radians(90)

    bpy.ops.object.modifier_add(type='BEVEL')
    screw.modifiers["Bevel"].width = 0.0004
    screw.modifiers["Bevel"].segments = 2
    bpy.ops.object.modifier_apply(modifier="Bevel")

    # slot en la cara frontal (-Y), rotada en el plano XZ
    slot_name = name + "_Slot"
    clean_name(slot_name)
    front_y = y - height / 2.0
    bpy.ops.mesh.primitive_cube_add(
        size=1, location=(x, front_y - height * 0.2, z))
    slot = bpy.context.active_object
    slot.name = slot_name
    slot.scale = (radius * 1.35, height * 0.5, radius * 0.22)
    slot.rotation_euler.y = math.radians(slot_angle_deg)

    bool_mod = screw.modifiers.new("SlotCut", 'BOOLEAN')
    bool_mod.operation = 'DIFFERENCE'
    bool_mod.object = slot
    bpy.context.view_layer.objects.active = screw
    bpy.ops.object.modifier_apply(modifier="SlotCut")
    bpy.data.objects.remove(slot, do_unlink=True)

    mat = bpy.data.materials.get("MAT_Screw")
    if mat is None:
        mat = bpy.data.materials.new(name + "_Mat")
        mat.use_nodes = True
        bsdf = mat.node_tree.nodes.get("Principled BSDF")
        bsdf.inputs["Base Color"].default_value = (0.42, 0.42, 0.40, 1)
        bsdf.inputs["Metallic"].default_value = 1.0
        bsdf.inputs["Roughness"].default_value = 0.42
    if screw.data.materials:
        screw.data.materials[0] = mat
    else:
        screw.data.materials.append(mat)

    return screw

if __name__ == "__main__":
    bpy.ops.object.select_all(action='SELECT')
    bpy.ops.object.delete(use_global=False)
    build(location=(0, 0, 0))
