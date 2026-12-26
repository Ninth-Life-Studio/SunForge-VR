import unreal as u
folder = '/Game/SunForgeVR/Scenes/Reality/Art/Materials'
name = 'M_SpatialMeshEdges'
assets = u.EditorAssetLibrary
materials = u.MaterialEditingLibrary
mat = assets.load_asset(folder+'/'+name) if assets.does_asset_exist(folder+'/'+name) else u.AssetToolsHelpers.get_asset_tools().create_asset(name,folder,u.Material,u.MaterialFactoryNew())
if not mat:
    raise RuntimeError("material unavailable")
materials.delete_all_material_expressions(mat)
mat.set_editor_property('shading_model',u.MaterialShadingModel.MSM_UNLIT)
mat.set_editor_property('blend_mode',u.BlendMode.BLEND_MASKED)
mat.set_editor_property('two_sided',True)
mat.set_editor_property('use_alpha_to_coverage', False)
mat.set_editor_property('opacity_mask_clip_value',.34)
uv = materials.create_material_expression(mat,u.MaterialExpressionTextureCoordinate,-720,200)
wire = materials.create_material_expression(mat,u.MaterialExpressionCustom,-400,180)
wire.set_editor_property('description','PICO triangle edge in pixels')
arg=u.CustomInput()
arg.set_editor_property('input_name','Bary')
wire.set_editor_property('inputs',[arg])
wire.set_editor_property('output_type',u.CustomMaterialOutputType.CMOT_FLOAT1)
wire.set_editor_property('code',"""float3 b = float3(Bary.xy, 1.0 - Bary.x - Bary.y);
float3 span = max(fwidth(b), float3(.00001,.00001,.00001));
float3 dist = b / span;
float edge = min(dist.x,min(dist.y,dist.z));
return 1.0 - smoothstep(.62,1.25,edge);""")
color=materials.create_material_expression(mat,u.MaterialExpressionConstant3Vector,-370,0)
color.set_editor_property('constant',u.LinearColor(.025,.92,1,1))
assert materials.connect_material_expressions(uv,'',wire,'Bary')
assert materials.connect_material_property(wire,'',u.MaterialProperty.MP_OPACITY_MASK)
assert materials.connect_material_property(color,'',u.MaterialProperty.MP_EMISSIVE_COLOR)
# The Android cook compiles the saved graph for Vulkan. Also works in NullRHI.
assert assets.save_loaded_asset(mat,False)
u.log('SF_MESH saved '+mat.get_path_name())

