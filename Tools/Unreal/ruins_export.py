"""Runs inside the owner's Dark Ruins project (Tools/ruins_python.sh) and only reads it. Writes every mesh, light and decal of the Main Corridor and the Cave to ArtSource/Ruins/section.json, with the list of files they need."""
import unreal, json, os, collections
OUT = os.path.abspath(os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), '..', 'ArtSource', 'Ruins', 'section.json')); EAL = unreal.EditorAssetLibrary
LO, HI = (600, -5500, 300), (10200, 3600, 9000) # the corridor, the cave and the rock around them, cm
unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).load_level('/Game/Main'); D = [d for d in unreal.WorldPartitionBlueprintLibrary.get_actor_descs()]; unreal.WorldPartitionBlueprintLibrary.load_actors([d.guid for d in D])
def T(t): q = t.rotation; return [round(v, 5) for v in (t.translation.x, t.translation.y, t.translation.z, q.x, q.y, q.z, q.w, t.scale3d.x, t.scale3d.y, t.scale3d.z)]
def inside(p): return all(LO[i] < v < HI[i] for i, v in enumerate((p.x, p.y, p.z)))
S, L, C, skipped = [], [], [], collections.Counter()
for a in unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors():
    zone = str(a.get_folder_path()).split('/')[0]
    if a.get_class().get_name() == 'CineCameraActor': C.append([a.get_actor_label(), T(a.get_actor_transform())]); continue
    for c in a.get_components_by_class(unreal.StaticMeshComponent):
        m = c.static_mesh
        if not m or not c.get_editor_property('visible') or c.get_editor_property('hidden_in_game') or a.get_editor_property('hidden'): continue
        o, e, r = unreal.SystemLibrary.get_component_bounds(c); n = m.get_name()
        if not inside(o): continue
        if 'Fog' in n or 'Ocean' in n or not m.get_path_name().startswith('/Game/'): skipped[n] += 1; continue
        many = [c.get_instance_transform(i, True) for i in range(c.get_instance_count())] if isinstance(c, unreal.InstancedStaticMeshComponent) else [c.get_world_transform()]
        for t in many: S.append(dict(z=zone, n=a.get_actor_label(), m=m.get_path_name().split('.')[0], t=T(t), k=[x.get_path_name().split('.')[0] if x else None for x in c.get_materials()], o=[round(v) for v in (o.x, o.y, o.z)], e=[round(v) for v in (e.x, e.y, e.z)], s=bool(c.get_editor_property('cast_shadow'))))
    for c in a.get_components_by_class(unreal.LocalLightComponent):
        w = c.get_world_location()
        if inside(w): q = c.get_editor_property('light_color'); L.append(dict(z=zone, n=a.get_actor_label(), c=c.get_class().get_name(), t=T(c.get_world_transform()), i=c.intensity, u=str(c.get_editor_property('intensity_units')) if hasattr(c, 'intensity_units') else '', rgb=[q.r, q.g, q.b], r=c.get_editor_property('attenuation_radius'), temp=[c.get_editor_property('use_temperature'), c.get_editor_property('temperature')], v=c.get_editor_property('visible')))
AR = unreal.AssetRegistryHelpers.get_asset_registry(); AR.search_all_assets(True); O = unreal.AssetRegistryDependencyOptions(include_soft_package_references=False, include_hard_package_references=True, include_searchable_names=False, include_soft_management_references=False, include_hard_management_references=False)
def deps(p):
    s, q = set(), [p]
    while q:
        x = q.pop()
        if x in s or not x.startswith('/Game/'): continue
        s.add(x); q += [str(d) for d in (AR.get_dependencies(x, O) or [])]
    return sorted(s)
need = {p: deps(p) for p in {s['m'] for s in S} | {k for s in S for k in s['k'] if k and k.startswith('/Game/')}}; info = {}
for p in {s['m'] for s in S}: m = EAL.load_asset(p); b = m.get_bounding_box(); info[p] = dict(size=[round(b.max.x-b.min.x), round(b.max.y-b.min.y), round(b.max.z-b.min.z)], fall=m.get_num_triangles(0), nanite=m.get_editor_property('nanite_settings').enabled, mb=round(os.path.getsize(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())+'Content/'+p[6:]+'.uasset')/1e6, 1), col=m.get_editor_property('body_setup') is not None and str(m.get_editor_property('body_setup').get_editor_property('collision_trace_flag'))[-30:])
json.dump(dict(parts=S, lights=L, cams=C, need=need, info=info), open(OUT, 'w')); print('DR parts', len(S), 'meshes', len(info), 'lights', len(L), 'files', len(set().union(*map(set, need.values()))), 'skipped', skipped.most_common(8)); print('DR zones', collections.Counter(s['z'] for s in S))
