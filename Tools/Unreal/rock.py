"""Rock surface for mountains, planets and debris. No UVs: textures are projected from three sides in the object's own space,
so a rolling planet carries its surface with it. Snow and turf settle by slope, height and shelter."""
import sys, unreal; sys.path.insert(0, unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()) + 'Tools/Unreal')
from altlib import *
T = '/Game/World/Textures'; fs = []; fx = []
for d in ('rock_face_03', 'aerial_grass_rock', 'coast_sand_rocks_02'):
    for k, s in (('diff', 'C'), ('nor', 'N'), ('arm', 'M')): fs.append((f'{P}ArtSource/PolyHaven/{d}/{k}.jpg', f'T_{d}_{k}')); fx.append((f'{T}/T_{d}_{k}', s, 0, s == 'N'))
fs.append((P+'ArtSource/Made/T_Snow_nor.png', 'T_Snow_nor')); fx.append((T+'/T_Snow_nor', 'N', 0, False))
if not all(EAL.does_asset_exist(x[0]) for x in fx) or 'textures' in sys.argv: bring(fs, T); [texture(*x) for x in fx]
SRC = r'''
struct Tri {
  static float3 W(float3 n){ float3 w=pow(abs(n),5); return w/(w.x+w.y+w.z); }
  static float4 C(Texture2D t,SamplerState s,float3 p,float3 w,float k){ p/=k; return t.Sample(s,p.yz)*w.x+t.Sample(s,p.xz)*w.y+t.Sample(s,p.xy)*w.z; }
  static float3 U(float4 a){ float2 q=a.xy*2-1; return float3(q,sqrt(saturate(1-dot(q,q)))); }
  static float3 N(Texture2D t,SamplerState s,float3 p,float3 n,float3 w,float k,float g){ p/=k; float3 a=U(t.Sample(s,p.yz)),b=U(t.Sample(s,p.xz)),c=U(t.Sample(s,p.xy)); a.xy*=g;b.xy*=g;c.xy*=g;
    return normalize(float3(0,a.x,a.y)*w.x+float3(b.x,0,b.y)*w.y+float3(c.x,c.y,0)*w.z+n); }
  static float H(float3 p){ return frac(sin(dot(p,float3(127.1,311.7,74.7)))*43758.5453); }
  static float V(float3 p){ float3 i=floor(p),f=frac(p); f=f*f*(3-2*f); return lerp(lerp(lerp(H(i),H(i+float3(1,0,0)),f.x),lerp(H(i+float3(0,1,0)),H(i+float3(1,1,0)),f.x),f.y),lerp(lerp(H(i+float3(0,0,1)),H(i+float3(1,0,1)),f.x),lerp(H(i+float3(0,1,1)),H(i+float3(1,1,1)),f.x),f.y),f.z); }
};
float3 p=Pos*0.01*Scale, n=normalize(Nor), w=Tri::W(n); float far=saturate((Dist*0.01-60)/500), big=Tri::V(p/43)*0.6+Tri::V(p/13)*0.4, mid=Tri::V(p/4.7);
float3 q=p+(big-0.5)*3;
float3 r1=Tri::C(RockD,RockDSampler,q,w,5.5).rgb, r2=Tri::C(RockD,RockDSampler,q.yzx,w.yzx,31).rgb, r3=Tri::C(RockD,RockDSampler,q,w,140).rgb;
float3 a1=Tri::C(RockM,RockMSampler,q,w,5.5).rgb, a2=Tri::C(RockM,RockMSampler,q.yzx,w.yzx,31).rgb;
float l1=dot(r1,float3(.3,.59,.11)),l2=dot(r2,float3(.3,.59,.11)),l3=dot(r3,float3(.3,.59,.11)); float lum=lerp(l1*0.6+l2*0.4,l2*0.55+l3*0.45,far)/0.22;
float band=Tri::V(float3(p.z*0.11+big*1.7,p.x*0.004,p.y*0.004))*0.65+Tri::V(float3(p.z*0.55+big*3,7,3))*0.35;
float3 rock=lerp(RockA.rgb,RockB.rgb,smoothstep(0.32,0.68,band*Bands+big*(1-Bands)))*clamp(lum,0.25,2.2); rock*=0.80+0.4*big; rock=lerp(rock,rock*float3(1.15,0.98,0.80),smoothstep(0.62,0.85,mid)*0.5);
float occ=Occ.r; rock*=lerp(0.42,1.0,occ);
float3 nn=Tri::N(RockN,RockNSampler,q,n,w,5.5,1.15*(1-far*0.6)); nn=normalize(nn+0.9*(Tri::N(RockN,RockNSampler,q.yzx,n.yzx,w.yzx,31,1.3).zxy-n)); 
float up=nn.z, geo=n.z, open=Occ.g;
float3 td=Tri::C(TurfD,TurfDSampler,p,w,9).rgb; td=lerp(dot(td,float3(.3,.59,.11)).xxx,td,0.45)*float3(0.60,0.66,0.52); float3 tn=Tri::N(TurfN,TurfNSampler,p,n,w,9,1);
float turf=Turf*smoothstep(0.60,0.80,geo*0.75+up*0.25+(big-0.5)*0.25)*(1-smoothstep(SnowLine-90,SnowLine+30,p.z+(big-0.5)*120))*smoothstep(0.05,0.4,open);
float3 col=lerp(rock,td,turf); nn=normalize(lerp(nn,tn,turf));
float cold=smoothstep(SnowLine-70,SnowLine+130,p.z+(big-0.5)*150+(mid-0.5)*25);
float hold=smoothstep(0.50,0.66,geo*0.62+up*0.38+(big-0.5)*0.22+(mid-0.5)*0.10-0.10*(1-cold)); float snow=Snow*hold*saturate(cold+0.15*SnowAll+SnowAll)*smoothstep(0.02,0.35,open);
float3 sn=normalize(n*0.75+nn*0.25+(Tri::N(SnowN,SnowNSampler,p,n,w,7,0.7)-n)*0.6); float3 sc=lerp(float3(0.62,0.72,0.86),float3(0.88,0.90,0.93),saturate(occ*1.2));
col=lerp(col,sc,snow); nn=normalize(lerp(nn,sn,snow));
Rough=lerp(lerp(clamp(lerp(a1.g,a2.g,0.4)+0.12,0.45,1),0.92,turf),0.62,snow); Rough=lerp(Rough,Rough*0.55,Wet*(1-snow)); col*=lerp(1,0.6,Wet*(1-snow)); AO=saturate(lerp(a1.r,1,far)*lerp(0.45,1,occ)); Normal=nn; 
return saturate(col);
'''
def rock(path):
    m = material(path); g = Graph(m); m.set_editor_property('tangent_space_normal', False); [m.set_editor_property(k, True) for k in ('used_with_nanite', 'used_with_instanced_static_meshes', 'used_with_niagara_mesh_particles', 'used_with_geometry_collections')]
    pos = g.node('TransformPosition', transform_source_type=unreal.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_WORLD, transform_type=unreal.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_LOCAL); g.link(g.node('WorldPosition'), pos)
    nor = g.node('Transform', transform_source_type=unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_WORLD, transform_type=unreal.MaterialVectorCoordTransform.TRANSFORM_LOCAL); g.link(g.node('VertexNormalWS'), nor)
    I = dict(Pos=pos, Nor=nor, Dist=g.node('PixelDepth'), Occ=g.node('VertexColor'), Scale=g.scalar('Scale', 1), RockD=g.tex(T+'/T_rock_face_03_diff'), RockN=g.tex(T+'/T_rock_face_03_nor', True), RockM=g.tex(T+'/T_rock_face_03_arm'), TurfD=g.tex(T+'/T_aerial_grass_rock_diff'), TurfN=g.tex(T+'/T_aerial_grass_rock_nor', True), SnowN=g.tex(T+'/T_Snow_nor', True), RockA=(g.vector('RockA', (0.150, 0.143, 0.134, 1)), ''), RockB=(g.vector('RockB', (0.300, 0.272, 0.238, 1)), ''))
    for k, v in dict(Bands=0.7, Snow=1, SnowLine=120, SnowAll=0, Turf=1, Wet=0).items(): I[k] = g.scalar(k, v)
    c = g.code(SRC, I, 3, (('Rough', 1), ('AO', 1), ('Normal', 3))); g.out(c, 'BASE_COLOR'); g.out(c, 'ROUGHNESS', 'Rough'); g.out(c, 'AMBIENT_OCCLUSION', 'AO')
    back = g.node('Transform', transform_source_type=unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_LOCAL, transform_type=unreal.MaterialVectorCoordTransform.TRANSFORM_WORLD); g.link(c, back, '', 'Normal'); g.out(back, 'NORMAL'); g.done(); return m
M = rock('/Game/World/M_Rock')
def inst(n, **kw):
    i = instance('/Game/World/MI_'+n, M)
    for k, v in kw.items(): MEL.set_material_instance_vector_parameter_value(i, k, unreal.LinearColor(*v)) if isinstance(v, tuple) else MEL.set_material_instance_scalar_parameter_value(i, k, v)
    EAL.save_loaded_asset(i); return i
inst('Mountain'); inst('Mountain_Dark', RockA=(0.07, 0.072, 0.078, 1), RockB=(0.16, 0.155, 0.15, 1), SnowLine=60.0); inst('Planet', RockA=(0.24, 0.235, 0.225, 1), RockB=(0.40, 0.385, 0.365, 1), Bands=0.0, Snow=0.0, Turf=0.0); inst('Planet_Red', RockA=(0.23, 0.17, 0.135, 1), RockB=(0.37, 0.275, 0.215, 1), Bands=0.0, Snow=0.0, Turf=0.0); inst('Stone', RockA=(0.17, 0.155, 0.13, 1), RockB=(0.30, 0.27, 0.225, 1), Bands=0.0, Scale=4.0, Turf=0.0, SnowLine=900.0); inst('Concrete', RockA=(0.20, 0.20, 0.195, 1), RockB=(0.27, 0.27, 0.26, 1), Bands=0.0, Snow=0.0, Turf=0.0, Scale=6.0); inst('Debris', Bands=0.0, Snow=0.0, Turf=0.0, Scale=1.0)
if 'nomesh' not in sys.argv:
    import shutil; os.makedirs(P+'Content/World/Pieces', exist_ok=True); [shutil.copy(f, P+'Content/World/Pieces/') for f in glob.glob(P+'ArtSource/Generated/*.json')]
    names = [os.path.basename(f)[:-4] for f in sorted(glob.glob(P+'ArtSource/Generated/*.glb'))]; pick = [x for x in sys.argv[1:] if x.startswith('SM_')]; names = [n for n in names if not pick or any(n.startswith(k) for k in pick)]; bring([(f'{P}ArtSource/Generated/{n}.glb', n) for n in names], '/Game/World/Import')
    for a in EAL.list_assets('/Game/World/Import', True):
        o = EAL.load_asset(a)
        if not isinstance(o, unreal.StaticMesh): continue
        n = o.get_name()
        if pick and not any(n.startswith(k) for k in pick): continue
        planet = 'Planet' in n; bit = '_Bits_' in n or '_Peak_' in n; small = 'Rock' in n or bit; o.set_material(0, EAL.load_asset('/Game/World/MI_'+('Planet' if planet else 'Debris' if small else 'Mountain')))
        s = o.get_editor_property('nanite_settings'); s.set_editor_property('enabled', True); s.set_editor_property('fallback_target', unreal.NaniteFallbackTarget.PERCENT_TRIANGLES); s.set_editor_property('fallback_percent_triangles', 0.10 if bit else 0.05 if small else 0.10 if n in ('SM_Ruin', 'SM_HomePad') else 0.06); o.set_editor_property('nanite_settings', s)
        SM = unreal.EditorStaticMeshLibrary
        if small: SM.remove_collisions(o); SM.add_simple_collisions(o, unreal.ScriptCollisionShapeType.NDOP26)
        o.get_editor_property('body_setup').set_editor_property('collision_trace_flag', unreal.CollisionTraceFlag.CTF_USE_DEFAULT if small else unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE); EAL.save_loaded_asset(o); b = o.get_bounding_box(); bit or log('MESH', n, 'size m', round((b.max.x-b.min.x)/100), round((b.max.y-b.min.y)/100), round(b.min.z/100), round(b.max.z/100), 'fallback tris', o.get_num_triangles(0))
log('ROCK DONE')
