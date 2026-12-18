"""Unreal Editor Python commandlet. Bootstraps missing /ArcAim/Rifle content only."""
from pathlib import Path
import unreal as ue

root=Path(__file__).resolve().parents[1]/'Intermediate'/'Rifle'
folder='/ArcAim/Rifle'
assets=ue.get_editor_subsystem(ue.EditorAssetSubsystem)
tools=ue.AssetToolsHelpers.get_asset_tools()
mel=ue.MaterialEditingLibrary
mp=ue.MaterialProperty
assets.make_directory(folder)
ue.AssetRegistryHelpers.get_asset_registry().scan_paths_synchronous([folder],True)

def require(value,label):
    if not value: raise RuntimeError(str(label))
    return value
def save(obj):
    require(assets.save_loaded_asset(obj,False),obj)
    return obj
def load(name,ext):
    path=folder+'/'+name
    if assets.does_asset_exist(path): return require(assets.load_asset(path),path)
    task=ue.AssetImportTask()
    for k,v in dict(filename=str(root/(name+ext)),destination_path=folder,
                    destination_name=name,automated=True,save=False).items():
        task.set_editor_property(k,v)
    if ext=='.fbx':
        opts=ue.FbxImportUI()
        for k,v in dict(import_as_skeletal=False,import_mesh=True,import_materials=False,
                         import_textures=False,import_animations=False,
                         mesh_type_to_import=ue.FBXImportType.FBXIT_STATIC_MESH,
                         automated_import_should_detect_type=False).items():
            opts.set_editor_property(k,v)
        data=opts.get_editor_property('static_mesh_import_data')
        for k,v in dict(combine_meshes=True,convert_scene_unit=True,auto_generate_collision=False,
                        generate_lightmap_u_vs=False,
                        normal_import_method=ue.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS_AND_TANGENTS).items():
            data.set_editor_property(k,v)
        task.set_editor_property('options',opts)
    tools.import_asset_tasks([task])
    return require(assets.load_asset(path),path)
def texture(name,compression,srgb):
    exists=assets.does_asset_exist(folder+'/'+name)
    tex=load(name,'.png')
    if exists: return tex
    tex.set_editor_property('compression_settings',compression)
    tex.set_editor_property('srgb',srgb)
    if name=='T_ArcNormal':tex.set_editor_property('flip_green_channel',True)
    return save(tex)
def material(name,rgb=None,metal=0.,rough=.66):
    path=folder+'/M_Arc'+name
    if assets.does_asset_exist(path):return require(assets.load_asset(path),path)
    mat=require(tools.create_asset('M_Arc'+name,folder,ue.Material,ue.MaterialFactoryNew()),name)
    def connect(node,channel,prop):
        require(mel.connect_material_property(node,channel,prop),prop)
    if rgb is not None:
        node=mel.create_material_expression(mat,ue.MaterialExpressionConstant3Vector,-390,-110)
        node.set_editor_property('constant',ue.LinearColor(*rgb,1))
        connect(node,'',mp.MP_BASE_COLOR)
        for y,value,prop in ((100,metal,mp.MP_METALLIC),(245,rough,mp.MP_ROUGHNESS)):
            node=mel.create_material_expression(mat,ue.MaterialExpressionConstant,-390,y)
            node.set_editor_property('r',value)
            connect(node,'',prop)
    else:
        for y,tex,kind,links in maps:
            node=mel.create_material_expression(mat,ue.MaterialExpressionTextureSample,-740,y)
            node.set_editor_property('texture',tex)
            node.set_editor_property('sampler_type',kind)
            for channel,prop in links:
                if prop==mp.MP_BASE_COLOR:
                    # Keep the sights legible under bright indoor lights.
                    tint=mel.create_material_expression(mat,ue.MaterialExpressionMultiply,-340,y)
                    tint.set_editor_property('const_b',.48)
                    require(mel.connect_material_expressions(node,channel,tint,'A'),'finish')
                    connect(tint,'',prop)
                elif prop==mp.MP_ROUGHNESS:
                    minimum=mel.create_material_expression(mat,ue.MaterialExpressionMax,-340,y)
                    minimum.set_editor_property('const_b',.39)
                    require(mel.connect_material_expressions(node,channel,minimum,'A'),'roughness')
                    connect(minimum,'',prop)
                else: connect(node,channel,prop)
    mel.recompile_material(mat)
    return save(mat)

tc=ue.TextureCompressionSettings
st=ue.MaterialSamplerType
maps=[
    (-350,texture('T_ArcColor',tc.TC_DEFAULT,True),st.SAMPLERTYPE_COLOR,[('RGB',mp.MP_BASE_COLOR)]),
    (0,texture('T_ArcORM',tc.TC_MASKS,False),st.SAMPLERTYPE_MASKS,
     [('R',mp.MP_AMBIENT_OCCLUSION),('G',mp.MP_ROUGHNESS),('B',mp.MP_METALLIC)]),
    (350,texture('T_ArcNormal',tc.TC_NORMALMAP,False),st.SAMPLERTYPE_NORMAL,[('RGB',mp.MP_NORMAL)])]
palette={'Rifle':material('Rifle'),'Brass':material('Brass',(.39,.19,.044),.8,.36),
         'Textile':material('Textile',(.023,.026,.033)),'Grip':material('Grip',(.008,.009,.012),.03,.45),
         'Strap':material('Strap',(.049,.034,.021))}
exists=assets.does_asset_exist(folder+'/SM_ArcRifle')
mesh=load('SM_ArcRifle','.fbx')
if not exists:
    for i,slot in enumerate(mesh.get_editor_property('static_materials')):
        name=str(slot.get_editor_property('material_slot_name'))
        mesh.set_material(i,palette[name])
    save(mesh)
bounds=mesh.get_bounds()
ue.log('ARC_RIFLE_IMPORTED '+str(bounds))
require(abs(bounds.origin.x+bounds.box_extent.x-88.2)<.2,'muzzle position')
