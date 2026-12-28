"""Import both gate dragon meshes from the adjacent art delivery tree.

Export in centimetres with linear FBX vertex colours. FBX import flips V, so
author UV1 as (finish, 1 - AO). Negative UV2.x keys the bronze, scale
and mane coordinates in GateMasonry.ush. V is flipped for all three.
"""
from pathlib import Path

import unreal as u


origin = Path(__file__).resolve().parents[3] / "ArtDelivery/Scenes/Reality/Art/Models"
art = "/Game/SunForgeVR/Scenes/Reality/Art"
names = ("SM_GateDragon", "SM_GateDragon_Far")


def import_task(name):
    source = origin / f"{name}.fbx"
    if not source.is_file():
        raise FileNotFoundError(source)

    options = u.FbxImportUI()
    options.automated_import_should_detect_type = False
    options.mesh_type_to_import = u.FBXImportType.FBXIT_STATIC_MESH
    options.import_mesh = True
    options.import_as_skeletal = False
    options.import_materials = False
    options.import_textures = False
    options.import_animations = False
    data = options.static_mesh_import_data
    data.combine_meshes = True
    data.convert_scene = True
    data.convert_scene_unit = True
    data.force_front_x_axis = False
    data.import_rotation = u.Rotator()
    data.import_translation = u.Vector(0, 0, 0)
    data.import_uniform_scale = 1.0
    data.transform_vertex_to_absolute = True
    data.bake_pivot_in_vertex = False
    data.normal_import_method = u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS_AND_TANGENTS
    data.vertex_color_import_option = u.VertexColorImportOption.REPLACE
    data.generate_lightmap_u_vs = False
    data.auto_generate_collision = False
    data.build_nanite = False

    task = u.AssetImportTask()
    task.filename = str(source)
    task.destination_path = f"{art}/Meshes"
    task.destination_name = name
    # Select the FBX factory explicitly so Interchange cannot bypass FbxImportUI.
    task.factory = u.FbxFactory()
    task.options = options
    task.automated = True
    task.replace_existing = True
    task.replace_existing_settings = True
    task.save = False
    return task


def checked_mesh(task):
    mesh, = task.get_objects()
    path = f"{task.destination_path}/{task.destination_name}"
    if not isinstance(mesh, u.StaticMesh) or mesh.get_path_name() != f"{path}.{task.destination_name}":
        raise RuntimeError(f"Expected one static mesh at {path}, got {mesh}")

    # During atomic FBX reimport UE can restore the template's automatic
    # lightmap channel. Verify the original layers before rebuilding so a
    # generated channel can never be mistaken for the engraving coordinates.
    editor = u.get_default_object(u.StaticMeshEditorSubsystem)
    if editor.get_num_uv_channels(mesh, 0) != 3:
        raise RuntimeError(f"{path} needs three source UV layers")
    build = editor.get_lod_build_settings(mesh, 0)
    if build.generate_lightmap_u_vs or build.recompute_normals:
        build.generate_lightmap_u_vs = False
        build.recompute_normals = False
        editor.set_lod_build_settings(mesh, 0, build)

    triangles = mesh.get_num_triangles(0)
    channels = mesh.get_num_tex_coords(0)
    bounds = mesh.get_bounding_box()
    u.log(f"GATE_DRAGON {mesh.get_name()} triangles={triangles} vertices={mesh.get_num_vertices(0)} "
          f"UVs={channels} bounds_cm={bounds.min} .. {bounds.max}")
    if not triangles or channels != 3:
        raise RuntimeError(f"{path} needs triangles and exactly UV0, UV1 and UV2")
    if mesh.get_num_sections(0) != 1 or len(mesh.get_editor_property("static_materials")) != 1:
        raise RuntimeError(f"{path} needs one section and one material slot")
    build = editor.get_lod_build_settings(mesh, 0)
    if build.recompute_normals or build.generate_lightmap_u_vs or editor.get_nanite_settings(mesh).enabled:
        raise RuntimeError(f"{path} unexpected normal, lightmap or Nanite build settings")
    if not editor.has_vertex_colors(mesh):
        raise RuntimeError(f"{path} is missing the baked vertex colours")
    # Reimport may also fit a default hull, even with auto_generate_collision
    # disabled. Both generated castings are purely decorative.
    if editor.get_simple_collision_count(mesh) or editor.get_convex_collision_count(mesh):
        editor.remove_collisions(mesh)
    if editor.get_simple_collision_count(mesh) or editor.get_convex_collision_count(mesh):
        raise RuntimeError(f"{path} contains unexpected collision geometry")
    return mesh


material = u.load_asset(f"{art}/Materials/M_GateStone")
if not material:
    raise RuntimeError("Missing M_GateStone")
tasks = [import_task(name) for name in names]
u.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
meshes = [checked_mesh(task) for task in tasks]
assets = u.get_editor_subsystem(u.EditorAssetSubsystem)
for mesh in meshes:
    mesh.set_material(0, material)
    if not assets.save_loaded_asset(mesh, only_if_is_dirty=False):
        raise RuntimeError(f"Failed to save {mesh.get_path_name()}")
    u.log(f"GATE_DRAGON saved {mesh.get_path_name()}")
