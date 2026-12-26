"""Import scalar data fields using UE's native volume factory, no sRGB conversion."""
import unreal as u
from pathlib import Path

src=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).parent/'ArtDelivery/Scenes/Reality/Art/Textures'
dest='/Game/SunForgeVR/Scenes/Reality/Art/Textures'
lib,tools=u.EditorAssetLibrary,u.AssetToolsHelpers.get_asset_tools()
def put(obj,**params):
    for k,v in params.items(): obj.set_editor_property(k,v)
    return obj
def store(a):
    assert lib.save_loaded_asset(a,False)
    u.log('GATE_DATA '+a.get_path_name())
def load(name, mip):
    path=dest+'/'+name
    if not lib.does_asset_exist(path):
        t=put(u.AssetImportTask(),filename=str(src/(name+'.tga')),destination_path=dest,destination_name=name,
              automated=True,replace_existing=False,save=False,async_=False)
        tools.import_asset_tasks([t])
        assert t.get_objects()
    data=lib.load_asset(path)
    put(data, never_stream=True, compression_settings=u.TextureCompressionSettings.TC_VECTOR_DISPLACEMENTMAP,
        srgb=False, address_x=u.TextureAddress.TA_WRAP,address_y=u.TextureAddress.TA_WRAP,
        mip_gen_settings=u.TextureMipGenSettings.TMGS_FROM_TEXTURE_GROUP if mip else u.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    store(data)
    return data
flow=load('T_GateTurbulence',True)
atlas=load('T_GateCumulusSlices',False)
path=dest+'/T_GateCumulus'
volume=lib.load_asset(path) if lib.does_asset_exist(path) else tools.create_asset('T_GateCumulus',dest,u.VolumeTexture,u.VolumeTextureFactory())
put(volume,Source2DTexture=atlas,Source2DTileSizeX=128,Source2DTileSizeY=128,
    compression_settings=u.TextureCompressionSettings.TC_VECTOR_DISPLACEMENTMAP,
    srgb=False,mip_gen_settings=u.TextureMipGenSettings.TMGS_NO_MIPMAPS,never_stream=True,
    address_mode=u.TextureAddress.TA_WRAP)
store(volume)
tags=lib.get_tag_values(path)
u.log('GATE_VOLUME '+str(tags))
