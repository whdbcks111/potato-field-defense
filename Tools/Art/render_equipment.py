"""Blender에서 실제 제작소 장비를 투명 배경의 정사각형 아이콘으로 렌더링한다."""
import json
import sys
from math import radians
from pathlib import Path

import bpy
from mathutils import Quaternion, Vector

args = sys.argv[sys.argv.index('--')+1:]
source, target = map(Path, args[:2])
names = set(args[2].split(',')) if len(args) > 2 and args[2] else None
catalog = json.loads((source / 'index.json').read_text(encoding='utf-8'))
target.mkdir(parents=True, exist_ok=True)

# 모델의 앞면에서 카메라를 바라보는 방향과 화면 안의 기울기
views = {
    'HearthTwig': ((1, -.18, .11), 15),
    'HearthSpud': ((.19, -1, .17), 6),
    'HearthMasher': ((.22, -1, .19), 14), 'HearthGratin': ((.15, -1, .23), 9),
    'HearthFries': ((.14, -1, .16), 12), 'HearthTater': ((.13, -1, .24), 11),
    'HearthSkewer': ((1, -.22, .11), 30), 'HearthTornado': ((1, -.11, .20), 34),
    'HearthClover': ((1, -.20, .19), 0), 'HearthDrum': ((1, -.12, .18), 0),
    'HearthLantern': ((1, -.12, .18), 0), 'HearthGourd': ((1, -.16, .12), 0),
    'HearthHoneycomb': ((1, -.14, .15), 13), 'HearthBlossom': ((1, -.16, .17), 12),
    'HearthLuna': ((1, -.14, .1), 11), 'HearthSol': ((1, -.18, .15), 14)
}


def studio():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    scene.render.engine = 'CYCLES'
    scene.cycles.samples = 12
    scene.cycles.max_bounces = 3
    scene.cycles.use_denoising = True
    scene.render.resolution_x = scene.render.resolution_y = 288
    scene.render.resolution_percentage = 100
    scene.render.film_transparent = True
    scene.render.image_settings.file_format = 'PNG'
    scene.render.image_settings.color_mode = 'RGBA'
    scene.view_settings.view_transform = 'Khronos PBR Neutral'
    scene.view_settings.exposure = -.20
    world = bpy.data.worlds.new('Softbox')
    if not world.node_tree:
        world.use_nodes = True
    world.node_tree.nodes['Background'].inputs[0].default_value = (.43,.52,.68,1.)
    world.node_tree.nodes['Background'].inputs[1].default_value = .62
    scene.world = world
    return scene


def render(name, item):
    scene = studio()
    bpy.ops.import_scene.gltf(filepath=str(source / (name+'.glb')))
    objects = [x for x in scene.objects if x.type == 'MESH' and x.data.materials and not x.hide_render]
    assert objects and len(bpy.data.images), name
    vertices = [obj.matrix_world @ v.co for obj in objects for v in obj.data.vertices]
    direction, roll = views.get(name.removeprefix('SM_'), ((1.,-.38,.4),0.))
    bpy.ops.object.camera_add()
    cam = scene.camera = bpy.context.object
    cam.data.type = 'ORTHO'
    cam.rotation_mode = 'QUATERNION'
    rot = (-Vector(direction)).to_track_quat('-Z','Y') @ Quaternion((0,0,1), radians(roll))
    cam.rotation_quaternion = rot
    pts = [rot.inverted() @ p for p in vertices]
    lo = Vector([min(p[i] for p in pts) for i in range(3)])
    hi = Vector([max(p[i] for p in pts) for i in range(3)])
    center = rot @ ((lo+hi)*.5)
    span = max((hi-lo).x, (hi-lo).y)
    cam.data.ortho_scale = span*1.095
    cam.location = center + rot @ Vector((0,0,4*span))
    for pos, energy, tint, size in [
            ((-1.85,2.4,2.5),208,(1,.86,.65),2.2),
            ((2.4,.4,2.2),72,(.72,.89,1),2.1),
            ((1.1,1.7,-1.9),155,(1,.89,.64),1.46)]:
        bpy.ops.object.light_add(type='AREA')
        lamp = bpy.context.object
        lamp.location = center + rot @ (Vector(pos)*span)
        lamp.rotation_euler = (center-lamp.location).to_track_quat('-Z','Y').to_euler()
        lamp.data.energy = energy * span**2
        lamp.data.shape = 'DISK'
        lamp.data.size = size * span
        lamp.data.color = tint
    scene.render.filepath = str(target / (item.get('icon', 'T_Icon_' + name[3:]) + '.png'))
    bpy.ops.render.render(write_still=True)
    print('EQUIPMENT_RENDER', name, item['source'], flush=True)


for key, value in catalog.items():
    if not names or key[3:] in names:
        render(key, value)
print('RENDER_PASSED')
