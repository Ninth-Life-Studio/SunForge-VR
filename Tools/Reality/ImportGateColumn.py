"""Run with UE 5.9 Python after exporting GateColumn_Tripo_01 in Blender."""
from pathlib import Path
import runpy
import unreal as u

base = Path(__file__).resolve().parents[3] / "ArtDelivery/Scenes/Reality/Art"
art = "/Game/SunForgeVR/Scenes/Reality/Art"
asset_tools = u.AssetToolsHelpers.get_asset_tools()
assets = u.get_editor_subsystem(u.EditorAssetSubsystem)
editor = u.get_default_object(u.StaticMeshEditorSubsystem)
tc = u.TextureCompressionSettings


def task(file, folder):
    if not file.is_file():
        raise FileNotFoundError(file)
    t = u.AssetImportTask()
    t.filename = str(file)
    t.destination_path = art + "/" + folder
    t.destination_name = file.stem
    t.automated = True
    t.replace_existing = True
    t.replace_existing_settings = True
    t.save = False
    return t


def perform(t):
    asset_tools.import_asset_tasks([t])
    obj, = t.get_objects()
    if obj.get_path_name() != f"{t.destination_path}/{t.destination_name}.{t.destination_name}":
        raise RuntimeError("Wrong asset path " + obj.get_path_name())
    return obj


def save(obj):
    if not assets.save_loaded_asset(obj, only_if_is_dirty=False):
        raise RuntimeError("Save failed " + obj.get_path_name())


def texture(suffix, compression):
    stem = "T_GateDragonColumn_" + suffix
    t = task(base / "Textures" / (stem + ".png"), "Textures")
    t.factory = u.TextureFactory()
    image = perform(t)
    if not isinstance(image, u.Texture2D):
        raise TypeError(stem)
    image.set_editor_property("compression_settings", compression)
    image.set_editor_property("srgb", suffix == "BaseColor")
    image.set_editor_property("never_stream", True)
    image.set_editor_property("mip_gen_settings", u.TextureMipGenSettings.TMGS_FROM_TEXTURE_GROUP)
    image.set_editor_property("max_texture_size", 2048)
    # glTF and Blender encode tangent-space Y in the opposite direction to UE.
    image.set_editor_property("flip_green_channel", suffix == "Normal")
    save(image)
    u.log(f"GATE_COLUMN texture={stem} compression={compression}")


def mesh(name, limit):
    t = task(base / "Models" / (name + ".fbx"), "Meshes")
    o = u.FbxImportUI()
    o.automated_import_should_detect_type = False
    o.mesh_type_to_import = u.FBXImportType.FBXIT_STATIC_MESH
    o.import_mesh = True
    o.import_as_skeletal = False
    o.import_materials = o.import_textures = o.import_animations = False
    data = o.static_mesh_import_data
    data.combine_meshes = data.convert_scene = data.convert_scene_unit = True
    data.force_front_x_axis = False
    data.transform_vertex_to_absolute = True
    data.import_uniform_scale = 1.0
    data.normal_import_method = u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS_AND_TANGENTS
    data.generate_lightmap_u_vs = False
    data.auto_generate_collision = False
    data.build_nanite = False
    t.options, t.factory = o, u.FbxFactory()
    model = perform(t)
    if not isinstance(model, u.StaticMesh) or editor.get_num_uv_channels(model, 0) != 1:
        raise ValueError(f"{name} requires one UV atlas")
    cfg = editor.get_lod_build_settings(model, 0)
    if cfg.generate_lightmap_u_vs or cfg.recompute_normals:
        cfg.generate_lightmap_u_vs = False
        cfg.recompute_normals = False
        editor.set_lod_build_settings(model, 0, cfg)
    if editor.get_simple_collision_count(model) or editor.get_convex_collision_count(model):
        editor.remove_collisions(model)
    tri = model.get_num_triangles(0)
    box = model.get_bounding_box()
    u.log(f"GATE_COLUMN mesh={name} triangles={tri} vertices={model.get_num_vertices(0)} "
          f"uv={model.get_num_tex_coords(0)} bounds={box.min} .. {box.max}")
    if not (0 < tri <= limit and abs(box.min.z)<1.1 and abs(box.max.z-363.)<2.):
        raise ValueError(f"Check units, origin or triangle count for {name}")
    if (model.get_num_tex_coords(0) != 1 or model.get_num_sections(0) != 1 or
            len(model.get_editor_property("static_materials")) != 1 or
            editor.get_nanite_settings(model).enabled or
            editor.get_simple_collision_count(model) or editor.get_convex_collision_count(model)):
        raise ValueError(f"Unexpected render or collision settings for {name}")
    return model


texture("BaseColor", tc.TC_DEFAULT)
texture("ORM", tc.TC_MASKS)
texture("Normal", tc.TC_NORMALMAP)
runpy.run_path(str(Path(__file__).with_name("BakeGateColumn.py")), run_name="__main__")
material = u.load_asset(art + "/Materials/M_GateDragonColumn")
if not material:
    raise RuntimeError("Missing column material")
sculpts = [mesh("SM_GateDragonColumn", 40000), mesh("SM_GateDragonColumn_Far", 12000)]
for sculpt in sculpts:
    sculpt.set_material(0, material)
    save(sculpt)
u.log("GATE_COLUMN imported both castings")
