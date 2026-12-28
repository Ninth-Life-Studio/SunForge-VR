"""Rebuild just the materials of the stand-alone Gate inspection map in UE 5.9."""
from pathlib import Path
import sys
import unreal as u

# UE runs commandlets by file path without adding their directory to sys.path.
sys.path.insert(0, str(Path(__file__).resolve().parent))
try:
    from GateMaterialCommon import (
        aperture, begin, clip, custom, daylight, end, graph, lib, mp, node, on_surface,
        prop, root, save, shader, source, texture, tools,
    )
finally:
    sys.path.pop(0)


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
mat=begin('M_GateDawn')
inputs=weather()
# Three parallel prominence lifecycles. Vector parameters expose RGB to the
# custom node. The defaults give the material editor a representative still.
for i,(name,values) in enumerate([
        ('ArcX',(.28,-.88,.73)), ('ArcY',(.96,-.475,-.683)),
        ('ArcLife',(.58,.34,.81)), ('ArcWidth',(.16,.22,.13)), ('ArcLean',(-.42,.78,-.61))]):
    inputs[name]=node(u.MaterialExpressionVectorParameter,-1930,810+205*i,
                      parameter_name=name,default_value=u.LinearColor(*values,1))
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

mat=begin('M_GateCloud',False)
prop(mat,blend_mode=u.BlendMode.BLEND_TRANSLUCENT)
inputs=volume()
inputs['BankID']=node(u.MaterialExpressionTextureCoordinate,-1100,330,coordinate_index=0)
custom(inputs,clip+depth_limit+on_surface('ProxyPos')+shader('GateCloud'),'Depth limited volume under bridge',True,True)

mat=begin('M_GateSpill',False)
prop(mat,blend_mode=u.BlendMode.BLEND_TRANSLUCENT)
custom(volume(),depth_limit+daylight('float3(0.,0.,33.)')+shader('GateSpill'),'Depth limited mist through moving gap',True,True)

marble,relief=texture('T_GateBasalt'),texture('T_GateRelief')
mat=begin('M_GateStone')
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

mat=begin('M_GateVeil',False)
prop(mat,blend_mode=u.BlendMode.BLEND_TRANSLUCENT,two_sided=True,disable_depth_test=False)
mat.set_editor_property("FloatPrecisionMode",u.MaterialFloatPrecisionMode.MFPM_FULL)
custom({'UV':node(u.MaterialExpressionTextureCoordinate,-1160,-90,coordinate_index=0),
        'FlowTex':node(u.MaterialExpressionTextureObject,-1160,150,texture=lib.load_asset(root+'Textures/T_GateTurbulence'),
                       sampler_type=u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR),
        'Form':node(u.MaterialExpressionScalarParameter,-1160,430,parameter_name='Form',default_value=1.)},
       shader('GateFold')+shader('GateVeil'),'Spatial fold over system passthrough',True,True)

mat=begin('M_GateFrame')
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
mat=begin('M_GateResponse',True,True)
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

mat=begin('M_GateDust',False)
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

mat=begin('M_GateEmber',False)
assert graph.connect_material_property(node(u.MaterialExpressionVertexColor,-360,0),'',mp.MP_EMISSIVE_COLOR)
save(mat)
u.log('GATE_PASSAGE_READY')
