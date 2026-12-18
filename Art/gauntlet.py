"""Original Arc support glove. Curved shell sections, molded guards and knitted cuff."""
import numpy as np

def unit(q):
    return q / np.maximum(np.linalg.norm(q,axis=-1,keepdims=True),1.e-10)

def generate():
    verts=[]; inds=[]
    joint=5
    # Rings around a smoothly interpolated centerline. Distances are mm in rig scale.
    def tube(keys,mat,steps=3,sides=20,ref=(0,0,1),power=1.0):
        k=np.array(keys,dtype=float)
        controls=np.vstack((2*k[0]-k[1],k,2*k[-1]-k[-2]))
        samples=[]
        for i in range(len(k)-1):
            a,b,c,d=controls[i:i+4]
            for t in np.arange(steps)/steps:
                samples.append(b+.5*t*((c-a)+t*((2*a-5*b+4*c-d)+t*(-a+3*b-3*c+d))))
        rings=np.array(samples+[k[-1]])
        centers=rings[:,:3]
        direction=unit(np.gradient(centers,axis=0))
        u=unit(np.cross(direction,ref))
        w=np.cross(direction,u)
        angle=np.arange(sides)*2*np.pi/sides
        def rounded(x):return np.sign(x)*np.abs(x)**power
        points=(centers[:,None,:]+(u*rings[:,3:4])[:,None,:]*rounded(np.cos(angle))[None,:,None]
                +(w*rings[:,4:5])[:,None,:]*rounded(np.sin(angle))[None,:,None])
        normals=unit(np.cross(np.roll(points,-1,axis=1)-np.roll(points,1,axis=1),np.gradient(points,axis=0)))
        length=np.r_[0,np.cumsum(np.linalg.norm(np.diff(centers,axis=0),axis=1))]
        base=len(verts)
        for i in range(len(points)):
            for j in range(sides+1):
                h=j%sides
                verts.append([*points[i,h]*.001,*normals[i,h],j/sides,length[i],joint,0,0,0,1,0,0,0,mat])
                if i and j:
                    r=base+i*(sides+1)+j
                    inds.extend([r-sides-2,r-sides-1,r,r-sides-2,r,r-1])
        for i in [0,len(points)-1]:
            a=base+i*(sides+1)
            for j in range(1,sides-1):inds.extend([a,a+j,a+j+1] if i else [a,a+j+1,a+j])

    # A forearm, with stitched textile cuff, binding and double low rubber ribs.
    wrist=np.array([-79.,-92.,-344.])
    axis=unit(np.array([.70,.72,-.54]))
    def cuff(rings,mat,steps=2):
        tube([[*(wrist+axis*t),r,.93*r] for t,r in rings],mat,steps,32,power=.88)
    cuff([(-355,78),(-225,71),(-135,60),(-110,61),(-102,59),(-98,57),(-69,54),(-33,51),(-16,48),(4,43),(24,33)],4)
    cuff([(-99,56),(-94,59),(-89,59.5),(-55,55),(-52,53),(-48,50)],6)
    for a,r in ((-93,59),(-56,55),(-30,51),(-24,50)):
        cuff([(a-2,r-1),(a,r+1),(a+1.4,r+1),(a+3,r-1)],5)
    cuff([(-21,48),(-17,52),(-12,52),(7,49),(12,47),(16,42)],5)
    cuff([(-13,51),(-11,52),(-9,52),(-7,51)],7)
    # Palm and padded thenar muscle. The heel joins the wrist on the camera side.
    joint=4
    tube([(-92,-106,-333,31,36),(-77,-88,-345,41,43),(-60,-70,-368,38,49),
          (-35,-58,-390,32,53),(-5,-54,-406,23,54),(16,-52,-411,17,49),(25,-50,-415,8,39)],4,4,32,power=.86)
    tube([(-77,-85,-359,30,31),(-62,-65,-370,33,39),(-53,-49,-388,28,33),
          (-48,-32,-404,21,26),(-45,-23,-417,15,17)],5,4,28)
    # The thumb angles along the handguard. Index to little finger wrap the opposite side.
    tube([(-53,-47,-391,21,21),(-49,-25,-407,21,19),(-46,-10,-425,18,17),
          (-43,-3,-443,16,16),(-40,1,-461,15,15),(-38,1,-472,12,12),(-37,0,-478,5,6),(-37,0,-479,1,1)],4,3,24,ref=(1,0,0))
    tube([(-53,-22,-409,10,9),(-57,-13,-423,11,9),(-55,-9,-432,10,8),(-54,-7,-437,6,4)],5,3,16,ref=(1,0,0))
    tube([(-51,-5,-442,7,6),(-51,0,-453,10,7),(-49,1,-465,9,6),(-44,1,-474,5,4)],5,3,16,ref=(1,0,0))
    for i in range(4):
        z=-450+i*26
        y=9-3*i
        tube([(1,-56,z+1,17,14),(23,-51,z,16,14),(39,-42,z,15,13),(44,-25,z,13,13),
              (43,y-12,z,13,12),(38,y-2,z-1,12,12),(29,y+1,z-1,8,9),(26,y+1,z-1,3,4)],4,3,16)
        tube([(44,-36,z,7,10),(48,-27,z,8,11),(49,-18,z,6,10),(48,-15,z,4,7)],5,2,12)
    return np.array(verts,dtype='<f4'),np.array(inds,dtype='<u4')
