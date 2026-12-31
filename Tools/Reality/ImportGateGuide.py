"""Build the Reality guide's mono voice clips and unlit world-space subtitle material."""
from pathlib import Path
import wave
import unreal as u

folder = "/Game/SunForgeVR/Scenes/Reality"
source = Path(__file__).resolve().parents[3] / "ArtDelivery/Scenes/Reality/Audio/Guide"
assets = u.get_editor_subsystem(u.EditorAssetSubsystem)
tools = u.AssetToolsHelpers.get_asset_tools()
dest = folder + "/Audio/Guide"
for i in range(1, 8):
    name = f"SW_Guide{i:02d}"
    path = source / (name + ".wav")
    with wave.open(str(path)) as wav:
        assert (wav.getnchannels(), wav.getsampwidth(), wav.getframerate()) == (1, 2, 48000), path
        duration = wav.getnframes() / 48000
    task = u.AssetImportTask()
    task.filename = str(path)
    task.destination_path = dest
    task.automated = True
    task.replace_existing = True
    task.factory = u.SoundFactory()
    task.factory.set_editor_property("auto_create_cue", False)
    tools.import_asset_tasks([task])
    sound, = task.get_objects()
    assert isinstance(sound, u.SoundWave)
    sound.set_editor_property("looping", False)
    sound.set_editor_property("loading_behavior", u.SoundWaveLoadingBehavior.FORCE_INLINE)
    assert abs(sound.get_editor_property("duration") - duration) < .001
    assert assets.save_loaded_asset(sound, only_if_is_dirty=False)
    u.log(f"GUIDE IMPORT {name} {duration:.3f}s")

dest = folder + "/UI/Materials"
name = "M_GuideSand"
mat = assets.load_asset(dest + "/" + name) if assets.does_asset_exist(dest + "/" + name) else tools.create_asset(
    name, dest, u.Material, u.MaterialFactoryNew())
graph = u.MaterialEditingLibrary
graph.delete_all_material_expressions(mat)
mat.set_editor_property("shading_model", u.MaterialShadingModel.MSM_UNLIT)
mat.set_editor_property("blend_mode", u.BlendMode.BLEND_TRANSLUCENT)
mat.set_editor_property("two_sided", True)
mat.set_editor_property("disable_depth_test", True)
node = graph.create_material_expression(mat, u.MaterialExpressionTextureSampleParameter2D, -430, 0)
node.set_editor_property("parameter_name", "Sand")
node.set_editor_property("texture", u.load_asset("/Engine/EngineResources/WhiteSquareTexture"))
node.set_editor_property("sampler_type", u.MaterialSamplerType.SAMPLERTYPE_COLOR)
assert graph.connect_material_property(node, "RGB", u.MaterialProperty.MP_EMISSIVE_COLOR)
assert graph.connect_material_property(node, "A", u.MaterialProperty.MP_OPACITY)
assert assets.save_loaded_asset(mat, only_if_is_dirty=False)
u.log("GUIDE BUILD " + mat.get_path_name())