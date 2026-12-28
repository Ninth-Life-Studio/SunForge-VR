"""Blender 5.2, background, factory startup. Build both castings in centimetres.

The upright column is only a mould for the feet and for the ambient bake.
All dimensions here are in the column frame: X towards the steps, Y towards
the gate, Z up from the plinth. Keep in sync with SunForgeGateSteps.cpp.
"""
from pathlib import Path
from math import cos, sin, tau, pi, sqrt
from random import Random
import bpy
import bmesh
from mathutils import Vector as V
from mathutils.bvhtree import BVHTree

art = Path(__file__).resolve().parents[3] / 'ArtDelivery/Scenes/Reality/Art'
source = art / "Source/GateDragon_01"
source.mkdir(exist_ok=True, parents=True)
(art / 'Models').mkdir(exist_ok=True, parents=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
scene.unit_settings.system = 'METRIC'
scene.unit_settings.scale_length = .01
X, Y, Z = (V(v) for v in ((1,0,0), (0,1,0), (0,0,1)))
# Linear base, blue green patina in recesses, burnished ridges.
BLACK = V((.012,.007,.006,.99))
DEEP = V((.055,.028,.014,.93))
OX = V((.078,.132,.109,.51))
BRONZE = V((.28,.14,.061,.74))
GOLD = V((.69,.387,.133,.95))
HIGH = V((1.,.695,.297,1.))
BONE = V((.99,.809,.51,1.))
rng = Random(106)
verts, faces, tints = [], [], []
engraving = {}


def point(pos, col):
    verts.append(pos.copy())
    tints.append(col.copy())
    return len(verts)-1


def bridge(a,b,closed=True):
    for j in range(0 if closed else 1,len(a)):
        faces.append((a[j-1],a[j],b[j],b[j-1]))


def close(rings):
    faces.append(tuple(reversed(rings[0])))
    faces.append(tuple(rings[-1]))
    for a,b in zip(rings,rings[1:]):
        bridge(a,b)


def proj(n,d):
    return (n-d.dot(n)*d).normalized()


def spline(path, res):
    p = [V(a) for a in path]
    nodes = []
    for i,(a,b) in enumerate(zip(p,p[1:])):
        da = (b-p[max(i-1,0)])*.5
        db = (p[min(i+2,len(p)-1)]-a)*.5
        for k in range(res):
            t = k/res
            nodes.append(a.lerp(b,t*t*(3-2*t))+t*(1-t)*((1-t)*da-t*db))
    return nodes+[p[-1]]


def cast(path, base=BRONZE, rim=GOLD, n=8, res=2, wide=Z, flat=1., reed=0.):
    # Path is a sequence of centres and local radii. Parallel transport
    # the oval section to keep ridges continuous on tight returning curls.
    nodes = spline(path,res)
    rings = []
    for i,p in enumerate(nodes):
        d = (nodes[min(i+1,len(nodes)-1)].xyz-nodes[max(0,i-1)].xyz).normalized()
        if abs(d.dot(wide))>.998:
            wide = X if abs(d.x)<.8 else Y
        wide = proj(wide,d)
        thin = d.cross(wide)
        u = i/(len(nodes)-1)
        ring = []
        for j in range(n):
            a = tau*j/n
            edge = abs(cos(a))**5
            rib = max(cos(a*4),0.)
            r = max(p.w,.046)*(1.+reed*rib)
            color = base.lerp(rim,min(1., .10+.51*edge+.49*reed*4*rib+.35*u**3))
            ring.append(point(p.xyz+r*(cos(a)*wide+flat*sin(a)*thin),color))
            if reed>=.14:
                engraving[ring[-1]] = (-5.-u,-1.-cos(a))
        rings.append(ring)
    close(rings)


def ell(c,axis,other,size,base,top=None,n=10,m=6):
    tangent = axis.normalized()
    second = proj(other,tangent)
    outward = tangent.cross(second)
    rings = []
    for i in range(m+1):
        a = (i/m-.5)*(pi-.08)
        col = base.lerp(top or base,max(0.,sin(a)))
        rings.append([point(c+cos(a)*(size[0]*tangent*cos(tau*j/n)+
                         size[1]*second*sin(tau*j/n))+size[2]*outward*sin(a),col) for j in range(n)])
    close(rings)


def radial(a):
    return X*sin(a)+Y*cos(a)


def shaft(h):
    return 27.8-.011*(h-76)-.019*max(0.,h-139)


def coil(t):
    a = .68+1.95*tau*(t-1.)+.15*sin(12.*t)
    h = 76+141*t+3*sin(5*pi*t)+7*max(0.,(t-.89)/.11)**2
    r = (.74+9.45*min(1.,max(0.,t/.204))**.74+1.9*t+.68*sin(23*t))
    axis = radial(a)
    core = shaft(h)+r*.88+.84*sin(14*t)+9*max(0.,(t-.85)/.15)**2
    return axis*core+Z*h,r,axis


def frame(t):
    p,r,normal = coil(t)
    d = (coil(t+.0002)[0]-coil(t-.0002)[0]).normalized()
    out = proj(normal,d)
    return p,r,out,d.cross(out),d


def hide(t,u,lift=0.):
    p,r,out,up,d = frame(t)
    return p+(r+lift)*(cos(u)*out+sin(u)*up)


def body():
    rings = []
    for k in range(155):
        t = k/154
        rings.append([point(hide(t,i*tau/16.),DEEP.lerp(OX,.5+.3*sin(i*3+37*t))) for i in range(16)])
    close(rings)
    # Lamellae are cupped and undercut, with the tips free of the hide.
    # A broad row of ventral plates gives the coil a second readable edge.
    rows = 53
    for i in range(1,rows):
        for j in range(-3,5):
            t = (i+.5*(j%2))/rows
            u = .399*j
            belly = j==-3
            if belly:
                u = -1.49
            w = .535 if belly else .251
            sz = min(1.,t*6.)
            tone = BRONZE.lerp(GOLD,rng.uniform(.15,.49)) if belly else OX.lerp(GOLD,rng.uniform(.15,.45))
            ribs = []
            for k in range(4):
                v = (-.52,-.415,-.15,.70)[k]
                relief = (.08,1.12,.68,-.44)[k]
                row = []
                for q in (-1.,-.61,0.,.61,1.):
                    a = t+(v+q*q*(.14 if belly else .438))/rows
                    b = u+w*q*(.81 if k==0 else 1.)
                    color = (DEEP,HIGH,tone,OX)[k]
                    if k==2 and abs(q)>.9:
                        color = BRONZE
                    row.append(point(hide(a,b,sz*(relief+.45*(1.-q*q))),color))
                    engraving[row[-1]] = (-3.-(v+.52)/1.22,-1.-q)
                ribs.append(row)
            # ring at increasing u, path at increasing t (outward normal)
            for a,b in zip(ribs,ribs[1:]):
                bridge(a,b,False)
    for k in range(31):
        t = .115+k*.027
        p,r,out,up,d = frame(t)
        dorsal = (.36*out+.94*up).normalized()
        l = r*(.95+.25*cos(k*2.7))
        def spike(s,h,w):
            return (*(p+d*r*s+dorsal*(r*.71+l*h)),w*r)
        cast([spike(.26,.0,.35),spike(.0,.43,.27),spike(-.46,.69,.135),
              spike(-.78,.73,.067),spike(-.97,.93,.006)], BRONZE,HIGH,7,2,d,.52,.115)
    # Split flame at the root of the tail.
    for j in range(5):
        f = (j-2)/2
        path = []
        for k,(t,r) in enumerate(((.132,2.),(.098,3.8),(.067,3.1),(.037,2.),(.016,1.3),(-.01,.07))):
            t += abs(f)*.027*k/5
            p,rad,out,up,d = frame(t)
            path.append((*(p+out*(rad*.55+1.6)+up*(f*(2+k*1.72)+2.68*sin(1.8*k))),r))
        cast(path,BRONZE,HIGH,9,3,Z,.52,.22)


def limb(t):
    # Joint chain down from the shoulder to the flexed carpus. The pads
    # and recurved talons follow the same circular mould as the shaft.
    p,r,normal = coil(t)
    a0 = .68+1.95*tau*(t-1.)+.15*sin(12*t)
    f = 1. if t>.55 else .84
    h0 = p.z
    def hand(a,h,dr):
        if t<.26:
            h += 10.*min(1.,abs(h)/16.)
        if t<.55:
            # Haunches fold at the hock. Angle the rear feet down and set
            # them below the elbow, further around the pillar.
            h -= 13.*max(0.,a-.12)
            a -= .17*min(1.,abs(h)/14.)
        elif a>.2:
            h += 5.*(a-.2)
        z = h0+h*f
        return radial(a0+a*f)*(shaft(z)+dr*f)+Z*z
    def fore(path,*args):
        cast([(*hand(a,h,dr),w*f) for a,h,dr,w in path],*args)
    fore([(.0,1.,11,7.),(.135,-6,14,8.2),(.136,-12,16,6.7),
          (-.14,-21,16,5.2),(-.11,-24,16,5.7),(.133,-26,14,5.2),
          (.49,-24,10,3.75),(.69,-21,6,4.4),(.76,-20,4.5,4.)],BRONZE,GOLD,12,3,Z,.96,.07)
    for j in range(3):
        c = j-1
        fore([(-.08,-20,15,4.),(-.26,-23-c*3,19,2.72),(-.46,-20-c*4,18,2.1),
              (-.65,-22-c*5,16,1.23),(-.87,-18-c*6.5,14,.06)],BRONZE,HIGH,8,2,Z,.55,.17)
    for j in range(4):
        y = (j-1.5)
        a = .985-.107*y*y
        h = -19.+y*6.7
        fore([(.62,-21,6,3.35),(.78,-20+y*3,5,2.7),(a,h,4,2.22),
              (a+.103,h+1.,3.7,2.54),(a+.163,h+.23,3.1,1.54)],OX,GOLD,8,2,Z,.94,.12)
        fore([(a+.14,h+.48,3.56,1.63),(a+.24,h-.16,3.44,1.43),
              (a+.286,h-1.91,2.03,.94),(a+.27,h-4.08,-.46,.045)],GOLD,BONE,7,2)
    # Short shield-shaped scutes follow the convex side of the forearm.
    for i in range(5):
        a = -.02+.112*i
        h = -25.9+i*.51
        dr = 21.18-i*1.39
        fore([(a-.091,h,dr-.85,1.81),(a-.02,h,dr-.24,3.78-i*.16),
              (a+.065,h+.3,dr,.18)],BRONZE,HIGH,8,2,Z,.39,.16)


def head():
    base = coil(1.)[0]+V((.5,.7,-1.))
    fw = V((.871,.491,-.269)).normalized()
    cheek = Z.cross(fw).normalized()
    up = fw.cross(cheek)
    def H(x,y,z):
        return base+fw*x+cheek*y+up*z
    def loft(slices,palette):
        rings = []
        for x,w,z0,z1 in slices:
            def power(a):
                return (1 if a>=0 else -1)*abs(a)**.79
            ring = []
            for j in range(16):
                a = j*tau/16
                z = power(sin(a))
                ring.append(point(H(x,power(cos(a))*w,z0+(z+1)*.5*(z1-z0)),
                                  palette[0].lerp(palette[1],(z+1)*.5)))
            rings.append(ring)
        close(rings)
    # Cheeks to nasal plane, with a pronounced stop under the eyebrows.
    loft([(-13,6,-6,8),(-9,12,-11,11),(-2,15,-12,14),(4,15,-10,14),
          (10,12,-5,11),(15,10,-3,7),(21,9,-3.5,6),(27,10,-4,7),
          (30,8,-3,6),(32,4,-2,4)],(DEEP,BRONZE.lerp(GOLD,.41)))
    loft([(-5,10,-11,-4),(5,12,-14,-4),(10,10,-17,-9),(16,8.9,-20,-14),
          (24,7.9,-21,-16),(27,6,-19,-14),(28,3,-17,-14)],(BRONZE,DEEP))
    loft([(2,10,-9,-1),(9,10,-11,-3),(16,8.7,-15,-9),(23,6,-16,-12),
          (26,4,-16,-13)],(BLACK,BLACK))
    for s in (-1,1):
        side = cheek*s
        def line(path,col=BRONZE,light=GOLD,n=8,m=2,wide=up,ratio=1,reed=0.):
            cast([(*H(x,s*y,z),w) for x,y,z,w in path],col,light,n,m,wide,ratio,reed)
        def oval(x,y,z,l,w,h,col,light,normal):
            normal = normal.normalized()
            vec = proj(fw if abs(normal.dot(fw))<.97 else side,normal)
            ell(H(x,s*y,z),vec,normal.cross(vec),(l,w,h),col,light,12,7)
        # Sockets, bulging eyes, fleck, and brows sweeping into the temples.
        nb = (side+fw*.56+up*.12).normalized()
        oval(9.45,11.7,5.,5.6,4.1,2.18,DEEP,BLACK,nb)
        oval(10.1,12.7,5.1,2.65,2.35,2.13,BRONZE,GOLD,nb)
        oval(11.63,14.,5.15,1.18,1.76,.6,DEEP,BLACK,nb)
        oval(11.76,14.69,5.87,.42,.43,.28,HIGH,BONE,nb)
        line([(16,8,5.5,.25),(13,12,3,.95),(9,14,2.46,1.09),
              (5,15,3,.68),(1,16,5,.07)],GOLD,HIGH)
        line([(15.5,5,6.5,.76),(13,10,7.8,2.16),(8,13.7,9.7,2.65),
              (3,15,12,2.44),(-2,15.6,16,1.46),(-4,16,21,.06)],BRONZE,HIGH,12,3,up,.76,.225)
        line([(13,7,8,.47),(8,10.5,11,1.68),(3,10.3,15,1.44),(1,11,20,.06)],GOLD,HIGH,8,3)
        line([(13,1.6,6.7,.24),(7,3.0,12.8,2.14),(-1,3.3,15,2.),(-9,1,17,.05)],BRONZE,GOLD,8,2,side,.75,.15)
        # Nose and swept upper lip.
        nose = (fw*.86+side*.68+up*.33).normalized()
        oval(28,5.56,3.2,5.,4.13,3.02,BRONZE,GOLD,nose)
        oval(29.83,7.33,4.62,2.55,1.46,1.12,DEEP,BLACK,nose)
        line([(26,9,4,.56),(27.5,8.79,6.3,.86),(30,7,6.96,.98),
              (32,4.14,5,.85),(31.5,3.1,1,.32)],GOLD,HIGH)
        line([(32,-.55,-1,1.02),(31,6,-2,1.32),(28,9,-3,1.58),(23,10,-2.,1.4),
              (17,11.3,.55,1.78),(12,12.3,.0,1.95),(6,14,-1.7,1.63),
              (-1,16,1.,1.3),(-8,18,3,.13)],BRONZE,HIGH,9,3,up,.91,.159)
        line([(30,-.38,-2.8,.63),(27,8,-4.54,1.01),(19,9,-3,1.09),(12,11,-2.4,.92),
              (6,12,-5,.97),(12,10.4,-12,1.23),(20,8.5,-16,1.42),
              (26,6,-15.57,1.39),(28,-.3,-15.46,1.04)],GOLD,HIGH,8,3)
        # Hollow maw, curved canine pairs and saw teeth.
        for x in (13,17,21,26):
            length = 7.9 if x==26 else 2.85
            y = 9.92-x*.104
            line([(x,y,-2.5,1.88 if x==26 else 1.32),(x+.32,y+.32,-3.45-length*.41,1.08),
                  (x-length*.29,y,-3.-length,.065)],GOLD,BONE,7,2)
        line([(23,6,-16,1.79),(23.75,6.56,-13,1.22),(23.1,6.7,-10,.055)],GOLD,BONE)
        # Antlers with tines, a fluted base and tight longitudinal ridges.
        line([(1.,7.86,10.,5.),(-5.,10.,17.,4.25),(-12,12.,23.,3.36),
              (-23,15.,26.,2.73),(-30,16.45,33.,1.97),(-37,17.,35.,1.22),
              (-41,17.13,39.,.075)],BRONZE,HIGH,12,3,up,1.,.122)
        line([(-14.,12.,22.,3.2),(-18,12.5,28.,2.),(-20.,12.,34.9,1.15),(-24,11,38,.085)],GOLD,HIGH,9,3)
        line([(-4,9,14,3.1),(-7,9.8,19,2.4),(-6.,9,25,.082)],BRONZE,HIGH)
        line([(-2,10,8,2.68),(-7,16,10,4.),(-13.,21.,15.,2.8),
              (-21,22.,17.,.078)],BRONZE,GOLD,9,3,up,.49,.147)
        # Locks share roots along the cheek but split in profile and depth.
        for k in range(7):
            f = k-3
            z = f*4.08
            e = sin(k*2.4)
            l = 33+11*cos(f*.61)+3*e
            y = 14.48-abs(f)*1.11
            def lock(u,a,b,w):
                return (-2.-l*u,y+u*7+a,z+f*u*3.5+b+3*u,w)
            line([lock(-.1,-4,0,3.2),lock(.12,2,2,4.77),lock(.35,4,-1.,4.01),
                  lock(.58,2.,2+e,3.53),lock(.83,2+3*e,-1.3,1.96),lock(1,4,1.3+e,.056)],
                 OX.lerp(BRONZE,.58),HIGH,10,3,up,.69,.202)
            line([lock(.03,3,1,.31),lock(.21,5.5,1,1.12),lock(.35,6.86,-1,.89),
                  lock(.58,4.5,2+e,.75),lock(.83,2.52+3*e,-1.58,.06)],GOLD,HIGH,6,2)
        # Whiskers curl in front of, then out beyond, the beard.
        line([(25,9,1,1.06),(29,13,1.7,.91),(35,17,6.48,.75),
              (40,22,7.68,.68),(44,25,3,.64),(43,28,-4,.59),
              (37,31,-9,.49),(32,32,-13,.39),(30,33,-18,.04)],GOLD,HIGH,7,4)
        line([(7,14,-6,2.45),(1,17,-8,2.93),(-7,19,-7,1.91),
              (-16,21,-11,.91),(-21,22,-10,.11)],BRONZE,GOLD,9,2,up,.57,.182)
        for j in range(3):
            x = 26-j*5
            line([(x,3+j*2,-17+j,2.3),(x-1,4+j*2,-21+j,2.57),
                  (x-3,4+j*2,-25+1.6*j,1.69),(x-4-3*j,4+j*2,-30+j*3,.06)],
                 BRONZE,HIGH,9,2,fw,.73,.15)
    cast([(*H(26,0,-17),3.9),(*H(25,0,-24),3.23),(*H(23,0,-29),1.98),
          (*H(24,0,-34),.05)],BRONZE,HIGH,9,3,fw,.76,.17)


body()
for root in (.903,.647,.407,.167):
    limb(root)
head()


def make_cast():
    mesh = bpy.data.meshes.new("Chased bronze")
    mesh.from_pydata([(x,-y,z) for x,y,z in verts],[],[tuple(reversed(f)) for f in faces])
    mesh.materials.append(bpy.data.materials.new("GateStone"))
    mesh.update()
    for poly in mesh.polygons:
        poly.use_smooth = True
    obj = bpy.data.objects.new("Coiling dragon",mesh)
    scene.collection.objects.link(obj)
    # Contact bake against the casting itself plus the unexported shaft.
    points = [v.co.copy() for v in mesh.vertices]
    shells = [list(poly.vertices) for poly in mesh.polygons]
    idx = len(points)
    for z in (67,251):
        for j in range(40):
            a = j*tau/40
            points.append(V((shaft(z)*sin(a),shaft(z)*cos(a),z)))
    for j in range(40):
        a = idx+j
        b = idx+(j+1)%40
        shells.append([a,b,b+40,a+40])
    bvh = BVHTree.FromPolygons(points,shells)
    ao = []
    for v in mesh.vertices:
        n = v.normal
        if n.length<.1:
            n = Z
        x = n.orthogonal().normalized()
        y = n.cross(x)
        o = v.co+n*.075
        shadow = 0.
        for k in range(16):
            z = sqrt((k+.5)/16)
            a = 2.39996*k
            ray = (cos(a)*x+sin(a)*y)*sqrt(1.-z*z)+n*z
            distance = bvh.ray_cast(o,ray,18.)[3]
            if distance is not None:
                shadow += (1.-distance/18.)**1.36
        ao.append(.145+.855*(1.-shadow/16.)**1.57)
    for name in ('Weathering','Finish','SunBlock'):
        mesh.uv_layers.new(name=name)
    uv,finish,block = mesh.uv_layers
    colors = mesh.color_attributes.new(name='Patina', type='FLOAT_COLOR', domain='CORNER')
    mesh.color_attributes.active_color = colors
    for loop in mesh.loops:
        j = loop.index
        i = loop.vertex_index
        x,y,z = points[i]
        uv.data[j].uv = (.022*(x+y*.74),1.-.024*(z-y*.39))
        finish.data[j].uv = (tints[i].w,1.-ao[i])
        # Negative X reserves UV2 for chased bronze, outside the step shadow
        # encoding. Retain the polish separately from the baked occlusion.
        u,v = engraving.get(i,(-1.-tints[i].x,-ao[i]))
        block.data[j].uv = (u,1.-v)
        colors.data[j].color = (*(tints[i].xyz*ao[i]),1.)
    return obj


def publish(master,name,budget):
    obj = master.copy()
    obj.data = master.data.copy()
    scene.collection.objects.link(obj)
    obj.name = obj.data.name = name
    bpy.ops.object.select_all(action='DESELECT')
    bpy.context.view_layer.objects.active = obj
    obj.select_set(True)
    mod = obj.modifiers.new("Cast relief",'DECIMATE')
    mod.use_collapse_triangulate = True
    mod.ratio = min(1.,budget/len(obj.data.loop_triangles))
    bpy.ops.object.modifier_apply(modifier=mod.name)
    # Tiny closed strands may collapse to a pair of coincident, oppositely
    # wound triangles. Discard these before calculating the FBX normals.
    data = obj.data
    dead = [v.index for v in data.vertices if v.normal.length < .01]
    if dead:
        bm = bmesh.new()
        bm.from_mesh(data)
        bm.verts.ensure_lookup_table()
        bmesh.ops.delete(bm, geom=[bm.verts[j] for j in dead], context='VERTS')
        bm.to_mesh(data)
        bm.free()
        data.update()
    assert all(v.normal.length > .9 for v in data.vertices)
    # Reproject the patina after reduction. A single planar projection
    # stretches on the flanks and collapses on a few nearly edge-on faces.
    weathering = data.uv_layers[0].data
    for poly in data.polygons:
        axis = max(range(3),key=lambda j: abs(poly.normal[j]))
        for j in poly.loop_indices:
            p = data.vertices[data.loops[j].vertex_index].co
            weathering[j].uv = (.021*p[(axis+1)%3],1.-.021*p[(axis+2)%3])
    # A handful of collapsed, returning tips have opposite tangents on
    # either side of the same vertex. Split only the affected faces.
    for _ in range(4):
        data.calc_tangents(uvmap='Weathering')
        bad = {loop.index for loop in data.loops if loop.tangent.length<.1}
        data.free_tangents()
        if not bad:
            break
        for poly in data.polygons:
            if any(i in bad for i in poly.loop_indices):
                poly.use_smooth = False
        data.update()
    assert not bad, "Invalid tangent on a reduced strand"
    print(name, len(obj.data.loop_triangles),obj.dimensions,flush=True)
    bpy.ops.export_scene.fbx(filepath=str(art/'Models'/(name+'.fbx')),
            use_selection=True, axis_forward='-Y', axis_up='Z', apply_unit_scale=True,
            colors_type='LINEAR', mesh_smooth_type='FACE', use_triangles=True,
            use_tspace=True,bake_anim=False)
    obj.hide_set(True)


master = make_cast()
publish(master,'SM_GateDragon',22900)
publish(master,'SM_GateDragon_Far',4670)
bpy.context.view_layer.objects.active = master
master.select_set(True)
# The saved master opens on the model, with its vertex patina visible.
# In game M_GateStone supplies the final reflectance and engraving.
for item in bpy.context.scene.objects:
    item.hide_render = item != master
for area in bpy.context.screen.areas:
    if area.type != 'VIEW_3D':
        continue
    view = area.spaces.active
    view.overlay.show_overlays = False
    view.shading.color_type = 'VERTEX'
    view.shading.show_cavity = True
    view.shading.cavity_type = 'BOTH'
    view.shading.show_specular_highlight = True
    view.region_3d.view_location = V((8.,-6.,169.))
    view.region_3d.view_distance = 266.
    view.region_3d.view_rotation = V((-.145,1.,-.07)).to_track_quat('-Z','Y')
mat = master.data.materials[0]
mat.use_nodes = True
shader = next(n for n in mat.node_tree.nodes if n.type=='BSDF_PRINCIPLED')
shader.inputs['Metallic'].default_value = .72
shader.inputs['Roughness'].default_value = .43
attr = mat.node_tree.nodes.new('ShaderNodeVertexColor')
attr.layer_name = 'Patina'
attr.location = (shader.location.x-260,shader.location.y)
mat.node_tree.links.new(attr.outputs['Color'],shader.inputs['Base Color'])
scene.tool_settings.transform_pivot_point = 'MEDIAN_POINT'
bpy.context.preferences.filepaths.save_version = 0
bpy.ops.wm.save_as_mainfile(filepath=str(source/'Dragon.blend'))
