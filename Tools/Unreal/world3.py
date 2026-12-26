"""Rock for the third version of the world (/Game/World3): layered mountains and Megascans cliffs that share one palette. /Game/World2 is left alone; the new island shapes are imported next to the old ones.
Arguments: rock, cliff. No argument does both. Import new shapes with world2.py mesh SM_Mtn_Crag SM_Mtn_Horn SM_Mtn_Table SM_Mtn_ShardC SM_Mtn_ShardD."""
import sys, unreal, json; sys.path.insert(0, unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()) + 'Tools/Unreal')
from altlib import *
W = '/Game/World3'; T = '/Game/World/Textures'; F = '/Game/Fab/Megascans/Surfaces'; X = '/Game/Fab/Rock3/'; want = lambda k: len(sys.argv) < 2 or k in sys.argv
GRASS, RUBBLE = F+'/Uncut_Grass_oilpt20/High/oilpt20_tier_1/Textures/T_oilpt20_4K_', F+'/Grass_And_Rubble_pjwey0/High/pjwey0_tier_1/Textures/T_pjwey0_4K_'
LIB = r'''
#define SS View.MaterialTextureBilinearWrapedSampler
struct R3 {
  static float H(float3 p){ p=frac(p*0.1031); p+=dot(p,p.zyx+31.32); return frac((p.x+p.y)*p.z); }
  static float V(float3 p){ float3 i=floor(p),f=frac(p); f=f*f*(3-2*f); return lerp(lerp(lerp(H(i),H(i+float3(1,0,0)),f.x),lerp(H(i+float3(0,1,0)),H(i+float3(1,1,0)),f.x),f.y),lerp(lerp(H(i+float3(0,0,1)),H(i+float3(1,0,1)),f.x),lerp(H(i+float3(0,1,1)),H(i+float3(1,1,1)),f.x),f.y),f.z); }
  // One texture read through two random placements, each turned by its own angle, so no pattern can line up or repeat.
  static void P(float2 uv,float2 dx,float2 dy,float sel,out float2 a,out float2 b,out float2 ra,out float2 rb,out float m,out float4 da,out float4 db){
    float l=sel*9,i=floor(l),f=l-i; float2 o1=frac(sin(float2(3,7)*(i+1))*float2(437.5,218.7)),o2=frac(sin(float2(3,7)*(i+2))*float2(437.5,218.7)); float t1=6.2832*frac((i+1)*0.618),t2=6.2832*frac((i+2)*0.618);
    ra=float2(cos(t1),sin(t1)); rb=float2(cos(t2),sin(t2)); a=float2(uv.x*ra.x-uv.y*ra.y,uv.x*ra.y+uv.y*ra.x)+o1; b=float2(uv.x*rb.x-uv.y*rb.y,uv.x*rb.y+uv.y*rb.x)+o2;
    da=float4(dx.x*ra.x-dx.y*ra.y,dx.x*ra.y+dx.y*ra.x,dy.x*ra.x-dy.y*ra.y,dy.x*ra.y+dy.y*ra.x); db=float4(dx.x*rb.x-dx.y*rb.y,dx.x*rb.y+dx.y*rb.x,dy.x*rb.x-dy.y*rb.y,dy.x*rb.y+dy.y*rb.x); m=smoothstep(0.25,0.75,f); }
  static float G(float2 q){ float2 i=floor(q),f=frac(q); f=f*f*(3-2*f); float4 h=frac(sin(float4(dot(i,float2(12.9898,78.233)),dot(i+float2(1,0),float2(12.9898,78.233)),dot(i+float2(0,1),float2(12.9898,78.233)),dot(i+1,float2(12.9898,78.233))))*43758.5453); return lerp(lerp(h.x,h.y,f.x),lerp(h.z,h.w,f.x),f.y); }
  static float3 Turf(float2 q,float close){ float3 o=0; const float2 e=float2(0.35,0); float a=G(q/2.6); o+=float3(a,(G((q+e)/2.6)-a),(G((q+e.yx)/2.6)-a))*float3(0.50,1.5,1.5); if(close>0.01){ float b=G(q/0.42+7),c=G(q/0.42+7+e),d=G(q/0.42+7+e.yx); o+=float3(b,c-b,d-b)*float3(0.32,0.85,0.85)*close; b=G(q/0.075+3); c=G(q/0.075+3+e); d=G(q/0.075+3+e.yx); o+=float3(b,c-b,d-b)*float3(0.18,0.50,0.50)*close*close; o.x+=0.16*(1-close)+0.09*(1-close*close); } else o.x+=0.25; return o; }
  static float3 U(float2 q,float2 r){ q=q*2-1; return float3(q.x*r.x+q.y*r.y,-q.x*r.y+q.y*r.x,0); }
  static void S(Texture2D D,Texture2D N,float2 uv,float2 dx,float2 dy,float sel,out float3 c,out float2 n){ float2 a,b,ra,rb; float m; float4 da,db; P(uv,dx,dy,sel,a,b,ra,rb,m,da,db); c=0; n=0;
    if(m<0.99){ c+=(1-m)*D.SampleGrad(SS,a,da.xy,da.zw).rgb; n+=(1-m)*U(N.SampleGrad(SS,a,da.xy,da.zw).xy,ra).xy; } if(m>0.01){ c+=m*D.SampleGrad(SS,b,db.xy,db.zw).rgb; n+=m*U(N.SampleGrad(SS,b,db.xy,db.zw).xy,rb).xy; } }
  static void T(Texture2D D,Texture2D N,float3 p,float3 dx,float3 dy,float3 w,float sel,out float3 c,out float3 n){ float3 q; float2 m; c=0; n=0;
    if(w.x>0.02){ S(D,N,p.yz,dx.yz,dy.yz,sel,q,m); c+=q*w.x; n+=float3(0,m)*w.x; } if(w.y>0.02){ S(D,N,p.xz,dx.xz,dy.xz,sel,q,m); c+=q*w.y; n+=float3(m.x,0,m.y)*w.y; } if(w.z>0.02){ S(D,N,p.xy,dx.xy,dy.xy,sel,q,m); c+=q*w.z; n+=float3(m,0)*w.z; } }
  // bedded rock keeps its layers level with the bedding, so it is only shifted sideways, never turned
  static void B(Texture2D D,Texture2D N,float3 p,float3 dx,float3 dy,float2 w,float sel,out float3 c,out float3 n){ float l=sel*7,i=floor(l),m=smoothstep(0.3,0.7,l-i); c=0; n=0; float2 k=float2(frac((i+1)*0.618),frac((i+1)*0.377)),h=float2(frac((i+2)*0.618),frac((i+2)*0.377)); float3 q; float2 r;
    if(w.x>0.05){ q=lerp(D.SampleGrad(SS,p.yz+k,dx.yz,dy.yz).rgb,D.SampleGrad(SS,p.yz+h,dx.yz,dy.yz).rgb,m); r=lerp(N.SampleGrad(SS,p.yz+k,dx.yz,dy.yz).xy,N.SampleGrad(SS,p.yz+h,dx.yz,dy.yz).xy,m)*2-1; c+=q*w.x; n+=float3(0,r.x,-r.y)*w.x; }
    if(w.y>0.05){ q=lerp(D.SampleGrad(SS,p.xz+k,dx.xz,dy.xz).rgb,D.SampleGrad(SS,p.xz+h,dx.xz,dy.xz).rgb,m); r=lerp(N.SampleGrad(SS,p.xz+k,dx.xz,dy.xz).xy,N.SampleGrad(SS,p.xz+h,dx.xz,dy.xz).xy,m)*2-1; c+=q*w.y; n+=float3(r.x,0,-r.y)*w.y; } }
  // One palette for everything made of rock: cold grey, pale grey, rust and dark lichen, in patches that ignore the horizon.
  static float3 Tone(float3 p,float3 A,float3 Bc,float3 C,float fine,out float big,out float mid,out float huge){ big=V(p/57+3)*0.62+V(p/19)*0.38; mid=V(p/6.3); huge=V(p/210+7); float3 r=lerp(A,Bc,smoothstep(0.30,0.70,big*0.62+huge*0.38+(fine-0.5)*0.16)); r=lerp(r,C,smoothstep(0.56,0.80,V(p/71+19)*0.6+mid*0.4)*0.60); return r; }
};
const float3 Lm=float3(.3,.59,.11);
'''
ROCK = LIB + r'''
float3 p=Pos*0.01*Scale,n=normalize(Nor),dx=ddx(p),dy=ddy(p); float3 w=pow(abs(n),6); w/=w.x+w.y+w.z; w=saturate(w-0.06); w/=w.x+w.y+w.z; float dist=Dist*0.01;
float fine=R3::V(p/1.7),big,mid,huge; float occ=Occ.r,open=Occ.g,edge=Occ.b; float3 rock=R3::Tone(p,RockA.rgb,RockB.rgb,RockC.rgb,fine,big,mid,huge)*Tint.rgb;
// bare rock: one close scale and one broad scale; tint in patches, never in level bands
float3 c1,n1,c2,n2; R3::T(RockD,RockN,p/5.3,dx/5.3,dy/5.3,w,R3::V(p/9.1),c1,n1); R3::T(RockD,RockN,p.yzx/23.0,dx.yzx/23.0,dy.yzx/23.0,w.yzx,R3::V(p/37.0+11),c2,n2); n2=n2.zxy;
float near=saturate(1-(dist-25)/220); float lum=lerp(dot(c2,Lm),dot(c1,Lm)*0.55+dot(c2,Lm)*0.45,0.35+0.65*near)/0.21; float3 hue=normalize(c1+c2+0.02)*1.732;
rock*=clamp(pow(max(lum,0.05),1.7),0.26,2.2)*lerp(1,hue,0.15);
// some faces show their beds: thin layers of Megascans cliff that dip the same way across a whole mountain
float beds=smoothstep(0.50,0.66,R3::V(p/83+41)*0.65+R3::V(p/21+5)*0.35)*(1-smoothstep(0.45,0.70,abs(n.z)))*Beds; float3 nb=0;
if(beds>0.02){ float3 t=float3(p.x-0.27*p.z,p.y+0.18*p.z,p.z+0.27*p.x-0.18*p.y)/11.0,tx=float3(dx.x-0.27*dx.z,dx.y+0.18*dx.z,dx.z+0.27*dx.x-0.18*dx.y)/11.0,ty=float3(dy.x-0.27*dy.z,dy.y+0.18*dy.z,dy.z+0.27*dy.x-0.18*dy.y)/11.0; float2 wb=w.xy/max(w.x+w.y,0.01); float3 cb; R3::B(BedD,BedN,t,tx,ty,wb,R3::V(p/31+23),cb,nb); float lb=dot(cb,Lm)/0.152; float3 hb=cb/max(dot(cb,Lm),0.01); rock=lerp(rock,rock*clamp(pow(lb,1.6),0.3,2.0)*lerp(1,hb,0.45)*1.06,beds*(0.45+0.55*near)); lum=lerp(lum,lb,beds*0.6); }
float streak=R3::V(float3(p.xy*0.42,p.z*0.022))*0.6+R3::V(float3(p.xy*1.3,p.z*0.05))*0.4; float run=smoothstep(0.55,0.80,streak)*saturate(1-abs(n.z)*2.2)*(0.5+0.5*open)*Streaks; rock*=lerp(1,0.55,run); // rain leaves dark runs down the steep faces
float weather=smoothstep(0.10,0.55,n.z)*smoothstep(0.42,0.68,R3::V(p/13+61)*0.55+fine*0.45)*open; rock*=lerp(1,float3(0.62,0.63,0.58),weather*0.75*Ground); // old lichen on ledges that see the sky
rock*=lerp(1,1.30,smoothstep(0.62,0.95,edge))*lerp(0.55,1,smoothstep(0.05,0.65,occ));
float3 nn=normalize(n+n1*1.7*(0.35+0.65*near)+n2*1.45+nb*1.5*beds);
if(dist<130){ float3 cd,nd; R3::T(RockD,RockN,p/1.15,dx/1.15,dy/1.15,w,R3::V(p/2.3+5),cd,nd); float k=saturate(1-dist/130); rock*=lerp(1,clamp(dot(cd,Lm)/0.21,0.40,1.7),0.8*k); nn=normalize(nn+nd*1.0*k); }
// ground: gravel at the foot of the cliffs, then thin soil, then grass; each edge is ragged and follows the stones
float rough_=(big-0.5)*0.24+(mid-0.5)*0.17+(fine-0.5)*0.10+(saturate(lum*0.5)-0.5)*0.16; float flat_=n.z*0.8+nn.z*0.2; float day=smoothstep(0.10,0.45,open)*Ground; float up=p.z+(big-0.5)*110+(mid-0.5)*30;
float scree=smoothstep(0.66,0.77,flat_+rough_)*day, soil=smoothstep(0.78,0.86,flat_+rough_*0.9)*day*(1-smoothstep(SnowLine-60,SnowLine+30,up)), grass=smoothstep(0.835,0.90,flat_+rough_*0.8)*day*(1-smoothstep(SnowLine-120,SnowLine-10,up));
float band=smoothstep(0.62,0.94,Soil+(mid-0.5)*0.25+(fine-0.5)*0.12)*(1-smoothstep(0.45,0.7,n.z))*(1-smoothstep(18,48,p.z))*Ground; // the cut edge of the soil under the turf
float3 col=rock; if(scree+soil+grass>0.01){ float3 gc,gn,vc,vn,rc,rn; float3 wz=float3(0,0,1); R3::T(GrassD,GrassN,p/3.6,dx/3.6,dy/3.6,wz,R3::V(p/7.7),gc,gn); R3::T(RubbleD,RubbleN,p/4.4,dx/4.4,dy/4.4,wz,R3::V(p/8.9+4),rc,rn); R3::T(GravelD,GravelN,p/2.9,dx/2.9,dy/2.9,wz,R3::V(p/6.1+14),vc,vn);
  float3 stony=lerp(dot(vc,Lm).xxx,vc,0.5)*0.80*lerp(0.62,1.25,big)*lerp(1,clamp(dot(rc,Lm)/0.12,0.4,1.8),0.55); stony*=lerp(1,rock/max(dot(rock,Lm),0.02),0.35); float gl=dot(gc,Lm); float g2=saturate(grass+(gl-0.12)*1.2*grass*(1-grass)*4); float3 soft_=lerp(gl.xxx,gc,0.42); float3 tf=R3::Turf(p.xy,saturate(1.15-dist/75)); float3 dry=lerp(soft_*float3(0.80,0.80,0.60),soft_*float3(1.14,1.00,0.74),smoothstep(0.30,0.72,huge*0.45+mid*0.35+fine*0.2)); dry*=lerp(0.55,1.12,R3::V(p/31+2)*0.6+R3::V(p/3.1+9)*0.4)*lerp(0.8,1.25,saturate(gl*4)); dry*=lerp(0.72,1.22,smoothstep(0.28,0.72,tf.x))*lerp(float3(0.95,1.02,0.95),float3(1.06,0.99,0.92),tf.x);
  col=lerp(col,stony,scree*0.92); nn=normalize(lerp(nn,normalize(n+vn*0.9+rn*0.5),scree)); col=lerp(col,rc*0.75,soil*0.8); col=lerp(col,dry,g2); nn=normalize(lerp(nn,normalize(n+gn*0.8-float3(tf.yz*0.6,0)),g2)); }
float3 earth=float3(0.105,0.073,0.047)*(0.7+0.6*fine)*clamp(lum,0.5,1.5); col=lerp(col,earth,band*0.85);
// water: close to a fall the rock is dark, shiny and green
float spray=WetAt.z>0?saturate(1.15-length(float3(WP.xy*0.01-WetAt.xy,min(0,WP.z*0.01+140)*0.35))/WetAt.z)*smoothstep(0.25,0.75,mid*0.5+big*0.3+0.35):0;
// moss: cushions in cracks and on shaded ledges below the snow, thicker where it is damp
float below=saturate(1-open*3)*saturate(-n.z*1.2+0.35)*Ground; float damp=saturate((0.62-occ)*1.7+(0.5-edge)*0.9)+spray*0.9+below*0.35; float cushion=R3::V(p/2.2+31)*0.55+R3::V(p/0.55+17)*0.30+(1-saturate(lum*0.6))*0.25;
float moss=Moss*Ground*smoothstep(0.52,0.78,cushion*0.62+damp*0.62+(big-0.5)*0.55)*smoothstep(-0.35,0.35,n.z+0.35*damp)*(1-smoothstep(SnowLine-110,SnowLine-5,up))*(1-grass);
col=lerp(col,col*float3(0.86,0.90,0.88),below); float3 mc=lerp(float3(0.030,0.044,0.014),float3(0.095,0.115,0.036),saturate(cushion*1.2-0.2)); col=lerp(col,mc,moss*0.88); nn=normalize(lerp(nn,n,moss*0.55)); col=lerp(col,float3(0.060,0.078,0.036)*(0.6+0.9*mid),band*smoothstep(0.55,0.75,mid)*0.6);
// snow lies on ledges and flats that see the sky, thins on slopes, gathers in hollows, and its edge breaks up on the stones that stick out
float cold=smoothstep(SnowLine-60,SnowLine+110,up), lie=smoothstep(0.54,0.64,n.z*0.80+nn.z*0.20+(big-0.5)*0.20+(mid-0.5)*0.12+(0.5-edge)*0.18-0.13*(1-cold)-(saturate(lum*0.5)-0.42)*0.16+(fine-0.5)*0.05); float snow=Snow*lie*saturate(cold+SnowAll)*smoothstep(0.12,0.42,open);
float3 cs,ns; R3::T(SnowN,SnowN,p/6.0,dx/6.0,dy/6.0,float3(0,0,1),R3::V(p/11.0),cs,ns); float drift=R3::V(float3(p.x*0.16+p.y*0.05,p.y*0.55-p.x*0.12,p.z*0.2)); col=lerp(col,lerp(float3(0.52,0.58,0.67),float3(0.72,0.74,0.765),smoothstep(0.35,0.9,occ))*lerp(0.93,1.02,drift),snow); nn=normalize(lerp(nn,normalize(n+ns*0.75),snow));
float wet=saturate(Wet+below*0.35+spray+run*0.35)*(1-snow); Rough=lerp(lerp(clamp(0.93-0.20*saturate(lum-0.7),0.62,0.95),0.95,max(grass,moss)),0.70,snow); Rough=lerp(Rough,Rough*0.45,wet*(1-moss*0.6)); col*=lerp(1,0.62,wet); AO=lerp(0.50,1,smoothstep(0.0,0.7,occ)); Normal=nn; return saturate(col);
'''
# Megascans rocks: their own scanned colour and relief, brought to the mountain's palette, with the same moss, wet and snow on top
CLIFF = LIB + r'''
float3 p=WP*0.01,n=normalize(Nor),dx=ddx(p),dy=ddy(p); float dist=Dist*0.01; float3 w=pow(abs(n),6); w/=w.x+w.y+w.z; w=saturate(w-0.06); w/=w.x+w.y+w.z;
float fine=R3::V(p/1.7),big,mid,huge; float3 tone=R3::Tone(p,RockA.rgb,RockB.rgb,RockC.rgb,fine,big,mid,huge)*Hue; float la=dot(Alb,Lm); float lum=la/Mean; float3 hue=Alb/max(la,0.01);
float3 rock=tone*clamp(pow(max(lum,0.05),1.55),0.18,2.2)*lerp(1,hue,0.30)*Dim; float3 nn=normalize(lerp(n,PixN,1.0));
// close up the scan runs out of detail at this size, so a fine rock surface takes over
if(dist<150){ float3 cd,nd; R3::T(RockD,RockN,p/1.6,dx/1.6,dy/1.6,w,R3::V(p/2.9+5),cd,nd); float k=saturate(1-dist/150); rock*=lerp(1,clamp(dot(cd,Lm)/0.21,0.45,1.6),0.65*k); nn=normalize(nn+nd*0.8*k); }
float streak=R3::V(float3(p.xy*0.42,p.z*0.022))*0.6+R3::V(float3(p.xy*1.3,p.z*0.05))*0.4; float run=smoothstep(0.55,0.80,streak)*saturate(1-abs(n.z)*2.2); rock*=lerp(1,0.62,run);
float weather=smoothstep(0.10,0.55,n.z)*smoothstep(0.42,0.68,R3::V(p/13+61)*0.55+fine*0.45); rock*=lerp(1,float3(0.66,0.67,0.62),weather*0.6);
float up=p.z+(big-0.5)*110+(mid-0.5)*30, line_=Line; float hollow=saturate(0.9-lum); float spray=WetAt.z>0?saturate(1.15-length(float3(p.xy-WetAt.xy,min(0,p.z+140)*0.35))/WetAt.z):0;
float cushion=R3::V(p/2.2+31)*0.55+R3::V(p/0.55+17)*0.30+hollow*0.5; float moss=Moss*smoothstep(0.56,0.80,cushion*0.72+spray*0.5+(big-0.5)*0.5+n.z*0.16)*smoothstep(-0.10,0.45,nn.z)*(1-smoothstep(line_-110,line_-5,up)); float3 mc=lerp(float3(0.030,0.044,0.014),float3(0.095,0.115,0.036),saturate(cushion*1.2-0.2)); float3 col=lerp(rock,mc,moss*0.85); nn=normalize(lerp(nn,n,moss*0.4));
float cold=smoothstep(line_-60,line_+110,up), lie=smoothstep(0.50,0.62,n.z*0.45+nn.z*0.55+(big-0.5)*0.20+(mid-0.5)*0.12-0.13*(1-cold)-(saturate(lum*0.5)-0.42)*0.14); float snow=Snow*lie*saturate(cold+SnowAll); col=lerp(col,float3(0.70,0.72,0.75),snow); nn=normalize(lerp(nn,n,snow*0.6));
float wet=saturate(spray+run*0.3)*(1-snow); Rough=lerp(lerp(clamp(0.92-0.20*saturate(lum-0.7),0.6,0.95),0.95,moss),0.70,snow)*lerp(1,0.45,wet*(1-moss*0.6)); col*=lerp(1,0.62,wet); AO=lerp(0.6,1,saturate(lum*0.9)); Normal=nn; return saturate(col);
'''
PAL = dict(RockA=(0.074, 0.077, 0.083, 1), RockB=(0.205, 0.205, 0.203, 1), RockC=(0.185, 0.150, 0.112, 1)); FLAGS = ('used_with_nanite', 'used_with_instanced_static_meshes', 'used_with_niagara_mesh_particles')
def wire(g, c): g.out(c, 'BASE_COLOR'); g.out(c, 'ROUGHNESS', 'Rough'); g.out(c, 'AMBIENT_OCCLUSION', 'AO'); g.out(g.node('Constant', r=0.35), 'SPECULAR')
def rock(path):
    m = material(path); g = Graph(m); m.set_editor_property('tangent_space_normal', False); [m.set_editor_property(k, True) for k in FLAGS]; S, D = unreal.MaterialVectorCoordTransformSource, unreal.MaterialVectorCoordTransform
    pos = g.node('TransformPosition', transform_source_type=unreal.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_WORLD, transform_type=unreal.MaterialPositionTransformSource.TRANSFORMPOSSOURCE_LOCAL); wp = g.node('WorldPosition'); g.link(wp, pos)
    nor = g.node('Transform', transform_source_type=S.TRANSFORMSOURCE_WORLD, transform_type=D.TRANSFORM_LOCAL); g.link(g.node('VertexNormalWS'), nor); vc = g.node('VertexColor')
    I = dict(Pos=pos, WP=wp, Nor=nor, Dist=g.node('PixelDepth'), Occ=vc, Soil=(vc, 'A'), RockD=g.tex(T+'/T_rock_face_03_diff'), RockN=g.tex(T+'/T_rock_face_03_nor', True), BedD=g.tex(X+'T_CliffB_D'), BedN=g.tex(X+'T_CliffB_N', True), GravelD=g.tex(X+'T_Gravel_D'), GravelN=g.tex(X+'T_Gravel_N', True), GrassD=g.tex(GRASS+'B'), GrassN=g.tex(GRASS+'N', True), RubbleD=g.tex(RUBBLE+'B'), RubbleN=g.tex(RUBBLE+'N', True), SnowN=g.tex(T+'/T_Snow_nor', True))
    for k, v in PAL.items(): I[k] = g.vector(k, v)
    I['WetAt'] = g.vector('WetAt', (0, 0, 0, 0)); I['Tint'] = g.vector('Tint', (1, 1, 1, 1))
    for k, v in dict(Scale=1, Snow=1, SnowLine=150, SnowAll=0, Ground=1, Wet=0, Streaks=1, Beds=1, Moss=1).items(): I[k] = g.scalar(k, v)
    c = g.code(ROCK, I, 3, (('Rough', 1), ('AO', 1), ('Normal', 3))); wire(g, c); back = g.node('Transform', transform_source_type=S.TRANSFORMSOURCE_LOCAL, transform_type=D.TRANSFORM_WORLD); g.link(c, back, '', 'Normal'); g.out(back, 'NORMAL'); g.done(); return m
def cliff(path, packed=False):
    # packed: five of the largest rocks keep relief in two channels of a mixed texture instead of a normal map
    m = material(path); g = Graph(m); m.set_editor_property('tangent_space_normal', False); [m.set_editor_property(k, True) for k in FLAGS]; Y = unreal.MaterialSamplerType; t0 = '/Game/MS/3D/Massive_Nordic_Coastal_Cliff_vefkehbva/T_Massive_Nordic_Coastal_Cliff_vefkehbva_'
    if packed: t0 = '/Game/MS/3D/Massive_Nordic_Coastal_Cliff_ullqbb1ga/Smart/T_ullqbb1ga_'
    nt = EAL.load_asset(t0+('NRH' if packed else 'N')); al = g.node('TextureSampleParameter2D', parameter_name='Albedo', texture=EAL.load_asset(t0+('C' if packed else 'D')), sampler_type=Y.SAMPLERTYPE_VIRTUAL_COLOR); no = g.node('TextureSampleParameter2D', parameter_name='Normal', texture=nt, sampler_type=Y.SAMPLERTYPE_VIRTUAL_MASKS if packed and nt.compression_settings == unreal.TextureCompressionSettings.TC_MASKS else Y.SAMPLERTYPE_VIRTUAL_LINEAR_COLOR if packed else Y.SAMPLERTYPE_VIRTUAL_NORMAL)
    if packed: log('packed', str(nt.compression_settings), 'srgb', nt.srgb, 'streamed in tiles', nt.virtual_texture_streaming); no = g.code('float2 q=T.xy*2-1; return float3(q,sqrt(saturate(1-dot(q,q))));', dict(T=(no, 'RGB')), 3)
    tw = g.node('Transform', transform_source_type=unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_TANGENT, transform_type=unreal.MaterialVectorCoordTransform.TRANSFORM_WORLD); g.link(no, tw, '', '' if packed else 'RGB')
    I = dict(WP=g.node('WorldPosition'), Nor=g.node('VertexNormalWS'), PixN=tw, Alb=(al, 'RGB'), Dist=g.node('PixelDepth'), RockD=g.tex(T+'/T_rock_face_03_diff'), RockN=g.tex(T+'/T_rock_face_03_nor', True), Line=g.node('PerInstanceCustomData', data_index=0, const_default_value=150.0), Hue=g.node('PerInstanceCustomData3Vector', data_index=1, const_default_value=unreal.LinearColor(1, 1, 1, 1)))
    for k, v in PAL.items(): I[k] = g.vector(k, v)
    I['WetAt'] = g.vector('WetAt', (0, 0, 0, 0))
    for k, v in dict(Mean=0.15, Dim=0.66, Snow=1, SnowAll=0, Moss=1).items(): I[k] = g.scalar(k, v)
    c = g.code(CLIFF, I, 3, (('Rough', 1), ('AO', 1), ('Normal', 3))); wire(g, c); g.out(c, 'NORMAL', 'Normal'); g.done(); return m
def inst(n, parent, tex={}, **kw):
    i = instance(W+'/MI_'+n, parent)
    for k, v in tex.items(): MEL.set_material_instance_texture_parameter_value(i, k, EAL.load_asset(v))
    for k, v in kw.items(): MEL.set_material_instance_vector_parameter_value(i, k, unreal.LinearColor(*v)) if isinstance(v, tuple) else MEL.set_material_instance_scalar_parameter_value(i, k, v)
    MEL.update_material_instance(i); EAL.save_loaded_asset(i); return i
STONE = json.load(open(P+'ArtSource/Cliffs/stone.json')) # every island is made of its own kind of stone
WET = tuple(json.load(open(P+'ArtSource/Cliffs/wet.json'))) if os.path.exists(P+'ArtSource/Cliffs/wet.json') else (0, 0, 0, 0)
if want('rock'):
    M = rock(W+'/M_Rock3'); inst('Mountain', M, WetAt=WET); [inst('Mountain_'+n, M, WetAt=WET, Tint=(*c, 1.0)) for n, c in STONE.items()]; inst('Chunk', M, SnowLine=900.0, Ground=0.6); inst('Debris', M, Snow=0.0, Ground=0.0, Streaks=0.0, Moss=0.0); inst('Stone', M, RockA=(0.15, 0.14, 0.12, 1), RockB=(0.29, 0.265, 0.225, 1), Scale=4.0, Ground=0.0, SnowLine=4000.0, Streaks=0.0, Beds=0.0, Moss=0.0); log('ROCK3 OK')
if want('cliff'):
    M = cliff(W+'/M_Cliff3'); M2 = cliff(W+'/M_Cliff3P', True); K = json.load(open(P+'ArtSource/Cliffs/kit.json')); L = json.load(open(P+'ArtSource/Cliffs/mean.json')) if os.path.exists(P+'ArtSource/Cliffs/mean.json') else {}
    for p, v in K.items():
        t = next((x['tx'] for x in v['mats'] if x['tx'].get('Albedo') and x['tx'].get('Normal')), None); u = next((x['tx'] for x in v['mats'] if x['tx'].get('Unique_BaseColor')), None); n = 'R_'+p.split('/')[4].rsplit('_', 1)[1]
        if u: inst(n+'_S', M2, dict(Albedo=u['Unique_BaseColor'], Normal=u['Unique_Normal']), WetAt=WET, Mean=L.get(p, 0.15))
        elif t: inst(n, M, dict(Albedo=t['Albedo'], Normal=t['Normal']), WetAt=WET, Mean=L.get(p, 0.15))
        else: log('NO TEXTURES', p.split('/')[-1], json.dumps([x['tx'] for x in v['mats']])[:300])
    log('CLIFF3 OK')
log('WORLD3 DONE')
