"""제작소에서 직접 참조하는 원본 메시를 Blender용 glTF로 내보낸다. Unreal Python에서 실행한다."""
from pathlib import Path
import json
import struct
import unreal as u

out = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir())) / 'WorkshopModels'
out.mkdir(parents=True, exist_ok=True)
bp = u.load_asset('/Game/Gameplay/Farm/BP_FarmWeaponStall')
subsystem = u.get_engine_subsystem(u.SubobjectDataSubsystem)
sub = u.SubobjectDataBlueprintFunctionLibrary
parts = [sub.get_object_for_blueprint(sub.get_data(h), bp)
         for h in subsystem.k2_gather_subobject_data_for_blueprint(bp)]
source = next(obj for obj in parts if isinstance(obj, u.FarmWeaponShopTarget))
options = u.GLTFExportOptions()
options.set_editor_property('bake_material_inputs', u.GLTFMaterialBakeMode.SIMPLE)
index = {}
for recipe in source.get_editor_property('weapon_offers'):
    mesh = recipe.get_editor_property('held_mesh')
    name = mesh.get_name()
    path = out / (name + '.glb')
    status = u.GLTFExporter.export_to_gltf(mesh, str(path), options, set())
    assert path.is_file() and path.stat().st_size > 1000, (mesh, status)
    raw = path.read_bytes()
    doc = json.loads(raw[20:20 + struct.unpack_from('<I', raw, 12)[0]])
    assert doc.get('images'), '원본 재질을 추출하려면 렌더러를 켜야 한다. ' + name
    icon = recipe.get_editor_property('icon')
    index[name] = dict(recipe=recipe.get_path_name(), source=mesh.get_path_name(),
                       icon=icon.get_name() if icon else 'T_Icon_' + name[3:],
                       title=str(recipe.get_editor_property('display_name')),
                       tower=isinstance(recipe, u.FarmTurretDefinition))
    u.log('ICON_SOURCE ' + name + ' ' + str(status))
assert len(index) == len(source.get_editor_property('weapon_offers'))
assert len({row['icon'] for row in index.values()}) == len(index)
(out/'index.json').write_text(json.dumps(index, indent=2, ensure_ascii=False), encoding='utf8')
u.log('GEAR_EXPORT_PASSED')
