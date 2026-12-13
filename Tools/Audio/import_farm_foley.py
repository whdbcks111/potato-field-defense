"""생성한 효과음만 같은 SoundWave 경로에 다시 가져온다. 배경음과 단계 알림은 유지한다."""
from pathlib import Path
import json
import wave
import unreal as ue

directory = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_saved_dir())) / "Audio/Foley"
folder = "/Game/Audio/Harvest"
assets = ue.get_editor_subsystem(ue.EditorAssetSubsystem)
tools = ue.AssetToolsHelpers.get_asset_tools()
bank = ue.load_asset(folder + "/DA_FarmSounds")
clips = dict(bank.get_editor_property("clips"))
variations = dict(bank.get_editor_property("variations"))
groups = {"Dig": "BCD", "Step": "BCD", "Harvest": "B", "Hurt": "BC",
          "Burst": "B", "Impact": "B", "Sling": "BC"}
extra = {key + letter for key, letters in groups.items() for letter in letters}
keep = {"Orchard", "Dash", "Royal", "Roots", "Victory", "Start", "Ready", "Wave", "Boss", "Gifts", "Lost", "Fanfare"}
keys = set(json.loads((directory / "effects.json").read_text(encoding="utf8")))
assert not keys & keep and extra <= keys and "Rustle" in keys
assert keys - extra - {"Rustle"} <= {str(k) for k in clips}
files = {k: directory / ("S_" + k + ".wav") for k in keys}
durations = {}
for key, path in files.items():
    with wave.open(str(path), "rb") as data:
        assert (data.getframerate(), data.getnchannels(), data.getsampwidth()) == (32000, 1, 2), key
        durations[key] = data.getnframes() / data.getframerate()

sounds = {}
for key in sorted(keys):
    path = files[key]
    task = ue.AssetImportTask()
    task.set_editor_properties(dict(filename=str(path), destination_path=folder, destination_name=path.stem,
                                    automated=True, save=False, replace_existing=True,
                                    replace_existing_settings=False, factory=ue.SoundFactory()))
    tools.import_asset_tasks([task])
    sound, = task.get_objects()
    duration = sound.get_editor_property("duration")
    assert sound.get_name() == path.stem and abs(duration - durations[key]) < .001, (key, duration, durations[key])
    sound.set_editor_property("looping", False)
    assert assets.save_loaded_asset(sound, only_if_is_dirty=False), key
    sounds[key] = sound
    if key not in extra:
        clips[ue.Name(key)] = sound

for key, letters in groups.items():
    variants = ue.FarmSoundVariations()
    variants.set_editor_property("alternates", [sounds[key + letter] for letter in letters])
    variations[ue.Name(key)] = variants

bank.set_editor_property("clips", clips)
bank.set_editor_property("variations", variations)
assert assets.save_loaded_asset(bank, only_if_is_dirty=False)
ue.log(f"FOLEY_IMPORT_PASSED clips={len(clips)} alternates={len(extra)} imported={len(sounds)}")
