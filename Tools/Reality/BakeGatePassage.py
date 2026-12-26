"""Rebuild just the materials of the stand-alone Gate inspection map in UE 5.9."""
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
def weather():
    mat.set_editor_property("FloatPrecisionMode",u.MaterialFloatPrecisionMode.MFPM_FULL)
    args=aperture()
    for j,(pin,name) in enumerate([('FlowTex','T_GateTurbulence'),('Density','T_GateCumulus')]):
        field=lib.load_asset(root+'Textures/'+name)
        assert field, 'Run BakeGateMedia.py first'
        args[pin]=node(u.MaterialExpressionTextureObject,-1660,-660+j*315,texture=field,sampler_type=u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
    return args
def volume():
    args=weather()
    # Default scene depth uses this fragment in the current stereo view. The
    # ratio of the entry point's range and view Z converts cm to ray distance.
    args['OpaqueZ']=node(u.MaterialExpressionSceneDepth,-2100,480)
    args['ProxyZ']=node(u.MaterialExpressionPixelDepth,-2100,670)
    args['ProxyPos']=node(u.MaterialExpressionWorldPosition,-2100,870,
        world_position_shader_offset=u.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS)
    return args
depth_limit="""
float entryRange=length(ProxyPos.xyz-EyePos.xyz);
float stopRange=OpaqueZ>0.01 ? min(OpaqueZ,50000.)*(entryRange/max(ProxyZ,0.1)) : 50000.;
"""
dawn, horizon = (texture(name) for name in ('T_GateZenith','T_GateHorizon'))
begin('M_GateDawn')
inputs=weather()
for i,(name,tex) in enumerate([('FrontSky',dawn), ('BackSky',horizon)]):
    sample=node(u.MaterialExpressionTextureSample,-1150,60+i*325,texture=tex,sampler_type=u.MaterialSamplerType.SAMPLERTYPE_COLOR)
    coords=node(u.MaterialExpressionTextureCoordinate,-1490,60+i*325,coordinate_index=i)
    assert graph.connect_material_expressions(coords,'',sample,'UVs')
    if i==0: inputs["FrontUV"]=coords
    inputs[name]=sample
inputs['Bands']=node(u.MaterialExpressionTextureCoordinate,-1150,738,coordinate_index=2)
custom(inputs,clip+"""
float3 col=lerp(BackSky.rgb,FrontSky.rgb,Bands.x);
col=lerp(col,float3(.031,.074,.089),Bands.y*step(0.,ray.z));
// A low layer under the steps. Sample in world XY well before the painted
// horizon reaches its bottom edge. The nadir has no polar pinching or flat cap.
[branch] if(ray.z<-.285)
{
    float2 deck=(eye.xy+ray.xy*((534.+eye.z)/max(.18,-ray.z)))*.00082;
    float2 wind=frac(float2(.007,-.009)*timeS);
    half4 rolls=Texture2DSampleLevel(FlowTex,FlowTexSampler,deck*.54+wind,1.7);
    half4 bank=Texture3DSampleLevel(Density,DensitySampler,
        float3(deck+.16*rolls.gr,.46+.23*(rolls.r-.5)),0.);
    half4 wisps=Texture2DSampleLevel(FlowTex,FlowTexSampler,deck*1.43-wind+.07*rolls.ar,1.5);
    half skyLight=saturate(bank.g*.62+bank.b*.31+rolls.a*.32+wisps.r*.25-.16);
    half3 shadow=lerp(half3(.064,.043,.064),half3(.344,.17,.11),rolls.r);
    half3 under=lerp(shadow,half3(.96,.484,.181),skyLight*skyLight);
    under+=half3(.34,.151,.058)*smoothstep(.59,.85,bank.g)*saturate(wisps.g+bank.r-.36);
    col=lerp(col,under,smoothstep(.285,.68,-ray.z));
}
""" + shader('GateSunAxis')+shader('GateSolar')+shader('GateHighCloud')+shader('GateOptics')+end,'World-space sun and high atmosphere')

begin('M_GateCloud',False)
prop(mat,blend_mode=u.BlendMode.BLEND_TRANSLUCENT)
inputs=volume()
inputs['BankID']=node(u.MaterialExpressionTextureCoordinate,-1100,330,coordinate_index=0)
custom(inputs,clip+depth_limit+on_surface('ProxyPos')+shader('GateCloud'),'Depth limited volume under bridge',True,True)

begin('M_GateSpill',False)
prop(mat,blend_mode=u.BlendMode.BLEND_TRANSLUCENT)
custom(volume(),depth_limit+daylight('float3(0.,0.,33.)')+shader('GateSpill'),'Depth limited mist through moving gap',True,True)

marble,relief=texture('T_GateBasalt'),texture('T_GateRelief')
begin('M_GateStone')
inputs=aperture()
mat.set_editor_property("FloatPrecisionMode",u.MaterialFloatPrecisionMode.MFPM_FULL)
inputs['StonePos']=node(u.MaterialExpressionWorldPosition,-1510,500,world_position_shader_offset=u.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS)
inputs['SunBlock']=node(u.MaterialExpressionTextureCoordinate,-1660,995,coordinate_index=2)
inputs['Finish']=node(u.MaterialExpressionTextureCoordinate,-1660,40,coordinate_index=1)
inputs['SurfaceN']=node(u.MaterialExpressionPixelNormalWS,-1660,280)
inputs['Alloy']=node(u.MaterialExpressionTextureObject,-1660,520,texture=lib.load_asset(root+'Textures/T_GateTurbulence'),sampler_type=u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
inputs['Stone']=node(u.MaterialExpressionVertexColor,-1160,80)
inputs['Coords']=node(u.MaterialExpressionTextureCoordinate,-1160,240,coordinate_index=0)
inputs['Relief']=node(u.MaterialExpressionTextureObject,-1640,805,texture=relief,sampler_type=u.MaterialSamplerType.SAMPLERTYPE_COLOR)
inputs['Slab']=node(u.MaterialExpressionTextureObject,-1160,660,texture=marble,sampler_type=u.MaterialSamplerType.SAMPLERTYPE_COLOR)
custom(inputs,clip+"""
// A point in front of the sill may project through the aperture. Keep the
// actual room floor visible until the transfer reaches this piece of stone.
float floorEdge=StonePos.x-PortalCentre.r+366.*sweep;
[branch] if(sweep<.999 && floorEdge<0.) return float4(0.,0.,0.,0.);
wash=max(wash,(1.-smoothstep(0.,29.,floorEdge))*smoothstep(.0,.048,sweep)*(1.-smoothstep(.68,1.,sweep)));
"""+on_surface('StonePos')+shader('GateMasonry')+shader('GateOptics')+end,'Foreshortening and golden aerial perspective')

# Non-emissive die field. The keyed panels and roundel share the same draw call.
name='T_GateChasing'
if not lib.does_asset_exist(root+'Textures/'+name):
    task=prop(u.AssetImportTask(),filename=str(source/(name+'.tga')),destination_path=root+'Textures',
              destination_name=name,automated=True,replace_existing=False,save=False,async_=False)
    tools.import_asset_tasks([task])
    assert task.get_objects(), 'Run BakeGateChasing.cjs first'
die=lib.load_asset(root+'Textures/'+name)
prop(die,compression_settings=u.TextureCompressionSettings.TC_MASKS,srgb=False,
     address_x=u.TextureAddress.TA_CLAMP,address_y=u.TextureAddress.TA_CLAMP,
     mip_gen_settings=u.TextureMipGenSettings.TMGS_FROM_TEXTURE_GROUP,never_stream=True)
save(die)
def arrival(pins):
    mat.set_editor_property("FloatPrecisionMode",u.MaterialFloatPrecisionMode.MFPM_FULL)
    pins['Dawn']=node(u.MaterialExpressionVectorParameter,-2130,-1020,parameter_name='Dawn',
                      default_value=u.LinearColor(0,0,0,1))
    pins['PortalCentre']=node(u.MaterialExpressionVectorParameter,-2130,-1310,parameter_name='PortalCentre',
                              default_value=u.LinearColor(70,0,172,1))
    if 'Surface' not in pins:
        pins['Surface']=node(u.MaterialExpressionWorldPosition,-2130,-700,
            world_position_shader_offset=u.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS)
    pins['Arrival']=node(u.MaterialExpressionVectorParameter,-2130,-450,parameter_name="Arrival",
                          default_value=u.LinearColor(0,0,0,1))
    pins['Form']=node(u.MaterialExpressionScalarParameter,-2130,-260,parameter_name="Form",default_value=1.)

begin('M_GateVeil',False)
prop(mat,blend_mode=u.BlendMode.BLEND_TRANSLUCENT,two_sided=True,disable_depth_test=False)
mat.set_editor_property("FloatPrecisionMode",u.MaterialFloatPrecisionMode.MFPM_FULL)
custom({'UV':node(u.MaterialExpressionTextureCoordinate,-1160,-90,coordinate_index=0),
        'FlowTex':node(u.MaterialExpressionTextureObject,-1160,150,texture=lib.load_asset(root+'Textures/T_GateTurbulence'),
                       sampler_type=u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR),
        'Form':node(u.MaterialExpressionScalarParameter,-1160,430,parameter_name='Form',default_value=1.)},
       shader('GateFold')+shader('GateVeil'),'Spatial fold over system passthrough',True,True)

begin('M_GateFrame')
inputs={'ToEye':node(u.MaterialExpressionCameraVectorWS,-1160,-660),
        'SurfaceN':node(u.MaterialExpressionPixelNormalWS,-1160,-430),
        'Stone':node(u.MaterialExpressionVertexColor,-1160,-180),
        'Coords':node(u.MaterialExpressionTextureCoordinate,-1160,70,coordinate_index=0),
        'Finish':node(u.MaterialExpressionTextureCoordinate,-1160,320,coordinate_index=1)}
for i,(key,asset,kind) in enumerate([('Die',die,'MASKS'),('Rock',marble,'COLOR'),
                                    ('Alloy',lib.load_asset(root+'Textures/T_GateTurbulence'),'LINEAR_COLOR')]):
    inputs[key]=node(u.MaterialExpressionTextureObject,-1620,-640+i*315,texture=asset,
                     sampler_type=getattr(u.MaterialSamplerType,'SAMPLERTYPE_'+kind))
arrival(inputs)
casting=shader('GateArrival')+on_surface('Surface')
custom(inputs,casting+shader('GateFrame')+shader('GateBronzeLight')+
       'return float4(col+sfEdge+sfAddition,sfKeep);','Cast bronze with incident sunrise')

# A dedicated material keeps the signed-off bronze and its source maps unchanged.
begin('M_GateResponse',True,True)
for i,(suffix,sampler,outputs) in enumerate([
    ('BC','COLOR',[('',mp.MP_BASE_COLOR)]),
    ('ORM','MASKS',[('R',mp.MP_AMBIENT_OCCLUSION),('G',mp.MP_ROUGHNESS),('B',mp.MP_METALLIC)]),
    ('N','NORMAL',[('',mp.MP_NORMAL)])]):
    smp=node(u.MaterialExpressionTextureSample,-560,-1320+340*i, texture=lib.load_asset(root+'Textures/T_Reality_Gate_'+suffix),
             sampler_type=getattr(u.MaterialSamplerType,'SAMPLERTYPE_'+sampler))
    if i==0: base=smp
    if suffix=="ORM": orm=smp
    for channel,slot in outputs:
        assert graph.connect_material_property(smp,channel,slot)
echo_path=root+'Textures/T_GateEcho'
if not lib.does_asset_exist(echo_path):
    task=prop(u.AssetImportTask(),filename=str(source/'T_GateEcho.tga'),destination_path=root+'Textures',
              destination_name='T_GateEcho',automated=True,replace_existing=False,save=False,async_=False)
    tools.import_asset_tasks([task])
    assert task.get_objects()
echo=lib.load_asset(echo_path)
prop(echo,filter=u.TextureFilter.TF_BILINEAR,never_stream=True,compression_settings=u.TextureCompressionSettings.TC_VECTOR_DISPLACEMENTMAP,
     srgb=False,address_x=u.TextureAddress.TA_CLAMP,address_y=u.TextureAddress.TA_CLAMP,
     mip_gen_settings=u.TextureMipGenSettings.TMGS_NO_MIPMAPS)
save(echo)
pins={'Response':node(u.MaterialExpressionVectorParameter,-1140,-160,parameter_name='Response',default_value=u.LinearColor(0,-1,0,1)),
      'Surface':node(u.MaterialExpressionWorldPosition,-1140,60,world_position_shader_offset=u.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS),
      'Knocker':node(u.MaterialExpressionVectorParameter,-1140,260,parameter_name='Knocker',default_value=u.LinearColor(0,0,0,1)),
      'EchoMap':node(u.MaterialExpressionTextureObject,-1140,493,texture=echo,sampler_type=u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)}
arrival(pins)
pins['Bronze']=base
pins['FinishMap']=orm
pins['SurfaceN']=node(u.MaterialExpressionPixelNormalWS,-1400,770)
pins['ToEye']=node(u.MaterialExpressionCameraVectorWS,-1400,925)
custom(pins,casting+"""
float3 sfNormal=normalize(SurfaceN);
float3 sfView=normalize(ToEye);
float3 sfBase=Bronze.rgb;
float sfAccess=saturate(FinishMap.r);
float sfFinish=saturate(.72*(1.-FinishMap.g)+.28*FinishMap.b);
"""+shader('GateBronzeLight')+shader('GateEcho'),'Door and ring, relief echo and reflected dawn')

begin('M_GateDust',False)
prop(mat,blend_mode=u.BlendMode.BLEND_TRANSLUCENT,two_sided=True,disable_depth_test=False)
mat.set_editor_property("FloatPrecisionMode",u.MaterialFloatPrecisionMode.MFPM_FULL)
dust_flow=lib.load_asset(root+'Textures/T_GateTurbulence')
assert dust_flow, 'Run BakeGateMedia.py first'
custom({
    'UV':node(u.MaterialExpressionTextureCoordinate,-1510,-560,coordinate_index=0),
    'Style':node(u.MaterialExpressionTextureCoordinate,-1510,-360,coordinate_index=1),
    'Tone':node(u.MaterialExpressionVertexColor,-1510,-160),
    'FlowTex':node(u.MaterialExpressionTextureObject,-1510,90,texture=dust_flow,
                   sampler_type=u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR),
    'OpaqueZ':node(u.MaterialExpressionSceneDepth,-1510,430),
    'ProxyZ':node(u.MaterialExpressionPixelDepth,-1510,630),
},shader('GateDust'),'Backlit dust from the bronze lintel and sockets',True,True)

begin('M_GateEmber',False)
assert graph.connect_material_property(node(u.MaterialExpressionVertexColor,-360,0),'',mp.MP_EMISSIVE_COLOR)
save(mat)
u.log('GATE_PASSAGE_READY')
