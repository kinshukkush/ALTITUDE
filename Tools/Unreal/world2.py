"""Materials and meshes for the second version of the world (/Game/World2). The first version in /Game/World is left alone.
Arguments: mesh  (import ArtSource/Generated2), rock, clouds, plants, fall. No argument does everything."""
import sys, unreal; sys.path.insert(0, unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()) + 'Tools/Unreal')
from altlib import *
W = '/Game/World2'; T = '/Game/World/Textures'; F = '/Game/Fab/Megascans/Surfaces'; want = lambda k: len(sys.argv) < 2 or k in sys.argv
GRASS, RUBBLE, SOIL = F+'/Uncut_Grass_oilpt20/High/oilpt20_tier_1/Textures/T_oilpt20_4K_', F+'/Grass_And_Rubble_pjwey0/High/pjwey0_tier_1/Textures/T_pjwey0_4K_', F+'/Grassy_Soil_xbklfix/Medium/xbklfix_tier_2/Textures/T_xbklfix_2K_'
for t in (GRASS, RUBBLE):
    for k in 'BN': o = EAL.load_asset(t+k); o.set_editor_property('max_texture_size', 2048); EAL.save_loaded_asset(o)
SRC = r'''
#define SS View.MaterialTextureBilinearWrapedSampler
struct R2 {
  static float H(float3 p){ p=frac(p*0.1031); p+=dot(p,p.zyx+31.32); return frac((p.x+p.y)*p.z); }
  static float V(float3 p){ float3 i=floor(p),f=frac(p); f=f*f*(3-2*f); return lerp(lerp(lerp(H(i),H(i+float3(1,0,0)),f.x),lerp(H(i+float3(0,1,0)),H(i+float3(1,1,0)),f.x),f.y),lerp(lerp(H(i+float3(0,0,1)),H(i+float3(1,0,1)),f.x),lerp(H(i+float3(0,1,1)),H(i+float3(1,1,1)),f.x),f.y),f.z); }
  // One texture read through two random placements, each turned by its own angle, so no pattern can line up or repeat.
  static void P(float2 uv,float2 dx,float2 dy,float sel,out float2 a,out float2 b,out float2 ra,out float2 rb,out float m,out float4 da,out float4 db){
    float l=sel*9,i=floor(l),f=l-i; float2 o1=frac(sin(float2(3,7)*(i+1))*float2(437.5,218.7)),o2=frac(sin(float2(3,7)*(i+2))*float2(437.5,218.7)); float t1=6.2832*frac((i+1)*0.618),t2=6.2832*frac((i+2)*0.618);
    ra=float2(cos(t1),sin(t1)); rb=float2(cos(t2),sin(t2)); a=float2(uv.x*ra.x-uv.y*ra.y,uv.x*ra.y+uv.y*ra.x)+o1; b=float2(uv.x*rb.x-uv.y*rb.y,uv.x*rb.y+uv.y*rb.x)+o2;
    da=float4(dx.x*ra.x-dx.y*ra.y,dx.x*ra.y+dx.y*ra.x,dy.x*ra.x-dy.y*ra.y,dy.x*ra.y+dy.y*ra.x); db=float4(dx.x*rb.x-dx.y*rb.y,dx.x*rb.y+dx.y*rb.x,dy.x*rb.x-dy.y*rb.y,dy.x*rb.y+dy.y*rb.x); m=smoothstep(0.25,0.75,f); }
  static float G(float2 q){ float2 i=floor(q),f=frac(q); f=f*f*(3-2*f); float4 h=frac(sin(float4(dot(i,float2(12.9898,78.233)),dot(i+float2(1,0),float2(12.9898,78.233)),dot(i+float2(0,1),float2(12.9898,78.233)),dot(i+1,float2(12.9898,78.233))))*43758.5453); return lerp(lerp(h.x,h.y,f.x),lerp(h.z,h.w,f.x),f.y); }
  // the ground at three sizes: mounds a few metres wide, tufts a hand wide, and blades. Height in x, its slope in yz
  static float3 Turf(float2 q,float close){ float3 o=0; const float2 e=float2(0.35,0); float a=G(q/2.6); o+=float3(a,(G((q+e)/2.6)-a),(G((q+e.yx)/2.6)-a))*float3(0.50,1.5,1.5); if(close>0.01){ float b=G(q/0.42+7),c=G(q/0.42+7+e),d=G(q/0.42+7+e.yx); o+=float3(b,c-b,d-b)*float3(0.32,0.85,0.85)*close; b=G(q/0.075+3); c=G(q/0.075+3+e); d=G(q/0.075+3+e.yx); o+=float3(b,c-b,d-b)*float3(0.18,0.50,0.50)*close*close; o.x+=0.25*(1-close)*0+0.16*(1-close)+0.09*(1-close*close); } else o.x+=0.25; return o; }
  static float3 U(float2 q,float2 r){ q=q*2-1; return float3(q.x*r.x+q.y*r.y,-q.x*r.y+q.y*r.x,0); }
  static void S(Texture2D D,Texture2D N,float2 uv,float2 dx,float2 dy,float sel,out float3 c,out float2 n){ float2 a,b,ra,rb; float m; float4 da,db; P(uv,dx,dy,sel,a,b,ra,rb,m,da,db); c=0; n=0;
    if(m<0.99){ c+=(1-m)*D.SampleGrad(SS,a,da.xy,da.zw).rgb; n+=(1-m)*U(N.SampleGrad(SS,a,da.xy,da.zw).xy,ra).xy; } if(m>0.01){ c+=m*D.SampleGrad(SS,b,db.xy,db.zw).rgb; n+=m*U(N.SampleGrad(SS,b,db.xy,db.zw).xy,rb).xy; } }
  static void T(Texture2D D,Texture2D N,float3 p,float3 dx,float3 dy,float3 w,float sel,out float3 c,out float3 n){ float3 q; float2 m; c=0; n=0;
    if(w.x>0.02){ S(D,N,p.yz,dx.yz,dy.yz,sel,q,m); c+=q*w.x; n+=float3(0,m)*w.x; } if(w.y>0.02){ S(D,N,p.xz,dx.xz,dy.xz,sel,q,m); c+=q*w.y; n+=float3(m.x,0,m.y)*w.y; } if(w.z>0.02){ S(D,N,p.xy,dx.xy,dy.xy,sel,q,m); c+=q*w.z; n+=float3(m,0)*w.z; } }
};
float3 p=Pos*0.01*Scale,n=normalize(Nor),dx=ddx(p),dy=ddy(p); float3 w=pow(abs(n),6); w/=w.x+w.y+w.z; w=saturate(w-0.06); w/=w.x+w.y+w.z; float dist=Dist*0.01*1.0; const float3 Lm=float3(.3,.59,.11);
float big=R2::V(p/57+3)*0.62+R2::V(p/19)*0.38, mid=R2::V(p/6.3), huge=R2::V(p/210+7), fine=R2::V(p/1.7); float occ=Occ.r,open=Occ.g,edge=Occ.b;
// bare rock: one close scale and one broad scale; tint in patches, never in level bands
float3 c1,n1,c2,n2; R2::T(RockD,RockN,p/5.3,dx/5.3,dy/5.3,w,R2::V(p/9.1),c1,n1); R2::T(RockD,RockN,p.yzx/23.0,dx.yzx/23.0,dy.yzx/23.0,w.yzx,R2::V(p/37.0+11),c2,n2); n2=n2.zxy;
float near=saturate(1-(dist-25)/220); float lum=lerp(dot(c2,Lm),dot(c1,Lm)*0.55+dot(c2,Lm)*0.45,0.35+0.65*near)/0.21; float3 hue=normalize(c1+c2+0.02)*1.732;
float3 rock=lerp(RockA.rgb,RockB.rgb,smoothstep(0.30,0.72,big*0.7+huge*0.3+(fine-0.5)*0.12)); rock=lerp(rock,RockC.rgb,smoothstep(0.60,0.82,R2::V(p/71+19)*0.6+mid*0.4)*0.55); rock*=clamp(pow(max(lum,0.05),1.5),0.30,2.1)*lerp(1,hue,0.15);
float streak=R2::V(float3(p.xy*0.42,p.z*0.022))*0.6+R2::V(float3(p.xy*1.3,p.z*0.05))*0.4; rock*=lerp(1,0.62,smoothstep(0.55,0.80,streak)*saturate(1-abs(n.z)*2.2)*(0.5+0.5*open)*Streaks); // rain leaves dark runs down the steep faces
rock*=lerp(1,1.28,smoothstep(0.62,0.95,edge))*lerp(0.62,1,smoothstep(0.05,0.65,occ));
float3 nn=normalize(n+n1*1.6*(0.35+0.65*near)+n2*1.35); 
if(dist<130){ float3 cd,nd; R2::T(RockD,RockN,p/1.15,dx/1.15,dy/1.15,w,R2::V(p/2.3+5),cd,nd); float k=saturate(1-dist/130); rock*=lerp(1,clamp(dot(cd,Lm)/0.21,0.40,1.7),0.8*k); nn=normalize(nn+nd*1.0*k); }
// ground: gravel at the foot of the cliffs, then thin soil, then grass; each edge is ragged and follows the stones
float rough_=(big-0.5)*0.24+(mid-0.5)*0.17+(fine-0.5)*0.10+(saturate(lum*0.5)-0.5)*0.16; float flat_=n.z*0.8+nn.z*0.2; float day=smoothstep(0.10,0.45,open)*Ground; float up=p.z+(big-0.5)*110+(mid-0.5)*30;
float scree=smoothstep(0.66,0.76,flat_+rough_)*day, soil=smoothstep(0.78,0.86,flat_+rough_*0.9)*day*(1-smoothstep(SnowLine-60,SnowLine+30,up)), grass=smoothstep(0.835,0.90,flat_+rough_*0.8)*day*(1-smoothstep(SnowLine-120,SnowLine-10,up));
float band=smoothstep(0.62,0.94,Soil+(mid-0.5)*0.25+(fine-0.5)*0.12)*(1-smoothstep(0.45,0.7,n.z))*(1-smoothstep(18,48,p.z))*Ground; // the cut edge of the soil under the turf
float3 col=rock; if(scree+soil+grass>0.01){ float3 gc,gn,sc,sn,rc,rn; float3 wz=float3(0,0,1); R2::T(GrassD,GrassN,p/3.6,dx/3.6,dy/3.6,wz,R2::V(p/7.7),gc,gn); R2::T(RubbleD,RubbleN,p/4.4,dx/4.4,dy/4.4,wz,R2::V(p/8.9+4),rc,rn); 
  float3 stony=lerp(dot(rc,Lm).xxx,rc,0.45)*lerp(0.9,1.3,big)*float3(1.02,0.98,0.93); float gl=dot(gc,Lm); float g2=saturate(grass+(gl-0.12)*1.2*grass*(1-grass)*4); float3 soft_=lerp(gl.xxx,gc,0.42); float3 tf=R2::Turf(p.xy,saturate(1.15-dist/75)); float3 dry=lerp(soft_*float3(0.80,0.80,0.60),soft_*float3(1.14,1.00,0.74),smoothstep(0.30,0.72,huge*0.45+mid*0.35+fine*0.2)); dry*=lerp(0.55,1.12,R2::V(p/31+2)*0.6+R2::V(p/3.1+9)*0.4)*lerp(0.8,1.25,saturate(gl*4)); dry*=lerp(0.72,1.22,smoothstep(0.28,0.72,tf.x))*lerp(float3(0.95,1.02,0.95),float3(1.06,0.99,0.92),tf.x); 
  col=lerp(col,stony,scree*0.9); nn=normalize(lerp(nn,normalize(n+rn),scree)); col=lerp(col,rc*0.75,soil*0.8); col=lerp(col,dry,g2); nn=normalize(lerp(nn,normalize(n+gn*0.8-float3(tf.yz*0.6,0)),g2)); }
float3 earth=float3(0.105,0.073,0.047)*(0.7+0.6*fine)*clamp(lum,0.5,1.5); col=lerp(col,earth,band*0.85);
// underneath, away from the sky: darker, damp, a little moss near the rim
float below=saturate(1-open*3)*saturate(-n.z*1.2+0.35)*Ground; col=lerp(col,col*float3(0.86,0.90,0.88),below); col=lerp(col,float3(0.060,0.078,0.036)*(0.6+0.9*mid),band*smoothstep(0.55,0.75,mid)*0.6);
// snow lies on ledges and flats that see the sky, thins on slopes, and gathers in hollows
float cold=smoothstep(SnowLine-60,SnowLine+110,up), lie=smoothstep(0.52,0.68,n.z*0.80+nn.z*0.20+(big-0.5)*0.20+(mid-0.5)*0.12+(0.5-edge)*0.18-0.13*(1-cold)); float snow=Snow*lie*saturate(cold+SnowAll)*smoothstep(0.12,0.42,open);
float3 cs,ns; R2::T(SnowN,SnowN,p/6.0,dx/6.0,dy/6.0,float3(0,0,1),R2::V(p/11.0),cs,ns); col=lerp(col,lerp(float3(0.52,0.58,0.67),float3(0.70,0.72,0.745),smoothstep(0.35,0.9,occ)),snow); nn=normalize(lerp(nn,normalize(n+ns*0.55),snow));
float wet=saturate(Wet+below*0.35)*(1-snow); Rough=lerp(lerp(clamp(0.93-0.20*saturate(lum-0.7),0.62,0.95),0.95,grass),0.70,snow); Rough=lerp(Rough,Rough*0.55,wet); col*=lerp(1,0.72,wet); AO=lerp(0.55,1,smoothstep(0.0,0.7,occ)); Normal=nn; return saturate(col);
'''
def rock(path):
    m = material(path); g = Graph(m); m.set_editor_property('tangent_space_normal', False); [m.set_editor_property(k, True) for k in ('used_with_nanite', 'used_with_instanced_static_meshes', 'used_with_niagara_mesh_particles')]
    pos = g.node('TransformPosition', transform_source_type=unreal.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_WORLD, transform_type=unreal.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_LOCAL); g.link(g.node('WorldPosition'), pos)
    nor = g.node('Transform', transform_source_type=unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_WORLD, transform_type=unreal.MaterialVectorCoordTransform.TRANSFORM_LOCAL); g.link(g.node('VertexNormalWS'), nor); vc = g.node('VertexColor')
    I = dict(Pos=pos, Nor=nor, Dist=g.node('PixelDepth'), Occ=vc, Soil=(vc, 'A'), RockD=g.tex(T+'/T_rock_face_03_diff'), RockN=g.tex(T+'/T_rock_face_03_nor', True), GrassD=g.tex(GRASS+'B'), GrassN=g.tex(GRASS+'N', True), RubbleD=g.tex(RUBBLE+'B'), RubbleN=g.tex(RUBBLE+'N', True), SnowN=g.tex(T+'/T_Snow_nor', True), RockA=g.vector('RockA', (0.104, 0.106, 0.110, 1)), RockB=g.vector('RockB', (0.232, 0.229, 0.222, 1)), RockC=g.vector('RockC', (0.200, 0.176, 0.146, 1)))
    for k, v in dict(Scale=1, Snow=1, SnowLine=150, SnowAll=0, Ground=1, Wet=0, Streaks=1).items(): I[k] = g.scalar(k, v)
    c = g.code(SRC, I, 3, (('Rough', 1), ('AO', 1), ('Normal', 3))); g.out(c, 'BASE_COLOR'); g.out(c, 'ROUGHNESS', 'Rough'); g.out(c, 'AMBIENT_OCCLUSION', 'AO'); g.out(g.node('Constant', r=0.35), 'SPECULAR')
    back = g.node('Transform', transform_source_type=unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_LOCAL, transform_type=unreal.MaterialVectorCoordTransform.TRANSFORM_WORLD); g.link(c, back, '', 'Normal'); g.out(back, 'NORMAL'); g.done(); return m
def inst(n, parent, **kw):
    i = instance(W+'/MI_'+n, parent)
    for k, v in kw.items(): MEL.set_material_instance_vector_parameter_value(i, k, unreal.LinearColor(*v)) if isinstance(v, tuple) else MEL.set_material_instance_scalar_parameter_value(i, k, v)
    MEL.update_material_instance(i); EAL.save_loaded_asset(i); return i
if want('rock'):
    M = rock(W+'/M_Rock2'); inst('Mountain', M); inst('Chunk', M, SnowLine=900.0, Ground=0.6); inst('Planet', M, RockA=(0.24, 0.235, 0.225, 1), RockB=(0.40, 0.385, 0.365, 1), RockC=(0.30, 0.27, 0.235, 1), Snow=0.0, Ground=0.0, Streaks=0.0); inst('Planet_Red', M, RockA=(0.23, 0.17, 0.135, 1), RockB=(0.37, 0.275, 0.215, 1), RockC=(0.30, 0.21, 0.15, 1), Snow=0.0, Ground=0.0, Streaks=0.0)
    inst('Stone', M, RockA=(0.17, 0.155, 0.13, 1), RockB=(0.30, 0.27, 0.225, 1), Scale=4.0, Ground=0.0, SnowLine=4000.0, Streaks=0.0); inst('Concrete', M, RockA=(0.20, 0.20, 0.195, 1), RockB=(0.27, 0.27, 0.26, 1), RockC=(0.24, 0.235, 0.22, 1), Snow=0.0, Ground=0.0, Scale=6.0, Streaks=0.0); inst('Debris', M, Snow=0.0, Ground=0.0, Streaks=0.0)
    log('ROCK2 OK')
if want('clouds'):
    # Three layers in one volume: a low broken floor, the main billows with towers and gaps, and thin veils between the islands.
    CL = r'''
AO=1; Soft=0; float3 p=WP*0.01; float z=p.z; float2 q=p.xy+Drift*float2(7,3)*Time;
// T_CloudMap (Tools/Art/cloudmap.py): red and blue are spread evenly, so Cover is the share of sky that is filled; green is billow height
float3 m=Map.SampleLevel(MapSampler,q/12000,0).rgb; float cov=smoothstep(1-Cover-0.08,1-Cover+0.16,m.r), h=m.g; float top=-1255+(110+590*h)*cov+Lift, bot=-1300+150*(1-cov)*h;
// sky light reaches crests and hardly reaches hollows: this is what gives cloud its shape inside a shadow
AO=lerp(0.10,1,pow(saturate((z-top+190)/190),1.3))*lerp(0.22,1,h*lerp(0.5,1,cov)); if(z>-520) AO=max(AO,0.7);
float a=saturate((top-z)/80)*saturate((z-bot)/45)*saturate(cov*6);
// the floor far below closes nearly every gap, so an opening shows more cloud in shade and not a flat blue sheet
float3 m2=Map.SampleLevel(MapSampler,(q.yx+float2(3000,700))/15500,0).rgb; float low=smoothstep(0.06,0.30,m2.b), floor_=-1720+260*m2.g*low; float b=low*saturate((floor_-z)/110)*saturate((z+1900)/60); if(z<-1400) AO=lerp(0.25,1,saturate((z-floor_+220)/220))*lerp(0.35,1,m2.g);
float vz=(z+390+90*(h-0.5))/45; float veil=smoothstep(0.90-0.25*Veil,1.02,Map.SampleLevel(MapSampler,(q-1500)/7300,0).r)*exp(-vz*vz)*0.22;
float d=max(max(a,b*0.9),veil); if(d<=0.001) return 0;
float s=1-N1.SampleLevel(N1Sampler,float3(q,z*1.15)/760,1.0).r; d=saturate((d-s*0.78)/(1-0.78*0.72)); if(d<=0.001) return 0;
float e=1-N1.SampleLevel(N1Sampler,float3(q+13*Time*Drift,z)/260,2.0).r; d=saturate(d-e*0.45*(1-d*0.8)); AO*=lerp(1.15,0.45,saturate(s*0.6+e*0.6)); Soft=Glow*AO*d*Thick; return d*Thick;
'''.replace('Shape_; ', '')
    m = material(W+'/M_CloudSea2'); m.set_editor_property('blend_mode', unreal.BlendMode.BLEND_ADDITIVE); m.set_editor_property('material_domain', unreal.MaterialDomain.MD_VOLUME); m.set_editor_property('used_with_volumetric_cloud', True); g = Graph(m); C = '/Engine/EngineSky/VolumetricClouds/'
    I = dict(WP=g.node('WorldPosition'), Time=g.node('Time'), N1=g.node('TextureObject', texture=EAL.load_asset(C+'T_VolumeNoiseShape128'), sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR), N2=g.node('TextureObject', texture=EAL.load_asset(C+'T_VolumeNoiseShape64'), sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR))
    if not EAL.does_asset_exist(W+'/T_CloudMap') or 'cloudmap' in sys.argv: bring([(P+'ArtSource/Textures2/T_CloudMap.png', 'T_CloudMap')], W)
    t = EAL.load_asset(W+'/T_CloudMap'); t.set_editor_property('srgb', False); t.set_editor_property('compression_settings', unreal.TextureCompressionSettings.TC_VECTOR_DISPLACEMENTMAP); t.set_editor_property('never_stream', True); EAL.save_loaded_asset(t); I['Map'] = g.node('TextureObject', texture=t, sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR); I.pop('N2')
    for k, v in dict(Cover=0.64, Thick=0.045, Veil=0.5, Drift=1.0, Lift=0.0).items(): I[k] = g.scalar(k, v)
    # Glow: sunlight that reaches a shaded cloud sideways through the bright cloud around it. AltWeather sets it from the sun.
    I['Glow'] = g.node('ComponentMask', r=True, g=True, b=True, a=False); g.link(g.node('VectorParameter', parameter_name='Glow', default_value=unreal.LinearColor(4000, 3900, 3800, 1)), I['Glow'])
    c = g.code(CL, I, 1, (('AO', 1), ('Soft', 3))); g.out(c, 'SUBSURFACE_COLOR'); g.out(c, 'EMISSIVE_COLOR', 'Soft'); g.out(c, 'AMBIENT_OCCLUSION', 'AO'); g.out(g.node('Constant3Vector', constant=unreal.LinearColor(0.97, 0.975, 0.98)), 'BASE_COLOR')
    a = g.node('VolumetricAdvancedMaterialOutput'); a.set_editor_property('const_phase_g', 0.62); a.set_editor_property('const_phase_g2', -0.25); a.set_editor_property('const_phase_blend', 0.40); a.set_editor_property('per_sample_phase_evaluation', False); a.set_editor_property('multi_scattering_approximation_octave_count', 1); a.set_editor_property('const_multi_scattering_contribution', 0.42); a.set_editor_property('const_multi_scattering_occlusion', 0.30); a.set_editor_property('const_multi_scattering_eccentricity', 0.40); a.set_editor_property('ground_contribution', False); g.done(); inst('CloudSea2', m); log('CLOUDS OK')
if want('glow'):
    [EAL.duplicate_asset(f'/Game/World/{n}', f'{W}/{n}') for n in ('MI_Glow', 'MI_Glow_Red') if not EAL.does_asset_exist(f'{W}/{n}')]; [EAL.save_asset(f'{W}/{n}') for n in ('MI_Glow', 'MI_Glow_Red')]; log('GLOW OK')
if want('plants'):
    WIND = 'float3 L=WP*0.01; float t=Time; float a=0.05*Out*Out+0.0011*H*H*0.02; float g=sin(t*1.1+L.x*0.09+L.y*0.07)*0.6+sin(t*2.7+L.x*0.31)*0.3; float f=sin(t*5.3+L.x*1.9+L.y*1.3+L.z*2.1)*0.012*Out; return float3(0.8,0.55,0)*(g*a+0.35*a)*100+float3(f,f*0.6,f)*100;'
    m = material(W+'/M_Spruce'); m.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE); [m.set_editor_property(k, True) for k in ('used_with_nanite', 'used_with_instanced_static_meshes')]; g = Graph(m); vc = g.node('VertexColor'); lp = g.node('LocalPosition'); rnd = g.node('PerInstanceRandom')
    c = g.code('float needle=step(0.5,Vc.r); float3 g=lerp(float3(0.016,0.034,0.018),float3(0.062,0.098,0.042),Vc.g*Vc.g*Vc.b); g*=0.55+0.9*frac(sin(dot(floor(Lp*0.35),float3(12.99,78.23,37.72)))*43758.5); g*=lerp(0.75,1.25,Rnd)*lerp(0.45,1,Vc.b); g=lerp(g,g*float3(1.25,1.05,0.7),Rnd*Rnd*0.6); float3 bark=float3(0.085,0.062,0.045)*(0.7+0.6*frac(sin(floor(Lp.z*0.12)*12.9)*437)); float up=saturate((N.z-0.45)*2.4); float3 c=lerp(bark,g,needle); Sub=g*needle*float3(0.9,1.1,0.5)*0.8; R=lerp(0.92,0.78,needle); return lerp(c,float3(0.68,0.70,0.73),up*Snowy*Vc.g*0.8);', dict(Vc=vc, Lp=lp, Rnd=rnd, N=g.node('VertexNormalWS'), Snowy=g.scalar('Snowy', 0.0)), 3, (('Sub', 3), ('R', 1)))
    g.out(c, 'BASE_COLOR'); g.out(c, 'SUBSURFACE_COLOR', 'Sub'); g.out(c, 'ROUGHNESS', 'R'); g.out(g.node('Constant', r=0.2), 'SPECULAR'); z = g.node('ComponentMask', r=False, g=False, b=True, a=False); g.link(lp, z); s = g.node('Multiply', const_b=0.01); g.link(z, s, 'A')
    o = g.code(WIND, dict(WP=g.node('WorldPosition', world_position_shader_offset=unreal.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS), Time=g.node('Time'), Out=(vc, 'G'), H=s), 3); g.out(o, 'WORLD_POSITION_OFFSET'); g.done(); inst('Spruce', m)
    m = material(W+'/M_Root'); [m.set_editor_property(k, True) for k in ('used_with_nanite', 'used_with_instanced_static_meshes')]; g = Graph(m); g.out(g.code('float n=frac(sin(dot(floor(WP*0.05),float3(12.9,78.2,37.7)))*43758.5); return lerp(float3(0.070,0.050,0.034),float3(0.150,0.115,0.080),n);', dict(WP=g.node('WorldPosition')), 3), 'BASE_COLOR'); g.out(g.node('Constant', r=0.95), 'ROUGHNESS'); g.done(); inst('Root', m); log('PLANTS OK')
if want('fall'):
    m = material(W+'/M_Fall'); m.set_editor_property('blend_mode', unreal.BlendMode.BLEND_TRANSLUCENT); m.set_editor_property('two_sided', True); m.set_editor_property('translucency_lighting_mode', unreal.TranslucencyLightingMode.TLM_SURFACE); g = Graph(m); vc = g.node('VertexColor')
    # Drop is how far the water has fallen. Its age is sqrt(2 drop / g), so a pattern fixed in (age - time) speeds up exactly as falling water does.
    c = g.code(r'''
struct Q { static float H(float2 p){ p=frac(p*float2(123.34,456.21)); p+=dot(p,p+45.32); return frac(p.x*p.y); } static float V(float2 p){ float2 i=floor(p),f=frac(p); f=f*f*(3-2*f); return lerp(lerp(H(i),H(i+float2(1,0)),f.x),lerp(H(i+float2(0,1)),H(i+1),f.x),f.y); } };
float drop=max(0,-Lp.z*0.01), bed=saturate(1-drop*2), across=Vc.r, layer=Vc.b*3, age=sqrt(2*drop/9.81); float run=lerp(age,Lp.x*0.01*0.28,bed)-Time; float wide=(across-0.5)*2; float bend=Q::V(float2(across*2+layer*7,run*0.9))*0.10*saturate(drop/15);
float u=across+bend+layer*0.37; float a=Q::V(float2(u*9,run*1.6)),b=Q::V(float2(u*24+3,run*3.4)),d=Q::V(float2(u*61+9,run*7.5)),e=Q::V(float2(u*130,run*17)); float s=a*0.38+b*0.30+d*0.20+e*0.12;
float torn=saturate(drop/210); float cut=lerp(0.16,0.60,pow(torn,0.7)); float o=smoothstep(cut,cut+lerp(0.34,0.22,torn),s); float clump=Q::V(float2(u*2.2+5,run*1.15)); o*=lerp(1,smoothstep(0.18,0.62,clump),saturate(drop/45));
o*=smoothstep(1.0,lerp(0.90,0.45,torn),abs(wide)+0.10*b); o*=1-smoothstep(150,275,drop); o*=lerp(0.92,0.55,torn); o*=smoothstep(-26,-20,Lp.x*0.01+bed*0-(1-bed)*-99); 
float foam=saturate(s*1.7-0.25+drop*0.03); Rough=lerp(0.12,0.75,foam); float3 clear=float3(0.10,0.17,0.18); O=saturate(o*lerp(0.80,1.0,1-bed)); return lerp(clear,float3(0.80,0.85,0.88),foam);
''', dict(Lp=g.node('LocalPosition'), Vc=vc, Time=g.node('Time')), 3, (('O', 1), ('Rough', 1))); g.out(c, 'BASE_COLOR'); g.out(c, 'OPACITY', 'O'); g.out(c, 'ROUGHNESS', 'Rough'); g.done(); log('FALL OK')
if want('mesh') or 'finish' in sys.argv:
    import shutil; os.makedirs(P+'Content/World2/Pieces', exist_ok=True); G = P+'ArtSource/Generated2/'; [shutil.copy(f, P+'Content/World2/Pieces/') for f in glob.glob(G+'*.json')]
    pick = [a for a in sys.argv[1:] if a.startswith('SM_')]; names = [os.path.basename(f)[:-4] for f in sorted(glob.glob(G+'*.glb'))]; names = [n for n in names if not pick or any(n.startswith(k) for k in pick)]; 'finish' in sys.argv or bring([(f'{G}{n}.glb', n) for n in names], W+'/Import'); SM = unreal.EditorStaticMeshLibrary
    # moons, boulders, the ruin and the pad keep their shape; they are copied so the first world stays whole
    for a in EAL.list_assets('/Game/World/Import', True):
        n = a.rsplit('.', 1)[1]
        if '/StaticMeshes/' in a and any(n.startswith(k) for k in ('SM_Planet', 'SM_Rock', 'SM_Ruin', 'SM_HomePad')) and not EAL.does_asset_exist(f'{W}/Import/{n}/StaticMeshes/{n}'): EAL.duplicate_asset(a, f'{W}/Import/{n}/StaticMeshes/{n}')
    for f in glob.glob(P+'Content/World/Pieces/SM_Planet*.json'): shutil.copy(f, P+'Content/World2/Pieces/')
    for a in EAL.list_assets(W+'/Import', True):
        o = EAL.load_asset(a)
        if not isinstance(o, unreal.StaticMesh): continue
        n = o.get_name(); bit = '_Bits_' in n or '_Peak_' in n; small = 'Rock' in n or bit; plant = 'Spruce' in n; soft = n == 'SM_Fall' or 'Roots' in n; mat = 'M_Fall' if n == 'SM_Fall' else 'MI_'+('Spruce' if plant else 'Root' if 'Roots' in n else 'Planet' if 'Planet' in n else 'Stone' if n == 'SM_Ruin' else 'Concrete' if n == 'SM_HomePad' else 'Chunk' if 'Chunk' in n else 'Debris' if small else 'Mountain'); want_ = 1.0 if n == 'SM_Fall' else 0.10 if bit else 0.12 if plant or soft or 'Chunk' in n else 0.05; same = abs(o.get_editor_property('nanite_settings').fallback_percent_triangles-want_) < 1e-4 and o.get_editor_property('nanite_settings').fallback_target == unreal.NaniteFallbackTarget.PERCENT_TRIANGLES; right = o.get_material(0) and o.get_material(0).get_path_name().startswith(W+'/'+mat+'.')
        if 'finish' in sys.argv and right and (same or n not in names): continue
        right or o.set_material(0, EAL.load_asset(W+'/'+mat))
        if n not in names: right or EAL.save_loaded_asset(o); continue
        s = o.get_editor_property('nanite_settings'); s.set_editor_property('enabled', n != 'SM_Fall'); s.set_editor_property('fallback_target', unreal.NaniteFallbackTarget.PERCENT_TRIANGLES); s.set_editor_property('fallback_percent_triangles', 1.0 if n == 'SM_Fall' else 0.10 if bit else 0.12 if plant or soft or 'Chunk' in n else 0.05)
        if plant: s.set_editor_property('shape_preservation', unreal.NaniteShapePreservation.PRESERVE_AREA)
        o.set_editor_property('nanite_settings', s)
        if small: SM.remove_collisions(o); SM.add_simple_collisions(o, unreal.ScriptCollisionShapeType.NDOP26)
        if plant: SM.remove_collisions(o); SM.add_simple_collisions(o, unreal.ScriptCollisionShapeType.CAPSULE)
        o.get_editor_property('body_setup').set_editor_property('collision_trace_flag', unreal.CollisionTraceFlag.CTF_USE_DEFAULT if small or plant or soft else unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE); EAL.save_loaded_asset(o); b = o.get_bounding_box(); bit or log('MESH', n, 'z m', round(b.min.z/100), round(b.max.z/100), 'fallback', o.get_num_triangles(0))
log('WORLD2 DONE')
