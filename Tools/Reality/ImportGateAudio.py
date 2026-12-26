"""Import the mono gate one-shots from the adjacent art delivery tree."""
from pathlib import Path
import wave
import unreal as u

origin = Path(__file__).resolve().parents[3] / "ArtDelivery/Scenes/Reality/Audio"
dest = "/Game/SunForgeVR/Scenes/Reality/Audio"
sounds = {"SW_GateApproach": 4.0, "SW_GateKnock": 2.5, "SW_GateOpen": 6.0,
          "SW_GateVisitor": 4.5, "SW_GateMusic": 19.0, "SW_GateGuide": 19.0, "SW_GateRumble": 7.3}
assets = u.get_editor_subsystem(u.EditorAssetSubsystem)
tasks = []
for name, duration in sounds.items():
    source = origin / f"{name}.wav"
    with wave.open(str(source)) as f:
        assert (f.getnchannels(), f.getsampwidth(), f.getframerate()) == (1, 2, 48000), source
        assert f.getnframes() == int(duration * 48000), source
    if not assets.does_asset_exist(f"{dest}/{name}"):
        task = u.AssetImportTask()
        task.filename = str(source)
        task.destination_path = dest
        task.automated = True
        task.factory = u.SoundFactory()
        task.factory.set_editor_property("auto_create_cue", False)
        task.save = False
        tasks.append(task)

if tasks:
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
    for task in tasks:
        sound, = task.get_objects()
        assert isinstance(sound, u.SoundWave)
        sound.set_editor_property("looping", False)
        sound.set_editor_property("loading_behavior", u.SoundWaveLoadingBehavior.FORCE_INLINE)
        assert assets.save_loaded_asset(sound, only_if_is_dirty=False)

for name, duration in sounds.items():
    sound = u.load_asset(f"{dest}/{name}")
    assert isinstance(sound, u.SoundWave)
    assert not sound.get_editor_property("looping")
    assert sound.get_editor_property("loading_behavior") == u.SoundWaveLoadingBehavior.FORCE_INLINE
    assert abs(sound.get_editor_property("duration") - duration) < .001
    u.log(f"GATE_AUDIO verified {name} {duration}s")
