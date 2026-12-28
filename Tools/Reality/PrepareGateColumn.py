"""Blender 5.2: prepare the textured Tripo GLB for the Reality gate.
blender -b --factory-startup --disable-autoexec --python-exit-code 1 \
     -P Tools/Reality/PrepareGateColumn.py -- geometry unwrap bake export
The source is immutable. Derived files go to the adjacent ArtDelivery tree.
"""
from pathlib import Path
import math
import sys
import bpy
import bmesh
from mathutils import Matrix, Vector
import numpy as np

art = Path(__file__).resolve().parents[3]/'ArtDelivery/Scenes/Reality/Art'
src = art/'Source/GateColumn_Tripo_01'
temp = Path(__file__).resolve().parents[2]/'Saved/ArtPreview/Tripo18'
temp.mkdir(parents=True,exist_ok=True)
textures = art/'Textures'
models = art/'Models'
master = src/'DragonColumn.glb'
stem = 'SM_GateDragonColumn'
tex = 'T_GateDragonColumn_'
height = 363.
width_scale = 1.18
yaw = -14.
bpy.context.preferences.filepaths.save_version = 0

def select(ob):
    bpy.ops.object.select_all(action='DESELECT')
    ob.hide_set(False)
    ob.select_set(True)
    bpy.context.view_layer.objects.active=ob

def points(mesh):
    array=np.empty((len(mesh.vertices),3),dtype=np.float32)
    mesh.vertices.foreach_get('co',array.ravel())
    return array

def reduce_to(source, name, target):
    obj = source.copy()
    obj.data = source.data.copy()
    bpy.context.scene.collection.objects.link(obj)
    obj.name = obj.data.name = name
    select(obj)
    mod=obj.modifiers.new('Preserve silhouette','DECIMATE')
    mod.use_collapse_triangulate=True
    mod.ratio=min(1.,target/len(obj.data.loop_triangles))
    bpy.ops.object.modifier_apply(modifier=mod.name)
    mesh=obj.data
    bm=bmesh.new()
    bm.from_mesh(mesh)
    bmesh.ops.dissolve_degenerate(bm,dist=.002,edges=list(bm.edges))
    bmesh.ops.triangulate(bm,faces=list(bm.faces))
    bm.normal_update()
    bad=[v for v in bm.verts if v.normal.length<.01 or not v.link_faces]
    if bad:
        bmesh.ops.delete(bm,geom=bad,context='VERTS')
    bm.to_mesh(mesh)
    bm.free()
    mesh.update()
    for poly in mesh.polygons:
        poly.use_smooth=True
    print('COLUMN reduce',obj.name,len(mesh.loop_triangles),obj.dimensions,flush=True)
    return obj

def welded_copy(source):
    # A GLB splits the verts at atlas and normal seams. Reducing these as
    # disconnected boundaries would tear a hole on either side of each seam.
    data=source.data
    p=points(data)
    _,inds,mapping=np.unique(np.round(p,4),axis=0,return_index=True,return_inverse=True)
    idx=np.empty(len(data.loops),np.int32)
    data.loops.foreach_get('vertex_index',idx)
    assert len(idx)==3*len(data.polygons)
    f=mapping.ravel()[idx].reshape(-1,3)
    f=f[(f[:,0]!=f[:,1])&(f[:,1]!=f[:,2])&(f[:,2]!=f[:,0])]
    mesh=bpy.data.meshes.new('weld')
    mesh.vertices.add(len(inds))
    mesh.vertices.foreach_set('co',p[inds].ravel())
    mesh.loops.add(3*len(f))
    mesh.loops.foreach_set('vertex_index',f.astype(np.int32).ravel())
    mesh.polygons.add(len(f))
    mesh.polygons.foreach_set('loop_start',np.arange(len(f),dtype=np.int32)*3)
    mesh.update(calc_edges=True)
    mesh.validate()
    ob=bpy.data.objects.new('weld',mesh)
    bpy.context.scene.collection.objects.link(ob)
    print('COLUMN welded',len(inds),len(f),flush=True)
    return ob


def generate():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    s=bpy.context.scene
    s.unit_settings.system='METRIC'
    s.unit_settings.scale_length=.01
    bpy.ops.import_scene.gltf(filepath=str(master),merge_vertices=True,import_pack_images=True)
    source, = [x for x in s.objects if x.type=='MESH']
    source.name='Tripo source'
    m=source.data
    original=source.matrix_world.copy()
    source.parent=None
    source.matrix_world=Matrix.Identity(4)
    m.transform(original)
    p=points(m)
    zmin=float(p[:,2].min())
    h=float(np.ptp(p[:,2]))
    # The head extends far beyond the shaft. Centre on the foot only.
    low=p[p[:,2]<zmin+.052*h]
    x,y,_=(low.min(axis=0)+low.max(axis=0))*.5
    scale=height/h
    orient=Matrix.Rotation(math.radians(yaw),4,'Z')
    size=Matrix.Diagonal((scale*width_scale,scale*width_scale,scale,1.))
    m.transform(orient @ size @ Matrix.Translation(Vector((-x,-y,-zmin))))
    m.update()
    assert len(m.materials)==1 and len(m.uv_layers)==1
    print('COLUMN source',len(m.vertices),len(m.loop_triangles),source.dimensions,flush=True)
    # Reduce in stages so the expensive dense collapse is performed only once.
    weld=welded_copy(source)
    # Resolve sub-millimetre tunnels in the reconstructed casting before
    # reduction. Retain the untouched high mesh for texture and normal rays.
    select(weld)
    weld.data.remesh_voxel_size=.34
    weld.data.use_remesh_preserve_volume=True
    bpy.ops.object.voxel_remesh()
    smooth=weld.modifiers.new('Soften voxel steps','SMOOTH')
    smooth.iterations=3
    smooth.factor=.57
    bpy.ops.object.modifier_apply(modifier=smooth.name)
    print('COLUMN remesh',len(weld.data.loop_triangles),flush=True)
    near=reduce_to(weld,stem,32200)
    bpy.data.objects.remove(weld,do_unlink=True)
    source.hide_set(True)
    source.hide_render=True
    select(near)
    bpy.ops.wm.save_as_mainfile(filepath=str(temp/'Geometry.blend'))
    print('COLUMN geometry ready',flush=True)

def unwrap():
    bpy.ops.wm.open_mainfile(filepath=str(temp/'Geometry.blend'))
    sculpt=bpy.data.objects[stem]
    select(sculpt)
    assert not len(sculpt.data.uv_layers)
    sculpt.data.uv_layers.new(name='Column')
    bpy.ops.object.mode_set(mode='EDIT')
    bpy.ops.mesh.select_all(action='SELECT')
    bpy.ops.uv.smart_project(angle_limit=1.19,margin_method='FRACTION',island_margin=.0018,
                             area_weight=.35,scale_to_bounds=True)
    bpy.ops.object.mode_set(mode='OBJECT')
    bpy.ops.wm.save_as_mainfile(filepath=str(temp/'Atlas.blend'))

def bake():
    bpy.ops.wm.open_mainfile(filepath=str(temp/'Atlas.blend'))
    s=bpy.context.scene
    s.render.engine='CYCLES'
    s.cycles.samples=2
    s.cycles.use_denoising=False
    s.cycles.device='CPU'
    textures.mkdir(exist_ok=True,parents=True)
    high=bpy.data.objects['Tripo source']
    sculpt=bpy.data.objects[stem]
    high.hide_set(False)
    high.hide_render=False
    select(sculpt)
    high.select_set(True)
    sculpt.data.materials.clear()
    mat=bpy.data.materials.new('M_GateDragonColumn')
    mat.use_nodes=True
    sculpt.data.materials.append(mat)
    dest=mat.node_tree.nodes.new('ShaderNodeTexImage')
    dest.select=True
    mat.node_tree.nodes.active=dest
    def project(name,mode='EMIT'):
        print('COLUMN baking',name,flush=True)
        image=bpy.data.images.new(tex+name,width=2048,height=2048,alpha=False)
        image.colorspace_settings.name='sRGB' if name=='BaseColor' else 'Non-Color'
        dest.image=image
        result=bpy.ops.object.bake(type=mode,use_selected_to_active=True,cage_extrusion=1.30,
                    max_ray_distance=3.20,margin=8,margin_type='EXTEND',normal_space='TANGENT',
                    target='IMAGE_TEXTURES')
        assert 'FINISHED' in result
        image.filepath_raw=str(textures/(tex+name+'.png'))
        image.file_format='PNG'
        image.save()
        print('COLUMN baked',name,flush=True)
    project('Normal','NORMAL')
    tree=high.data.materials[0].node_tree
    nodes=tree.nodes
    link=tree.links.new
    bs=next(n for n in nodes if n.type=='BSDF_PRINCIPLED')
    albedo=bs.inputs['Base Color'].links[0].from_socket
    rough=bs.inputs['Roughness'].links[0].from_socket
    out=next(n for n in nodes if n.type=='OUTPUT_MATERIAL')
    emit=nodes.new('ShaderNodeEmission')
    link(albedo,emit.inputs['Color'])
    link(emit.outputs[0],out.inputs['Surface'])
    project('BaseColor')
    # This GLB has no ambient-occlusion channel. Sample the source relief,
    # preserve its roughness and infer bronze from the warmth of the inlay.
    channels=nodes.new('ShaderNodeCombineXYZ')
    ao=nodes.new('ShaderNodeAmbientOcclusion')
    ao.samples=8
    ao.only_local=True
    ao.inputs['Distance'].default_value=12.
    link(ao.outputs['AO'],channels.inputs[0])
    link(rough,channels.inputs[1])
    split=nodes.new('ShaderNodeSeparateColor')
    link(albedo,split.inputs[0])
    warm=nodes.new('ShaderNodeMath')
    warm.operation='SUBTRACT'
    link(split.outputs[0],warm.inputs[0])
    link(split.outputs[2],warm.inputs[1])
    response=nodes.new('ShaderNodeMapRange')
    response.clamp=True
    for i,v in enumerate((.016,.18,.13,.88),1):
        response.inputs[i].default_value=v
    link(warm.outputs[0],response.inputs[0])
    link(response.outputs[0],channels.inputs[2])
    link(channels.outputs[0],emit.inputs[0])
    project('ORM')

def export():
    bpy.ops.wm.open_mainfile(filepath=str(temp/'Atlas.blend'))
    models.mkdir(parents=True,exist_ok=True)
    near=bpy.data.objects[stem]
    bpy.data.objects.remove(bpy.data.objects['Tripo source'],do_unlink=True)
    mat=bpy.data.materials.new('M_GateDragonColumn')
    mat.use_nodes=True
    near.data.materials.append(mat)
    nodes=mat.node_tree.nodes
    link=mat.node_tree.links.new
    shader=next(n for n in nodes if n.type=='BSDF_PRINCIPLED')
    def texture(suffix,location):
        node=nodes.new('ShaderNodeTexImage')
        node.location=location
        node.image=bpy.data.images.load(str(textures/(tex+suffix+'.png')))
        node.image.colorspace_settings.name='sRGB' if suffix=='BaseColor' else 'Non-Color'
        return node
    color=texture('BaseColor',(-860,520))
    link(color.outputs[0],shader.inputs['Base Color'])
    finish=texture('ORM',(-860,180))
    channels=nodes.new('ShaderNodeSeparateColor')
    channels.location=(-490,140)
    link(finish.outputs[0],channels.inputs[0])
    link(channels.outputs[1],shader.inputs['Roughness'])
    link(channels.outputs[2],shader.inputs['Metallic'])
    normal=texture('Normal',(-860,-200))
    convert=nodes.new('ShaderNodeNormalMap')
    convert.location=(-490,-210)
    link(normal.outputs[0],convert.inputs['Color'])
    link(convert.outputs[0],shader.inputs['Normal'])
    nodes.active=color
    far=reduce_to(near,stem+'_Far',8100)
    for ob in (near,far):
        select(ob)
        m=ob.data
        # Collapse sometimes leaves a detached pair of opposing faces.
        # Discard just those doubled facets, not any connected strands.
        b=bmesh.new()
        b.from_mesh(m)
        dust=[v for v in b.verts if len(v.link_faces)==2 and all(
            len(w.link_faces)==2 for f in v.link_faces for w in f.verts)]
        bmesh.ops.delete(b,geom=dust,context='VERTS')
        b.to_mesh(m)
        b.free()
        for _ in range(3):
            m.update()
            m.calc_tangents()
            invalid=[p for p in m.polygons if any(m.loops[i].tangent.length<.1 or
                     m.loops[i].normal.length<.1 for i in p.loop_indices)]
            if not invalid:
                break
            for p in invalid:
                p.use_smooth=False
        m.update()
        m.calc_tangents()
        bad=[loop for loop in m.loops if loop.tangent.length<.1 or loop.normal.length<.1]
        bm=bmesh.new()
        bm.from_mesh(m)
        print('COLUMN export',ob.name,len(m.loop_triangles),'faces, invalid tangent/normal',
              len(bad),'nonmanifold edges',sum(not e.is_manifold for e in bm.edges),flush=True)
        bm.free()
        assert not bad
        bpy.ops.export_scene.fbx(filepath=str(models/(ob.name+'.fbx')),use_selection=True,
            axis_forward='-Y',axis_up='Z',apply_unit_scale=True,use_triangles=True,use_tspace=True,
            mesh_smooth_type='FACE',bake_anim=False,path_mode='STRIP')
    select(near)
    far.hide_set(True)
    far.hide_render=True
    for area in bpy.context.screen.areas:
        if area.type=='VIEW_3D':
            v=area.spaces.active
            v.overlay.show_overlays=False
            v.shading.color_type='TEXTURE'
            v.shading.show_cavity=True
            v.region_3d.view_location=Vector((11.,-6.,181.))
            v.region_3d.view_distance=282.
            v.region_3d.view_rotation=Vector((.06,1.,-.03)).to_track_quat('-Z','Y')
    bpy.ops.outliner.orphans_purge(do_recursive=True)
    for node in (color,finish,normal):
        node.image.pack()
    bpy.ops.wm.save_as_mainfile(filepath=str(src/'DragonColumn-Game.blend'))

if __name__=='__main__':
    if 'geometry' in sys.argv:
        generate()
    if 'unwrap' in sys.argv:
        unwrap()
    if 'bake' in sys.argv:
        bake()
    if 'export' in sys.argv:
        export()
