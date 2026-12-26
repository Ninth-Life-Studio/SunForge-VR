"""Project the two bronze castings and bake their surface-wave travel times.

Run with Python + NumPy. No external FBX SDK or Unreal session is required.
The FBX files are the shipped, pre-triangulated Blender exports. The ring is
mobile and is intentionally excluded. All distances below are centimetres.

Linear RGBA, top left origin, sample at (X+120)/240, (345-Z)/346:
  R  first arrival time, relative to the last point reached on the doors.
  G  fine response at ridges and incisions, for glints.
  B  front-most local Y encoded as (Y+20)/50.
  A  flow guide strength (1/255 for plain bronze, up to 1 for a strong guide).
"""

import heapq
import math
import struct
import zlib
from pathlib import Path

import numpy as np

ART = Path(__file__).resolve().parents[3] / "ArtDelivery/Scenes/Reality/Art"
N = 1024
DX, DZ = 240.0/N, 346.0/N
X = (np.arange(N)+.5)*DX - 120.
Z = 345. - (np.arange(N)+.5)*DZ
IMPACT = (-19., 107.866)


def read_leaf(side):
    """Read only the two arrays in a single-geometry FBX 7400 export."""
    raw = (ART / f"Models/SM_Reality_Gate{side}_01.fbx").read_bytes()
    if not raw.startswith(b"Kaydara FBX Binary") or struct.unpack_from("<I", raw, 23)[0] != 7400:
        raise ValueError("Re-export the door in the original FBX 7400 format")

    def array(name, code):
        tag = bytes([len(name)]) + name + code
        if raw.count(tag) != 1:
            raise ValueError(f"Expected one {name} array in {side}")
        at = raw.index(tag) + len(tag)
        length, packed, size = struct.unpack_from("<III", raw, at)
        data = raw[at+12:at+12+size]
        if packed == 1:
            data = zlib.decompress(data)
        elif packed != 0:
            raise ValueError("Unsupported FBX array compression")
        return np.frombuffer(data, dtype="<"+code.decode()).reshape(length)

    # Blender front -Y in metres to UE front +Y in centimetres.
    points = array(b"Vertices", b"d").reshape(-1, 3) * [100., -100., 100.]
    faces = array(b"PolygonVertexIndex", b"i").reshape(-1, 3).copy()
    if (faces[:,:2] < 0).any() or (faces[:,2] >= 0).any():
        raise ValueError(f"Triangulate the {side} casting before export")
    faces[:,2] = ~faces[:,2]
    if not (np.isclose(points[:,2].max(), 344., atol=.05)
            and np.isclose(np.abs(points[:,0]).max(), 118.8, atol=.05)):
        raise ValueError(f"Unexpected {side} door units or pivot")
    return points[faces]


def project():
    """Orthographic depth test, in the common assembly frame of both leaves."""
    depth = np.full((N,N), -np.inf, dtype=np.float32)
    for side in ("Left", "Right"):
        tris = read_leaf(side)
        u = (tris[:,:,0]+120.)/DX-.5
        v = (345.-tris[:,:,2])/DZ-.5
        y = tris[:,:,1]
        x0, x1 = np.ceil(u.min(1)).astype(int), np.floor(u.max(1)).astype(int)
        z0, z1 = np.ceil(v.min(1)).astype(int), np.floor(v.max(1)).astype(int)
        du, dv = u[:,1:]-u[:,:1], v[:,1:]-v[:,:1]
        det = du[:,0]*dv[:,1] - du[:,1]*dv[:,0]
        visible = (x1>=x0) & (z1>=z0) & (np.abs(det)>1.e-9)
        for i in np.flatnonzero(visible):
            p = np.arange(x0[i],x1[i]+1) - u[i,0]
            q = np.arange(z0[i],z1[i]+1)[:,None] - v[i,0]
            a = (p*dv[i,1]-q*du[i,1])/det[i]
            b = (q*du[i,0]-p*dv[i,0])/det[i]
            inside = (a>=-1.e-7) & (b>=-1.e-7) & (a+b<=1.0000001)
            height = y[i,0]+(y[i,1]-y[i,0])*a+(y[i,2]-y[i,0])*b
            target = depth[z0[i]:z1[i]+1,x0[i]:x1[i]+1]
            np.maximum(target, height, out=target, where=inside)

    # Extrapolate the tiny border for bilinear reads. Bridge the 6 mm seam
    # in depth only; crossing the joint carries a separate travel cost.
    covered = np.isfinite(depth)
    if covered.mean() < .97:
        raise ValueError("The projected leaves did not cover the expected area")
    rows = np.flatnonzero(covered.any(axis=1))
    for r in rows:
        ok = covered[r]
        depth[r,~ok] = np.interp(X[~ok], X[ok], depth[r,ok])
    depth[:rows[0]] = depth[rows[0]]
    depth[rows[-1]+1:] = depth[rows[-1]]
    print("Coverage %.3f%%, local Y %.2f .. %.2f cm" %
          (100.*covered.mean(), depth.min(), depth.max()), flush=True)
    return depth, covered


def blur(field, sigma):
    """Separable Gaussian measured in world units, not square texels."""
    for axis, pitch in ((1,DX),(0,DZ)):
        n = math.ceil(2.75*sigma/pitch)
        w = np.exp(-.5*(np.arange(-n,n+1)*pitch/sigma)**2)
        w = (w/w.sum()).astype(np.float32)
        a = np.pad(field, ((0,0),(n,n)) if axis else ((n,n),(0,0)), mode="edge")
        field = sum(k*(a[:,i:i+N] if axis else a[i:i+N,:]) for i,k in enumerate(w))
    return field


def engravings(y):
    # Glints follow the steepest bevels rather than the broad flat relief.
    smooth = blur(y,.19)
    dz, dx = np.gradient(smooth,DZ,DX)
    slope = np.hypot(dx,dz)
    fine = np.abs(y-blur(y,.41))
    response = 1.-np.exp(-1.38*slope-1.15*fine)
    # Both sides of a groove guide the travelling front. The concave side is
    # a faster path than the crest. Raised mass and climbing a relief have
    # distinct costs below, so crossing a stud and going around it differ.
    valley = blur(y,1.2)-smooth
    guide = 1.-np.exp(-2.65*np.maximum(valley,0.)-.55*np.maximum(-valley,0.)-1.1*slope)
    guide = np.clip(1.14*blur(guide,.27),0.,1.)
    return response, guide


def travel_costs(y, guide):
    """Build positive, symmetric edge times for the 16-neighbour stencil.

    A direction along an engraving sees little height variation and travels
    quickly. Crossing it pays for every height change, including short rises
    and falls within a knight's move. No step, seam or rivet is impassable.
    """
    slow = (1.-.78*guide)*(1.+.72*np.clip((y+1.7)/6.,0.,1.))
    half = [(1,0),(0,1),(1,1),(1,-1),(2,1),(2,-1),(1,2),(1,-2)]
    edges = []
    for du,dv in half:
        # Cost to go from each texel to its neighbour at (+du,+dv).
        def shift(a, u=du, v=dv):
            return np.roll(a, (-v,-u), axis=(0,1))

        run = math.hypot(du*DX,dv*DZ)
        end = shift(y)
        if max(abs(du),abs(dv)) == 2:
            # Bilinear midpoint for a two-pixel edge.
            def mid(a):
                return .5*(shift(a,du//2,dv//2)+shift(a,du-du//2,dv-dv//2))

            crest = mid(y)
            climb = np.abs(crest-y)+np.abs(end-crest)
            resist = (slow+2.*mid(slow)+shift(slow))*.25
        else:
            climb = np.abs(end-y)
            resist = (slow+shift(slow))*.5
        # Extra travel in the thickness direction bends the wave around
        # protruding elements while preserving a finite arrival on their tops.
        cost = np.hypot(run*resist,1.32*climb) + .21*climb
        if du:
            cost[:,N//2-du:N//2] += 1.85
            cost[:,-du:] = np.inf
        if dv>0:
            cost[-dv:] = np.inf
        if dv<0:
            cost[:-dv] = np.inf
        stride = dv*N+du
        edges.append((stride,memoryview(cost.ravel())))
        edges.append((-stride,memoryview(shift(cost,-du,-dv).ravel())))
    return edges


def arrival(y, guide):
    edges = travel_costs(y, guide)
    # A short contact patch follows the curvature of the bottom of the ring.
    # The centre hits first, then adjacent points couple into the strike pad.
    seeds = []
    for offset in np.linspace(-1.65,1.65,15):
        x = IMPACT[0]+offset
        z = IMPACT[1]+12.7-math.sqrt(12.7**2-offset**2)
        index = int((345.-z)/DZ)*N + int((x+120.)/DX)
        seeds.append((.22*abs(offset),index))
    values = np.full(N*N,np.inf)
    time = memoryview(values)
    queue = []
    for t,i in seeds:
        if t<time[i]:
            time[i] = t
            heapq.heappush(queue,(t,i))
    pop, push = heapq.heappop, heapq.heappush
    while queue:
        t,i = pop(queue)
        if t!=time[i]:
            continue
        for step,cost in edges:
            new = t + cost[i]
            # Cost is infinite on out-of-domain links, test it before access.
            j = i + step
            if new<math.inf and new<time[j]:
                time[j] = new
                push(queue,(new,j))
    result = values.reshape(N,N)
    if not np.isfinite(result).all():
        raise ValueError("Disconnected surface")
    return result


def bake():
    height, surface = project()
    response, guide = engravings(height)
    time = arrival(height,guide)
    duration = time[surface].max()
    print("Effective distance %.2f cm" % duration)
    for x,z in [IMPACT,(19,108),(0,239),(-90,108),(52,152),(110,325)]:
        r,c = int((345.-z)/DZ), int((120.+x)/DX)
        print("X %7.2f Z %7.2f  R %.4f  Y %6.2f" % (x,z,time[r,c]/duration,height[r,c]))

    rgba = np.stack([time/duration,response,(height+20.)/50.,guide],axis=-1)
    out = np.rint(np.clip(rgba,0.,1.)*255.).astype(np.uint8)
    out[:,:,3] = np.maximum(out[:,:,3],1)
    header = struct.pack("<BBBHHBHHHHBB",0,0,2,0,0,0,0,0,N,N,32,40)
    path = ART / "Textures/T_GateEcho.tga"
    path.write_bytes(header + out[:,:,[2,1,0,3]].tobytes())
    print(path)


if __name__ == "__main__":
    bake()
