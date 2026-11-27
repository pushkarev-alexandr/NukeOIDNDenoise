"""Generate the same small Cycles studio scene at 4 and 512 samples/pixel."""
from pathlib import Path

import bpy
from mathutils import Vector


out = Path(__file__).resolve().parent
scene = bpy.context.scene
bpy.ops.object.select_all(action="SELECT")
bpy.ops.object.delete()
scene.render.engine = "CYCLES"
scene.cycles.device = "CPU"
scene.cycles.use_adaptive_sampling = False
scene.cycles.use_denoising = False
scene.cycles.max_bounces = 5
scene.view_layers[0].cycles.denoising_store_passes = True
scene.render.resolution_x, scene.render.resolution_y = 320, 192
scene.render.resolution_percentage = 100
scene.render.image_settings.media_type = "MULTI_LAYER_IMAGE"
scene.render.image_settings.file_format = "OPEN_EXR_MULTILAYER"
scene.render.image_settings.color_depth = "32"
scene.world.color = (0.05, 0.05, 0.05)


def material(obj, color, metal, roughness):
    mat = bpy.data.materials.new(obj.name)
    mat.use_nodes = True
    shader = mat.node_tree.nodes.get("Principled BSDF")
    shader.inputs["Base Color"].default_value = (*color, 1)
    shader.inputs["Metallic"].default_value = metal
    shader.inputs["Roughness"].default_value = roughness
    obj.data.materials.append(mat)
    return mat, shader


bpy.ops.mesh.primitive_plane_add(size=200)
mat, shader = material(bpy.context.object, (0.4, 0.4, 0.4), 0, 0.4)
tree = mat.node_tree
tex = tree.nodes.new("ShaderNodeTexChecker")
tex.inputs["Color1"].default_value = (0.45, 0.40, 0.32, 1)
tex.inputs["Color2"].default_value = (0.16, 0.19, 0.21, 1)
tex.inputs["Scale"].default_value = 1.8
coord = tree.nodes.new("ShaderNodeTexCoord")
tree.links.new(coord.outputs["Object"], tex.inputs["Vector"])
tree.links.new(tex.outputs["Color"], shader.inputs["Base Color"])
for x, y, r, color, metal, rough in [
    (-1.55, 0.3, 0.9, (0.7, 0.12, 0.045), 0, 0.52),
    (0, 0.7, 1.05, (0.8, 0.75, 0.6), 0.92, 0.14),
    (1.35, -0.35, 0.65, (0.025, 0.27, 0.45), 0.16, 0.27),
]:
    bpy.ops.mesh.primitive_uv_sphere_add(segments=64, ring_count=32, radius=r, location=(x, y, r))
    bpy.ops.object.shade_smooth()
    material(bpy.context.object, color, metal, rough)


def aim(obj, target):
    obj.rotation_euler = (Vector(target) - obj.location).to_track_quat("-Z", "Y").to_euler()


for position, power, size in [((-3, -3, 5), 700, 2.8), ((2, 3, 4), 900, 1.5)]:
    bpy.ops.object.light_add(type="AREA", location=position)
    lamp = bpy.context.object
    lamp.data.energy, lamp.data.size = power, size
    aim(lamp, (0, 0, 0))
bpy.ops.object.camera_add(location=(3.2, -8.4, 3.5))
scene.camera = bpy.context.object
scene.camera.data.lens = 47
aim(scene.camera, (0, 0, 0.85))
for samples, seed in [(4, 5), (512, 17)]:
    scene.cycles.samples, scene.cycles.seed = samples, seed
    scene.render.filepath = str(out / f"cycles-{samples}spp.exr")
    bpy.ops.render.render(write_still=True)
