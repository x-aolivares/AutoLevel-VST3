import bpy

def clean_name(name):
    obj = bpy.data.objects.get(name)
    if obj:
        bpy.data.objects.remove(obj, do_unlink=True)

def _mat(name, color, metallic=0.0, roughness=0.4, alpha=1.0, transmission=0.0):
    mat = bpy.data.materials.get(name)
    if mat is None:
        mat = bpy.data.materials.new(name)
        mat.use_nodes = True
        bsdf = mat.node_tree.nodes.get("Principled BSDF")
        bsdf.inputs["Base Color"].default_value = color
        bsdf.inputs["Metallic"].default_value = metallic
        bsdf.inputs["Roughness"].default_value = roughness
        if transmission > 0:
            bsdf.inputs["Transmission Weight"].default_value = transmission
        if alpha < 1.0:
            mat.blend_method = 'BLEND'
            bsdf.inputs["Alpha"].default_value = alpha
    return mat

def build(name="VUMeter", location=(0,0,0), width=0.10, height=0.055, depth=0.01):
    clean_name(name)

    # frame
    bpy.ops.mesh.primitive_cube_add(size=1, location=location)
    frame = bpy.context.active_object
    frame.name = name
    frame.scale = (width, depth, height)
    frame.data.materials.append(_mat("MAT_VUFrame", (0.18,0.18,0.17,1), metallic=0.5, roughness=0.35))

    # inner recess
    inner_name = name + "_Inner"
    clean_name(inner_name)
    bpy.ops.mesh.primitive_cube_add(size=1, location=(location[0], location[1]+depth*0.2, location[2]))
    inner = bpy.context.active_object
    inner.name = inner_name
    inner.scale = (width*0.92, depth*0.8, height*0.86)
    bool_mod = frame.modifiers.new("InnerCut", 'BOOLEAN')
    bool_mod.operation = 'DIFFERENCE'
    bool_mod.object = inner
    bpy.context.view_layer.objects.active = frame
    bpy.ops.object.modifier_apply(modifier="InnerCut")
    bpy.data.objects.remove(inner, do_unlink=True)

    # face
    face_name = name + "_Face"
    clean_name(face_name)
    bpy.ops.mesh.primitive_cube_add(size=1, location=(location[0], location[1]+depth*0.15, location[2]))
    face = bpy.context.active_object
    face.name = face_name
    face.scale = (width*0.88, depth*0.1, height*0.82)
    face.data.materials.append(_mat("MAT_VUFace", (0.95,0.84,0.55,1), metallic=0.0, roughness=0.7))

    # glass
    glass_name = name + "_Glass"
    clean_name(glass_name)
    bpy.ops.mesh.primitive_cube_add(size=1, location=(location[0], location[1]-depth*0.35, location[2]))
    glass = bpy.context.active_object
    glass.name = glass_name
    glass.scale = (width*0.92, depth*0.05, height*0.86)
    glass.data.materials.append(_mat("MAT_VUGlass", (0.9,0.95,1.0,1), metallic=0.0, roughness=0.05, transmission=0.9))

    for obj in [face, glass]:
        obj.select_set(True)
    frame.select_set(True)
    bpy.context.view_layer.objects.active = frame
    bpy.ops.object.parent_set(type='OBJECT', keep_transform=True)
    return frame

if __name__ == "__main__":
    bpy.ops.object.select_all(action='SELECT')
    bpy.ops.object.delete(use_global=False)
    build(location=(0,0,0))
