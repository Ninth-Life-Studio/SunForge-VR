"""UE graph construction and shared lighting for the Reality gate materials."""
from pathlib import Path
import unreal as u

root = '/Game/SunForgeVR/Scenes/Reality/Art/'
source = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).parent/'ArtDelivery/Scenes/Reality/Art/Textures'
lib, graph, tools = u.EditorAssetLibrary, u.MaterialEditingLibrary, u.AssetToolsHelpers.get_asset_tools()
mp = u.MaterialProperty

def prop(obj, **values):
    for key, value in values.items():
        obj.set_editor_property(key, value)
    return obj

def save(asset):
    assert lib.save_loaded_asset(asset, False)
    u.log('GATE_PASSAGE ' + asset.get_path_name())

def texture(name):
    path = root+'Textures/'+name
    if not lib.does_asset_exist(path):
        task = prop(u.AssetImportTask(),filename=str(source/(name+'.png')),destination_path=root+'Textures',
                    destination_name=name,automated=True,replace_existing=False,save=False,async_=False)
        tools.import_asset_tasks([task])
        assert task.get_objects()
    t = lib.load_asset(path)
    assert t
    tile = name in ('T_GateBasalt','T_GateRelief')
    mode = u.TextureAddress.TA_WRAP if tile else u.TextureAddress.TA_CLAMP
    if tile:
        prop(t,power_of_two_mode=u.TexturePowerOfTwoSetting.RESIZE_TO_SPECIFIC_RESOLUTION,
             resize_during_build_x=1024,resize_during_build_y=1024)
    prop(t, srgb=True, address_x=mode,address_y=mode,
         mip_gen_settings=u.TextureMipGenSettings.TMGS_FROM_TEXTURE_GROUP if tile else u.TextureMipGenSettings.TMGS_NO_MIPMAPS,never_stream=True)
    save(t)
    return t

def begin(name,masked=True,lit=False):
    global mat
    path = root+'Materials/'+name
    mat = lib.load_asset(path) if lib.does_asset_exist(path) else tools.create_asset(name,root+'Materials',u.Material,u.MaterialFactoryNew())
    assert mat
    graph.delete_all_material_expressions(mat)
    prop(mat, shading_model=u.MaterialShadingModel.MSM_DEFAULT_LIT if lit else u.MaterialShadingModel.MSM_UNLIT,
         blend_mode=u.BlendMode.BLEND_MASKED if masked else u.BlendMode.BLEND_OPAQUE,
         two_sided=not lit, use_alpha_to_coverage=False, opacity_mask_clip_value=.5)
    return mat

def node(kind,x,y,**values):
    return prop(graph.create_material_expression(mat,kind,x,y),**values)

def custom(inputs,code,label,mask=True,translucent=False):
    out=node(u.MaterialExpressionCustom,-610,-60,description=label,
        inputs=[prop(u.CustomInput(),input_name=k) for k in inputs],
        output_type=u.CustomMaterialOutputType.CMOT_FLOAT4 if mask else u.CustomMaterialOutputType.CMOT_FLOAT3,
        code=code)
    for name, expr in inputs.items():
        assert graph.connect_material_expressions(expr,'',out,name)
    if mask:
        for color,slot,y in [(True,mp.MP_EMISSIVE_COLOR,-90),(False,mp.MP_OPACITY if translucent else mp.MP_OPACITY_MASK,140)]:
            sw=node(u.MaterialExpressionComponentMask,-240,y,r=color,g=color,b=color,a=not color)
            assert graph.connect_material_expressions(out,'',sw,'')
            assert graph.connect_material_property(sw,'',slot)
    else:
        assert graph.connect_material_property(out,'',mp.MP_EMISSIVE_COLOR)
    save(mat)

# For either eye the line to a fragment must cross the physical bronze doorway.
# The signed distance is multiplied by ray.x so the formula remains continuous
# at grazing angles. During the transfer the boundary moves around the viewer.
clip = """
float3 ray = -normalize(ToEye);
float3 eye = EyePos.xyz - PortalCentre.rgb;
float2 hit = eye.yz * ray.x + ray.yz * max(0.1,-eye.x);
float2 sides = float2(118.6,171.6) * ray.x - abs(hit);
float margin = min(sides.x,sides.y);
float sweep = Passage.r;
float light = Passage.g;
float timeS = Passage.b;
float wash=0.;
[branch] if (sweep<.999)
{
    float edge = margin;
    [branch] if (sweep>.0)
    {
        float wave = sin(dot(ray,float3(9,16,6))+timeS*.83) + .45*sin(dot(ray,float3(24,7,31))-timeS*1.1);
        edge += sweep*(515.0 + (1.0-sweep)*wave*65.);
        wash = (1.-smoothstep(0., 24.+sweep*42., abs(edge))) * smoothstep(0.,.025,sweep)*(1.-smoothstep(.7,1.,sweep));
    }
    [branch] if(edge<0.) return float4(0.,0.,0.,0.);
}
float keep=1.;
"""
end = """
col = lerp(col,float3(1.,.818,.466),saturate(wash*.92 + light*.72));
return float4(col,keep);
"""
def aperture():
    return {'Dawn':node(u.MaterialExpressionVectorParameter,-1810,-920,parameter_name='Dawn',default_value=u.LinearColor(1,0,0,1)),
            'ToEye':node(u.MaterialExpressionCameraVectorWS,-1160,-760),
            'EyePos':node(u.MaterialExpressionCameraPositionWS,-1160,-580),
            'PortalCentre':node(u.MaterialExpressionVectorParameter,-1160,-380,parameter_name='PortalCentre',default_value=u.LinearColor(70,0,172,1)),
            'Passage':node(u.MaterialExpressionVectorParameter,-1160,-160,parameter_name='Passage',default_value=u.LinearColor(1,0,0,1))}

def shader(name):
    return (Path(__file__).resolve().parent/(name+'.ush')).read_text(encoding='utf-8-sig')
def daylight(point):
    # Space shared by moving bronze, threshold meshes and the cloud banks.
    return (shader('GateSunAxis')+'float3 sfPoint='+point+';\n'+shader('GateSunlight'))
def on_surface(pin):
    return daylight(pin+'.xyz-PortalCentre.rgb+float3(-6.5,0.,172.)')
