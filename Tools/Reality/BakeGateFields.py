"""Generate numerical fields for the Gate shaders. Requires numpy. No visual source files as inputs."""
import struct
from pathlib import Path
import numpy as np
root=Path(__file__).resolve().parents[3]/'ArtDelivery/Scenes/Reality/Art/Textures'
root.mkdir(exist_ok=True, parents=True)
rng=np.random.default_rng(45119)

def store(name, data):
    h,w,_ = data.shape
    q=np.uint8(np.clip(data*255+.5,1,254))
    # Unreal imports the 2D slices in row-major order, with a top-left origin.
    with (root/(name+'.tga')).open('wb') as out:
        out.write(struct.pack('<BBBHHBHHHHBB',0,0,2,0,0,0,0,0,w,h,32,40))
        out.write(q[:,:,[2,1,0,3]].tobytes())
    print(name,q.shape,q.mean(axis=(0,1)),q.std(axis=(0,1)),flush=True)

def field(coords, n):
    # Separable periodic interpolation on the voxel lattice.
    v=rng.random((n,)*len(coords),dtype=np.float32)
    for axis, u in enumerate(coords):
        x=u*n
        i=np.floor(x).astype('i')
        f=x-np.floor(x)
        t=f*f*f*(f*(f*6.-15.)+10.)
        shape=[1]*len(coords)
        shape[axis]=-1
        a=np.take(v,i%n,axis=axis)
        v=a+(np.take(v,(i+1)%n,axis=axis)-a)*t.reshape(shape)
    return v

def fbm(coords,n,k=5):
    w=np.float32(.57)**np.arange(k,dtype='f')
    v=sum(w[i]*field(coords,n*(2**i)) for i in range(k))/sum(w)
    return np.clip((v-.5)*1.39+.5,0.,1.)

def cells(coords,n):
    xyz=np.meshgrid(*[c*n for c in coords],indexing='ij')
    dim=len(coords)
    points=.07+.86*rng.random((n,)*dim+(dim,),dtype='f')
    index=[np.floor(x).astype('i') for x in xyz]
    d=3.
    for k in np.ndindex((3,)*dim):
        offsets=[index[j]+k[j]-1 for j in range(dim)]
        p=points[tuple(t%n for t in offsets)]
        d=np.minimum(d,sum((p[...,j]+offsets[j].astype('f')-xyz[j])**2 for j in range(dim)))
    return np.clip(np.sqrt(d),0.,1.)

def axis(n):
    return (np.arange(n,dtype='f')+.5)/n

xy=(axis(512),axis(512))
store('T_GateTurbulence',np.stack([fbm(xy,8,6),fbm(xy,16,5),cells(xy,8),fbm(xy,4,7)],-1))

# A 128 x 128 x 64 field of cumulus. Axes are z, y, x.
grid=(axis(64),axis(128),axis(128))
height=grid[0][:,None,None]
base=fbm(grid,3,5)
body=cells(grid,4)
ridge=cells(grid,9)
detail=fbm(grid,9,4)
billow=1.-(.69*body+.31*ridge)
shape=.64*base+.36*billow + .16*(detail-.5)
# The bottom is flatter than the convective towers above it.
dens=np.clip((shape-.343-np.maximum(height-.318,0)*.517-np.maximum(.239-height,0)*1.93)*5.8,0.,1.)
sunlight=np.zeros_like(dens)
up=np.zeros_like(dens)
for k in range(1,30):
    # The light arrives from increasing X and Z. Integrate along the slanted ray.
    sunlight[:-k]+=np.roll(dens[k:],-k*2,axis=2)*.197
    up[:-k]+=dens[k:]*.134
rays=np.exp(-sunlight)
ambient=np.exp(-up)
data=np.stack((dens,rays,ambient,detail),-1)
atlas=data.reshape(8,8,128,128,4).transpose(0,2,1,3,4).reshape(1024,1024,4)
store('T_GateCumulusSlices',atlas)