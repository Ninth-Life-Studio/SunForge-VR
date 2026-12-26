"""Create reusable GoldFlow assets from ExportGoldPaths.cjs output. Run in UE 5.9."""
import unreal as u
import json, os
root = '/Game/SunForgeVR/Shared/VFX/GoldFlow'
library = u.EditorAssetLibrary
tools = u.AssetToolsHelpers.get_asset_tools()
graph = u.MaterialEditingLibrary
def make(name, kind, factory):
    location = root + '/' + name
    asset = library.load_asset(location) if library.does_asset_exist(location) else tools.create_asset(name, root, kind, factory)
    if not asset:
        raise RuntimeError('Could not create ' + location)
    return asset
def save(asset):
    if not library.save_loaded_asset(asset, False):
        raise RuntimeError('Save failed ' + asset.get_path_name())
    u.log('GOLD_SAVED ' + asset.get_path_name())
def prop(obj, **values):
    for k,v in values.items():
        obj.set_editor_property(k,v)
    return obj

def make_material():
    mat = make('M_GoldFlow', u.Material, u.MaterialFactoryNew())
    graph.delete_all_material_expressions(mat)
    prop(mat,shading_model=u.MaterialShadingModel.MSM_UNLIT,blend_mode=u.BlendMode.BLEND_MASKED,
         two_sided=True,use_alpha_to_coverage=False,opacity_mask_clip_value=.48)
    def node(kind,x,y,**values):
        return prop(graph.create_material_expression(mat,kind,x,y),**values)
    pins = [
        ('Stroke',node(u.MaterialExpressionTextureCoordinate,-1100,-370,coordinate_index=0)),
        ('Cue',node(u.MaterialExpressionTextureCoordinate,-1100,-200,coordinate_index=1)),
        ('Profile',node(u.MaterialExpressionTextureCoordinate,-1100,-30,coordinate_index=2)),
        ('ClockSec',node(u.MaterialExpressionScalarParameter,-1100,150,parameter_name='FlowSeconds',default_value=4.35)),
        ('ScaleLine',node(u.MaterialExpressionScalarParameter,-1100,320,parameter_name='Thickness',default_value=1.0)),
        ('Tint',node(u.MaterialExpressionVectorParameter,-1100,500,parameter_name='GoldTint',default_value=u.LinearColor(1,.53,.105,1)))]
    shader = node(u.MaterialExpressionCustom,-640,-80,
        description='Gold filament | travelling tip and forward burn',
        inputs=[prop(u.CustomInput(),input_name=p[0]) for p in pins],
        output_type=u.CustomMaterialOutputType.CMOT_FLOAT4,
        code="""// Continuous in stroke space across all triangle boundaries.
float age = ClockSec - Cue.x;
float remaining = Cue.y - ClockSec;
float tip = 1.0 - smoothstep(0.0,0.24,age);
float retreat = 1.0 - smoothstep(0.0,0.12,remaining);
float pulse = sin(Stroke.y*30.0 - ClockSec*5.2 + Cue.x*3.1);
float glint = pow(saturate(pulse),6.0);
float pixel = max(0.0001,length(float2(ddx(Stroke.x),ddy(Stroke.x))));
float thread = Stroke.x + 0.09*pulse*(1.0-tip);
float halfwidth = max(0.6*min(pixel,1.0), Profile.x*ScaleLine);
halfwidth = min(0.98,halfwidth*(1.0 + 0.45*tip));
float d = abs(thread)/max(halfwidth,0.001);
// Feather RGB over a pixel, keeping alpha binary for the mobile XR compositor.
float aa = clamp(pixel,0.003,0.95);
float cover = 1.0-smoothstep(halfwidth-aa*.52,halfwidth+aa*.52,abs(thread));
float keep = step(0.0,min(age,remaining)) * step(.09,cover);
float shine = saturate(0.87*tip + 0.46*retreat + 0.40*glint);
float3 body = Tint.rgb*(0.83 + 0.17*pulse)*Profile.y;
float3 col = lerp(body,float3(1.0,0.93,0.63),shine);
col *= lerp(1.0,0.62,smoothstep(.52,1.0,d)) * lerp(0.13,1.0,cover);
return float4(col,keep);""")
    for name,source in pins:
        assert graph.connect_material_expressions(source,'',shader,name)
    for color,slot,y in [(True,u.MaterialProperty.MP_EMISSIVE_COLOR,-95),(False,u.MaterialProperty.MP_OPACITY_MASK,155)]:
        swizzle=node(u.MaterialExpressionComponentMask,-270,y,r=color,g=color,b=color,a=not color)
        assert graph.connect_material_expressions(shader,'',swizzle,'')
        assert graph.connect_material_property(swizzle,'',slot)
    save(mat)
    return mat

def pattern(name):
    factory = prop(u.DataAssetFactory(),data_asset_class=u.SunForgeGoldPattern)
    data = make(name,u.SunForgeGoldPattern,factory)
    with open(os.path.join(u.Paths.project_saved_dir(),'GoldFlow',name+'.json'),encoding='utf8') as source:
        paths=json.load(source)
    lines=[]
    for item in paths:
        points=item.pop('knots')
        lines.append(prop(u.GoldStroke(),knots=[u.Vector4(*v) for v in points],**item))
    prop(data,strokes=lines)
    save(data)
    return data

mat = make_material()
a = pattern('DA_CloudScroll')
b = pattern('DA_SolarPlumes')
factory = prop(u.BlueprintFactory(),parent_class=u.SunForgeGoldFlow)
bp = make('BP_GoldFlow',u.Blueprint,factory)
u.BlueprintEditorLibrary.compile_blueprint(bp)
defaults=u.get_default_object(bp.generated_class())
prop(defaults,pattern=a,flow_material=mat)
save(bp)
u.log('GOLD_READY')

