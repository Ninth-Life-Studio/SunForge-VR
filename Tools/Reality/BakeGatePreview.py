"""Migrate the original studio map once. Re-running only checks an authored level."""
import math
import unreal as u

root = "/Game/SunForgeVR/Scenes/Reality"
target = root + "/Maps/L_GatePreview"
art = root + "/Art"
materials = art + "/Materials"
assets = u.get_editor_subsystem(u.EditorAssetSubsystem)
actors = u.get_editor_subsystem(u.EditorActorSubsystem)
levels = u.get_editor_subsystem(u.LevelEditorSubsystem)
mode = u.load_class(None, "/Script/SunForgeVR.SunForgeGatePreviewMode")
marker = "GateSceneAuthored"
eye = (-77, -12, 137)
bronze, path, columns, sky, rig = ("01 青铜门", "02 云阶", "03 盘龙柱", "04 天空与云海", "05 灯光与起点")
assert mode


def spawn(cls, loc=(0, 0, 0), yaw=0, pitch=0):
    obj = actors.spawn_actor_from_class(cls, u.Vector(*loc), u.Rotator(pitch=pitch, yaw=yaw))
    assert obj, f"Cannot spawn {cls}"
    return obj


def identify(obj, label, folder, *tags):
    obj.set_actor_label(label)
    obj.set_folder_path(folder)
    existing = list(obj.get_editor_property("tags"))
    obj.set_editor_property("tags", existing + [u.Name(t) for t in tags if not obj.actor_has_tag(t)])
    return obj


def new_studio():
    world = u.EditorLoadingAndSavingUtils.new_blank_map(False)
    world.get_world_settings().set_editor_property("default_game_mode", mode)
    gate_class = u.EditorAssetLibrary.load_blueprint_class(art + "/BP_Reality_Gate_01")
    spawn(u.PlayerStart, eye)
    gate = spawn(gate_class, yaw=90)
    gate.set_editor_property("tags", [u.Name("SunForgeGate")])
    sun = spawn(u.DirectionalLight, (50, -110, 300), yaw=22, pitch=-28)
    key = sun.get_component_by_class(u.DirectionalLightComponent)
    key.set_mobility(u.ComponentMobility.MOVABLE)
    key.set_cast_shadows(False)
    key.set_intensity(4.2)
    key.set_light_color(u.LinearColor(1, .82, .60, 1))
    fill = spawn(u.SkyLight, (0, 0, 220)).get_component_by_class(u.SkyLightComponent)
    fill.set_mobility(u.ComponentMobility.MOVABLE)
    fill.set_editor_property("source_type", u.SkyLightSourceType.SLS_SPECIFIED_CUBEMAP)
    fill.set_editor_property("cubemap", u.load_asset("/Engine/MapTemplates/Sky/DaylightAmbientCubemap"))
    fill.set_editor_property("cubemap_resolution", 64)
    fill.set_editor_property("lower_hemisphere_is_black", False)
    fill.set_editor_property("real_time_capture", False)
    fill.set_intensity(.72)
    fill.set_cast_shadows(False)


def look(suffix):
    """A still of the playable sunrise. Never edit the master or reset an artist's instance."""
    name = "MI_GateLook_" + suffix
    if assets.does_asset_exist(materials + "/" + name):
        return u.load_asset(materials + "/" + name)
    parent = u.load_asset(materials + "/M_Gate" + suffix)
    assert parent, suffix
    mi = u.AssetToolsHelpers.get_asset_tools().create_asset(
        name, materials, u.MaterialInstanceConstant, u.MaterialInstanceConstantFactoryNew())
    assert mi
    edit = u.MaterialEditingLibrary
    edit.set_material_instance_parent(mi, parent)
    values = {"Dawn": (.94, 0, 18, 1), "PortalCentre": (-6.5, 0, 172, 1)}
    if suffix not in ("Frame", "Response"):
        values["Passage"] = (1, 0, 18, 1)
    for key, rgba in values.items():
        assert edit.set_material_instance_vector_parameter_value(mi, key, u.LinearColor(*rgba))
    assert assets.save_loaded_asset(mi, only_if_is_dirty=False)
    return mi


def configure(component, material):
    component.set_mobility(u.ComponentMobility.MOVABLE)
    component.set_collision_profile_name("NoCollision")
    component.set_editor_property("generate_overlap_events", False)
    component.set_editor_property("cast_shadow", False)
    component.set_material(0, material)


def place(part, label, folder, material, loc=(0, 0, 0), yaw=0, mesh_name=None):
    mesh = u.load_asset(art + "/Meshes/SM_Gate" + (mesh_name or part))
    assert mesh, part
    obj = identify(spawn(u.StaticMeshActor, loc, yaw), label, folder, "Gate" + part)
    component = obj.get_component_by_class(u.StaticMeshComponent)
    component.set_mobility(u.ComponentMobility.MOVABLE)
    component.set_static_mesh(mesh)
    configure(component, material)
    if part == "Cloud":
        component.set_editor_property("translucency_sort_priority", 1)
    return obj


def parts(gate):
    meshes = {c.get_name(): c for c in gate.get_components_by_class(u.StaticMeshComponent)}
    assert meshes["GateRing"].get_attach_parent() == meshes["GateLeft"]
    return meshes


def open_gate(gate):
    gate.set_actor_location_and_rotation(u.Vector(0, 0, 0), u.Rotator(yaw=90), False, True)
    identify(gate, "青铜门 Gate", bronze, marker)
    # Same pivot as GatePassage::Hinge. Keep the ring parented to the left leaf.
    for key, side in (("GateLeft", -1), ("GateRight", 1)):
        angle = 86 * side
        theta = math.radians(angle)
        x, y = 118.8 * side, 6.5
        offset = u.Vector(x * (1 - math.cos(theta)) + y * math.sin(theta),
                          y * (1 - math.cos(theta)) - x * math.sin(theta), 0)
        parts(gate)[key].set_relative_location_and_rotation(offset, u.Rotator(yaw=angle), False, True)
    # A Blueprint construction rerun can discard a transient SetMaterial.
    # Record actual instance overrides and reacquire the components on every edit.
    response = look("Response")
    gate.modify()
    for key in ("GateLeft", "GateRight", "GateRing"):
        component = parts(gate)[key]
        component.modify()
        component.set_editor_property("override_materials", [response])


def build(gate, scene):
    start, = [a for a in scene if isinstance(a, u.PlayerStart)]
    sun, = [a for a in scene if isinstance(a, u.DirectionalLight)]
    fill, = [a for a in scene if isinstance(a, u.SkyLight)]
    assert gate.get_world().get_world_settings().get_editor_property("default_game_mode") == mode
    assert u.SunForgeGateBake.bake_meshes()
    identify(start, "玩家起点 PlayerStart", rig)
    start.set_actor_location_and_rotation(u.Vector(*eye), u.Rotator(), False, True)
    identify(sun, "主光 Key", rig)
    identify(fill, "环境光 Fill", rig)
    open_gate(gate)
    stone = look("Stone")
    place("Frame", "门框 Frame", bronze, look("Frame"))
    place("Steps", "石阶 Steps", path, stone)
    place("Landing", "门前石台 Landing", path, stone)
    place("Terrace", "殿前庭 Terrace", path, stone)
    place("Sky", "天宫远景 Sky", sky, look("Dawn"), eye)
    place("Cloud", "云海 Cloud", sky, look("Cloud"))
    marble = look("DragonColumn")
    snap = u.AttachmentRule.SNAP_TO_TARGET
    for s, side, cn in ((-1, "L", "左"), (1, "R", "右")):
        for x, y, z, row, depth, lod in ((378, 224, 25, "Near", "近", ""),
                                         (818, 295, 60, "Far", "远", "_Far")):
            suffix = row + "_" + side
            yaw = math.degrees(math.atan2(-s * (x + 70), abs(s * y + 12)))
            column = place("Column", cn + depth + "柱 Column_" + suffix, columns, marble,
                           (x, y * s, z), yaw, "DragonColumn" + lod)
            column.set_actor_scale3d(u.Vector(1, -s, 1))
            base = place("Plinth", cn + depth + "柱脚 Plinth_" + suffix, columns, stone)
            base.attach_to_actor(column, u.Name("None"), snap, snap, snap, False)
    assert u.SunForgeGateBake.set_opening_view(gate.get_world())


def verify():
    scene = actors.get_all_level_actors()
    gate, = [a for a in scene if a.actor_has_tag("SunForgeGate")]
    assert gate.actor_has_tag(marker)
    assert gate.get_world().get_world_settings().get_editor_property("default_game_mode") == mode
    meshes = parts(gate)
    for key in ("GateLeft", "GateRight", "GateRing"):
        material = meshes[key].get_material(0)
        parameters = u.MaterialEditingLibrary.get_vector_parameter_names(material)
        assert "Response" in map(str, parameters), f"{key} is missing its knock response material"
        yaw = meshes[key].get_editor_property("relative_rotation").yaw
        u.log(f"SF_GATE_LEVEL {key} yaw={yaw} material={material.get_name()}")
    for kind in ("Frame", "Steps", "Landing", "Terrace", "Column", "Plinth", "Sky", "Cloud"):
        matches = [a for a in scene if a.actor_has_tag("Gate" + kind)]
        assert matches, f"Missing Gate{kind}"
        for actor in matches:
            component = actor.get_component_by_class(u.StaticMeshComponent)
            assert component and component.get_editor_property("static_mesh") and component.get_material(0)
            if kind == "Plinth":
                assert actor.get_attach_parent_actor().actor_has_tag("GateColumn")
        u.log(f"SF_GATE_LEVEL {kind} count={len(matches)}")
    u.log("SF_GATE_LEVEL verified " + target)


if assets.does_asset_exist(target):
    assert levels.load_level(target)
else:
    new_studio()
scene = actors.get_all_level_actors()
gate, = [a for a in scene if a.actor_has_tag("SunForgeGate")]
if not gate.actor_has_tag(marker):
    # Never silently populate a partially edited map or duplicate its actors.
    assert not any(a.actor_has_tag("GateFrame") or a.actor_has_tag("GateColumn") for a in scene)
    build(gate, scene)
    verify()
    assert u.EditorLoadingAndSavingUtils.save_map(gate.get_world(), target)
    assert levels.load_level(target)
verify()
