import unreal, os, glob
EAL = unreal.EditorAssetLibrary; MEL = unreal.MaterialEditingLibrary; P = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()); AT = unreal.AssetToolsHelpers.get_asset_tools()
def log(*a): unreal.log('ALTPY ' + ' '.join(map(str, a)))
def bring(files, dest):
    ts = []
    for f, n in files: t = unreal.AssetImportTask(); t.filename = f; t.destination_path = dest; t.destination_name = n; t.automated = True; t.save = True; t.replace_existing = True; ts.append(t)
    AT.import_asset_tasks(ts)
def texture(path, kind, size=0, flip=False):
    t = EAL.load_asset(path); C = unreal.TextureCompressionSettings
    t.set_editor_property('srgb', kind == 'C'); t.set_editor_property('compression_settings', dict(C=C.TC_DEFAULT, M=C.TC_MASKS, N=C.TC_NORMALMAP)[kind]); t.set_editor_property('flip_green_channel', flip)
    if size: t.set_editor_property('max_texture_size', size)
    EAL.save_loaded_asset(t); return t
def material(path):
    if EAL.does_asset_exist(path): m = EAL.load_asset(path); MEL.delete_all_material_expressions(m); return m
    d, n = path.rsplit('/', 1); return AT.create_asset(n, d, unreal.Material, unreal.MaterialFactoryNew())
def instance(path, parent):
    m = EAL.load_asset(path) if EAL.does_asset_exist(path) else AT.create_asset(path.rsplit('/', 1)[1], path.rsplit('/', 1)[0], unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew()); MEL.set_material_instance_parent(m, parent); return m
def made(o, **kw):
    for k, v in kw.items(): o.set_editor_property(k, v)
    return o
class Graph:
    """Small helper to lay out a material: every call returns a node."""
    def __init__(s, m): s.m = m; s.n = 0
    def node(s, cls, **kw):
        s.n += 1; e = MEL.create_material_expression(s.m, getattr(unreal, 'MaterialExpression'+cls), -300*(s.n % 6)-300, 130*s.n)
        for k, v in kw.items(): e.set_editor_property(k, v)
        return e
    def scalar(s, n, v): return s.node('ScalarParameter', parameter_name=n, default_value=v)
    def vector(s, n, v): return s.node('VectorParameter', parameter_name=n, default_value=unreal.LinearColor(*v))
    def tex(s, path, normal=False): return s.node('TextureObject', texture=EAL.load_asset(path), sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL if normal else unreal.MaterialSamplerType.SAMPLERTYPE_COLOR if EAL.load_asset(path).srgb else unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)
    def link(s, a, b, pin='', out=''): 
        if not MEL.connect_material_expressions(a, out, b, pin): log('LINK FAILED', a.get_class().get_name(), out, '->', b.get_class().get_name(), pin)
    def code(s, src, inputs, out=3, extra=()):
        T = unreal.CustomMaterialOutputType; t = {1: T.CMOT_FLOAT1, 2: T.CMOT_FLOAT2, 3: T.CMOT_FLOAT3, 4: T.CMOT_FLOAT4}; e = s.node('Custom', code=src, output_type=t[out], description='alt')
        e.set_editor_property('inputs', [made(unreal.CustomInput(), input_name=k) for k in inputs])
        if extra: e.set_editor_property('additional_outputs', [made(unreal.CustomOutput(), output_name=k, output_type=t[n]) for k, n in extra])
        for k, v in inputs.items(): a, o = v if isinstance(v, tuple) else (v, ''); s.link(a, e, k, o)
        return e
    def out(s, a, prop, o=''): 
        if not MEL.connect_material_property(a, o, getattr(unreal.MaterialProperty, 'MP_'+prop)): log('OUT FAILED', prop, o)
    def done(s): MEL.recompile_material(s.m); EAL.save_loaded_asset(s.m)
