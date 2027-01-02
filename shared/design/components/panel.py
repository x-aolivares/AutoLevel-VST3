import bpy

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
        # slight wear via noise
        nodes = mat.node_tree.nodes
        links = mat.node_tree.links
        noise = nodes.new("ShaderNodeTexNoise")
        noise.inputs["Scale"].default_value = 80.0
        noise.inputs["Detail"].default_value = 8.0
        ramp = nodes.new("ShaderNodeValToRGB")
        ramp.color_ramp.elements[0].position = 0.45
        ramp.color_ramp.elements[1].position = 0.65
        links.new(noise.outputs["Fac"], ramp.inputs["Fac"])
        # mix roughness a bit
        rough = nodes.new("ShaderNodeMath")
        rough.operation = 'MULTIPLY_ADD'
        rough.inputs[1].default_value = 0.04
        rough.inputs[2].default_value = roughness
        links.new(ramp.outputs["Color"], rough.inputs[0])
        links.new(rough.outputs[0], bsdf.inputs["Roughness"])
        bump = nodes.new("ShaderNodeBump")
        bump.inputs["Strength"].default_value = 0.02
        bump.inputs["Distance"].default_value = 0.0004
        links.new(noise.outputs["Fac"], bump.inputs["Height"])
        links.new(bump.outputs["Normal"], bsdf.inputs["Normal"])
    return mat

def build(name="Panel", location=(0,0,0), width=0.30, height=0.18, depth=0.018, variant="A"):
    clean_name(name)

    if variant == "A":
        face_color = (0.60, 0.45, 0.26, 1.0)  # cream paint
        ear_color = (0.03, 0.03, 0.035, 1.0)
        metal = 0.1
        rough = 0.55
    elif variant == "B":
        face_color = (0.15, 0.16, 0.17, 1.0)  # gunmetal
        ear_color = (0.10, 0.10, 0.10, 1.0)
        metal = 0.7
        rough = 0.32
    else:
        face_color = (0.70, 0.70, 0.68, 1.0)  # aluminum
        ear_color = (0.18, 0.18, 0.18, 1.0)
        metal = 0.85
        rough = 0.25

    bpy.ops.mesh.primitive_cube_add(size=1, location=location)
    panel = bpy.context.active_object
    panel.name = name
    panel.scale = (width, depth, height)

    bpy.ops.object.modifier_add(type='BEVEL')
    panel.modifiers["Bevel"].width = 0.004
    panel.modifiers["Bevel"].segments = 3
    bpy.ops.object.modifier_apply(modifier="Bevel")

    panel.data.materials.append(_mat("MAT_Panel_"+variant, face_color, metallic=metal, roughness=rough))

    # ears
    ear_w = 0.012
    for side, sx in [("L", -width/2 + ear_w/2), ("R", width/2 - ear_w/2)]:
        ear_name = f"{name}_Ear_{side}"
        clean_name(ear_name)
        bpy.ops.mesh.primitive_cube_add(size=1, location=(location[0]+sx, location[1], location[2]))
        ear = bpy.context.active_object
        ear.name = ear_name
        ear.scale = (ear_w, depth+0.002, height)
        ear.data.materials.append(_mat("MAT_Ear_"+variant, ear_color, metallic=0.6, roughness=0.35))
        ear.select_set(True)
        panel.select_set(True)
        bpy.context.view_layer.objects.active = panel
        bpy.ops.object.parent_set(type='OBJECT', keep_transform=True)

    return panel

if __name__ == "__main__":
    bpy.ops.object.select_all(action='SELECT')
    bpy.ops.object.delete(use_global=False)
    build(name="PanelA", location=(-0.35,0,0), variant="A")
    build(name="PanelB", location=(0,0,0), variant="B")
    build(name="PanelC", location=(0.35,0,0), variant="C")
