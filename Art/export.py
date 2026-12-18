"""Run in Blender 5.2 to unpack the editable rifle and export the static viewmodel."""
import bpy
from pathlib import Path
import sys
import json
import struct
from mathutils import Matrix

art=Path(__file__).resolve().parent
sys.path.insert(0,str(art))
sys.dont_write_bytecode=True
from gauntlet import generate
out=art.parent/'Intermediate'/'Rifle'
out.mkdir(parents=True, exist_ok=True)
glb=art/'ArcRifle.glb'
data=glb.read_bytes()
length=struct.unpack_from('<I',data,12)[0]
doc=json.loads(data[20:20+length])
for name,image in zip(('T_ArcColor','T_ArcORM','T_ArcNormal'),doc['images']):
    info=doc['bufferViews'][image['bufferView']]
    start=28+length+info.get('byteOffset',0)
    (out/(name+'.png')).write_bytes(data[start:start+info['byteLength']])
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.context.scene.unit_settings.system='METRIC'
bpy.ops.import_scene.gltf(filepath=str(glb))
bpy.context.view_layer.update()
parts=[obj for obj in bpy.context.scene.objects if obj.type=='MESH']
# In Blender forward is +X, right is -Y. Unreal mirrors Y during FBX import.
for obj in parts:
    obj.data.transform(Matrix.Rotation(-1.5707963267948966,4,'Z') @ obj.matrix_world)
    obj.parent=None
    obj.matrix_world=Matrix.Identity(4)
    for mat in obj.data.materials:
        mat.name='Brass' if mat.name=='Brass' else 'Rifle'
v,idx=generate()
mesh=bpy.data.meshes.new('Glove')
mesh.from_pydata([(-float(z),-float(x),float(y)) for x,y,z in v[:,:3]],[],idx.reshape(-1,3).tolist())
mesh.update()
for part in ('Textile','Grip','Strap','Brass'):
    mesh.materials.append(bpy.data.materials.get(part) or bpy.data.materials.new(part))
uv=mesh.uv_layers.new(name='UVMap')
cap_normals={}
for p in mesh.polygons:
    # End caps occupy a single ring. Give each a planar chart instead of the
    # side strip's constant V, which would collapse the tangent basis in UE.
    cap=len({v[i,7] for i in p.vertices})==1
    p.use_smooth=not cap
    p.material_index=int(v[p.vertices[0],16])-4
    for i in p.loop_indices:
        u,w=v[mesh.loops[i].vertex_index,6:8]
        uv.data[i].uv=(float(u),float(w)*.01)
        if cap:
            uv.data[i].uv=((.1,.1),(.9,.1),(.5,.9))[i-p.loop_start]
            cap_normals[i]=tuple(p.normal)
normals=[(-float(z),-float(x),float(y)) for x,y,z in v[:,3:6]]
mesh.normals_split_custom_set([cap_normals.get(i,normals[loop.vertex_index]) for i,loop in enumerate(mesh.loops)])
hand=bpy.data.objects.new('Glove',mesh)
bpy.context.scene.collection.objects.link(hand)
bpy.ops.object.select_all(action='DESELECT')
for obj in parts+[hand]: obj.select_set(True)
bpy.context.view_layer.objects.active=parts[0]
bpy.ops.object.join()
model=bpy.context.object
model.name=model.data.name='SM_ArcRifle'
# A few original UV slivers have no area. Open their shortest side by one
# texel for a stable tangent frame without changing the silhouette.
uv=model.data.uv_layers.active.data
from mathutils import Vector
for face in model.data.polygons:
    ids=list(face.loop_indices)
    a,b,c=[uv[i].uv.copy() for i in ids]
    if abs((b-a).cross(c-a))>1.e-10: continue
    i,j,k=max(((0,1,2),(1,2,0),(2,0,1)),key=lambda p: (uv[ids[p[0]]].uv-uv[ids[p[1]]].uv).length)
    along=uv[ids[j]].uv-uv[ids[i]].uv
    if along.length<.0005:
        along=Vector((.001,0))
        uv[ids[j]].uv=uv[ids[i]].uv+along
    uv[ids[k]].uv+=Vector((-along.y,along.x)).normalized()*.0006
print('MESH',model.dimensions[:],len(model.data.polygons),[m.name for m in model.data.materials])
assert abs(max(v.co.x for v in model.data.vertices)-.882)<1.e-4
bpy.ops.export_scene.fbx(filepath=str(out/'SM_ArcRifle.fbx'),use_selection=True,object_types={'MESH'},
    add_leaf_bones=False,bake_anim=False,apply_unit_scale=True,apply_scale_options='FBX_SCALE_UNITS',
    axis_forward='-Y',axis_up='Z',mesh_smooth_type='FACE',use_custom_props=False,use_tspace=True)
