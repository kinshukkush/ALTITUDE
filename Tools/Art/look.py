"""Quick grey preview of generated shapes without opening Unreal. Usage: look.py out.png file.glb[:yaw:pitch:zoom] ..."""
import sys, json, struct, numpy as np
from numba import njit
from PIL import Image
def load(f):
    b = open(f, 'rb').read(); k = struct.unpack('<I', b[12:16])[0]; g = json.loads(b[20:20+k]); o = 28+k; v = [b[o+x['byteOffset']:o+x['byteOffset']+x['byteLength']] for x in g['bufferViews']]; V = np.frombuffer(v[0], '<f4').reshape(-1, 3); N = np.frombuffer(v[1], '<f4').reshape(-1, 3); C = np.frombuffer(v[3], 'u1').reshape(-1, 4); T = np.frombuffer(v[4], '<u4').reshape(-1, 3); return V[:, [0, 2, 1]].astype(float), N[:, [0, 2, 1]].astype(float), C[:, :3]/255., T.astype(np.int64)
@njit
def draw(P, S, T, W, H):
    Z = np.full((H, W), 1e18); I = np.full((H, W, 3), 0.62)
    for a, b, c in T:
        x0, y0, z0 = P[a]; x1, y1, z1 = P[b]; x2, y2, z2 = P[c]; ar = (x1-x0)*(y2-y0)-(x2-x0)*(y1-y0)
        if abs(ar) < 1e-12 or min(z0, z1, z2) < 1: continue
        for y in range(max(0, int(min(y0, y1, y2))), min(H, int(max(y0, y1, y2))+2)):
            for x in range(max(0, int(min(x0, x1, x2))), min(W, int(max(x0, x1, x2))+2)):
                u = ((x1-x)*(y2-y)-(x2-x)*(y1-y))/ar; v = ((x2-x)*(y0-y)-(x0-x)*(y2-y))/ar; w = 1-u-v
                if u < -1e-6 or v < -1e-6 or w < -1e-6: continue
                z = u*z0+v*z1+w*z2
                if z < Z[y, x]: Z[y, x] = z; I[y, x] = u*S[a]+v*S[b]+w*S[c]
    return I
out = sys.argv[1]; ims = []
for a in sys.argv[2:]:
    f, *o = a.split(':'); yaw, pitch, zoom = [float(v) for v in o]+[30, 10, 1][len(o):]; V, N, C, T = load(f); c = (V.min(0)+V.max(0))/2; R = np.linalg.norm(V.max(0)-V.min(0))/2; y, p = np.radians(yaw), np.radians(pitch); W, H = 1500, 950
    F = np.array([np.cos(y)*np.cos(p), np.sin(y)*np.cos(p), -np.sin(p)]); Rt = np.array([-np.sin(y), np.cos(y), 0]); U = np.cross(F, Rt); E = c-F*R*2.6/zoom; q = V-E; z = q@F; P = np.stack([W/2+q@Rt/z*W*1.35, H/2-q@U/z*W*1.35, z], 1); L = np.array([-0.5, 0.6, 0.62]); L = Rt*-0.55-F*0.45+np.array([0, 0, 0.7]); L /= np.linalg.norm(L); lit = np.clip(N@L, 0, 1)[:, None]
    base = np.array([0.42, 0.40, 0.37])*(0.25+0.75*C[:, :1]); up = np.clip((N[:, 2:]-0.72)/0.12, 0, 1)*C[:, 1:2]; base = base*(1-up)+np.array([0.36, 0.42, 0.24])*up; S = base*(lit*1.5*(0.3+0.7*C[:, :1])+0.45*(0.6+0.4*N[:, 2:])*C[:, :1]+0.08); ims.append((np.clip(draw(P, S, T, W, H), 0, 1)**(1/1.9)*255).astype('u1'))
n = 2 if len(ims) > 1 else 1; ims += [ims[-1]*0]*(-len(ims) % n); Image.fromarray(np.concatenate([np.concatenate(ims[i:i+n], 1) for i in range(0, len(ims), n)], 0)).save(out)
