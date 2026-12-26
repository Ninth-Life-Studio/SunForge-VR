"""Build an isolated studio-lit inspection map. Never replace a designer's saved map."""
import unreal as u

root = "/Game/SunForgeVR/Scenes/Reality"
target = root + "/Maps/L_GatePreview"
assets = u.get_editor_subsystem(u.EditorAssetSubsystem)
actors = u.get_editor_subsystem(u.EditorActorSubsystem)
levels = u.get_editor_subsystem(u.LevelEditorSubsystem)
gate_class = u.EditorAssetLibrary.load_blueprint_class(root+"/Art/BP_Reality_Gate_01")
cube = u.load_asset("/Engine/MapTemplates/Sky/DaylightAmbientCubemap")
mode = u.load_class(None, "/Script/SunForgeVR.SunForgeGatePreviewMode")
assert gate_class and cube and mode
if not assets.does_asset_exist(target):
    world = u.EditorLoadingAndSavingUtils.new_blank_map(False)
    assert world
    ws = world.get_world_settings()
    ws.set_editor_property("default_game_mode",mode)
    def spawn(cls, loc, rot, label):
        obj = actors.spawn_actor_from_class(cls,u.Vector(*loc),rot)
        assert obj
        obj.set_actor_label(label)
        return obj
    spawn(u.PlayerStart,(0,0,172),u.Rotator(),"Gate preview origin")
    gate = spawn(gate_class,(265,0,0),u.Rotator(yaw=90),"Bronze gate")
    gate.set_editor_property("tags",[u.Name("SunForgeGate")])
    sun = spawn(u.DirectionalLight,(50,-110,300),u.Rotator(pitch=-28,yaw=22),"Gate key")
    key = sun.get_component_by_class(u.DirectionalLightComponent)
    key.set_mobility(u.ComponentMobility.MOVABLE)
    key.set_cast_shadows(False)
    key.set_intensity(4.2)
    key.set_light_color(u.LinearColor(1,.82,.60,1))
    ambient = spawn(u.SkyLight,(0,0,220),u.Rotator(),"Studio fill")
    sky = ambient.get_component_by_class(u.SkyLightComponent)
    sky.set_mobility(u.ComponentMobility.MOVABLE)
    sky.set_editor_property("source_type",u.SkyLightSourceType.SLS_SPECIFIED_CUBEMAP)
    sky.set_editor_property("cubemap",cube)
    sky.set_editor_property("cubemap_resolution",64)
    sky.set_editor_property("lower_hemisphere_is_black",False)
    sky.set_editor_property("real_time_capture",False)
    sky.set_intensity(.72)
    sky.set_cast_shadows(False)
    assert u.EditorLoadingAndSavingUtils.save_map(world,target)
assert levels.load_level(target)
all_actors = actors.get_all_level_actors()
gate, = [a for a in all_actors if a.actor_has_tag("SunForgeGate")]
assert len(gate.get_components_by_class(u.StaticMeshComponent)) == 3
assert gate.get_world().get_world_settings().get_editor_property("default_game_mode") == mode
assert len([a for a in all_actors if isinstance(a,u.PlayerStart)]) == 1
assert len([a for a in all_actors if isinstance(a,u.DirectionalLight)]) == 1
sky, = [a.get_component_by_class(u.SkyLightComponent) for a in all_actors if isinstance(a,u.SkyLight)]
assert sky.get_editor_property("cubemap") == cube
u.log("SF_GATE_LEVEL verified " + target)

