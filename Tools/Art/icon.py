"""Draw the game's icon and the picture behind the Mac installer window. Writes ArtSource/Icon, Build/Windows/Application.ico and Build/Mac/Resources/Assets.xcassets. Needs numpy and pillow."""
import json, math, os, numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont
R = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'); O = R+'/ArtSource/Icon/'; os.makedirs(O, exist_ok=True); S = 2048
def sky(w, h, top, low): y = np.linspace(0, 1, h)[:, None, None]; return Image.fromarray((np.broadcast_to(np.array(top)*(1-y)+np.array(low)*y, (h, w, 3))).astype('u1'))
def ridge(w, h, base, high, seed, k=9): r = np.random.default_rng(seed); x = np.linspace(0, 1, 160); y = sum(np.interp(x, np.linspace(0, 1, k*2**i), r.uniform(-1, 1, k*2**i))*0.5**i for i in range(4)); return [(0, h)]+[(a*w, h*(base-high*(0.5+0.5*b))) for a, b in zip(x, y/1.6)]+[(w, h)]
def wing(d, cx, cy, s, tilt, body, edge):
    c, n = math.cos(tilt), math.sin(tilt); P = lambda q: [(cx+s*(x*c-y*n), cy+s*(x*n+y*c)) for x, y in q]
    d.polygon(P([(0, -1.0), (1.02, 0.62), (0.98, 0.78), (0.42, 0.60), (0.16, 0.74), (-0.16, 0.74), (-0.42, 0.60), (-0.98, 0.78), (-1.02, 0.62)]), fill=body); d.polygon(P([(0, -1.0), (1.02, 0.62), (0.98, 0.78), (0.42, 0.60), (0.16, 0.74), (0, 0.74)]), fill=edge); d.polygon(P([(0, -0.74), (0.13, -0.10), (0.10, 0.66), (-0.10, 0.66), (-0.13, -0.10)]), fill=(24, 30, 40)); d.polygon(P([(0, -0.60), (0.06, -0.22), (0, -0.10), (-0.06, -0.22)]), fill=(120, 214, 255))
def picture():
    im = sky(S, S, (16, 32, 64), (232, 150, 92)).convert('RGBA'); d = ImageDraw.Draw(im); g = Image.new('RGBA', (S, S)); ImageDraw.Draw(g).ellipse((S*.50, S*.40, S*.98, S*.88), fill=(255, 214, 150, 190)); im.alpha_composite(g.filter(ImageFilter.GaussianBlur(S*.07))); d = ImageDraw.Draw(im)
    for b, h, sd, col in ((.80, .26, 4, (92, 98, 132)), (.90, .24, 9, (54, 60, 88)), (1.0, .20, 15, (24, 28, 44))): d.polygon(ridge(S, S, b, h, sd), fill=col)
    sh = Image.new('RGBA', (S, S)); wing(ImageDraw.Draw(sh), S*.50, S*.50, S*.35, math.radians(24), (0, 0, 0, 150), (0, 0, 0, 150)); im.alpha_composite(sh.filter(ImageFilter.GaussianBlur(S*.03))); wing(ImageDraw.Draw(im), S*.49, S*.46, S*.35, math.radians(24), (246, 248, 250), (188, 200, 214)); return im
def rounded(im, pad, rad): w = im.width; m = Image.new('L', (w, w)); ImageDraw.Draw(m).rounded_rectangle((pad, pad, w-pad, w-pad), rad, fill=255); k = im.resize((w-2*pad,)*2, Image.LANCZOS); o = Image.new('RGBA', (w, w)); q = Image.new('RGBA', (w, w)); q.paste(k, (pad, pad)); o.paste(q, (0, 0), m); return o
im = picture(); full = im.resize((1024, 1024), Image.LANCZOS); full.convert('RGB').save(O+'icon.png'); mac = rounded(im, int(S*.098), int(S*.185)).resize((1024, 1024), Image.LANCZOS); mac.save(O+'icon_mac.png')
os.makedirs(R+'/Build/Windows', exist_ok=True); rounded(im, 0, int(S*.16)).resize((256, 256), Image.LANCZOS).save(R+'/Build/Windows/Application.ico', sizes=[(n, n) for n in (16, 24, 32, 48, 64, 128, 256)])
C = R+'/Build/Mac/Resources/Assets.xcassets'; A = C+'/AppIcon.appiconset'; os.makedirs(A, exist_ok=True); info = dict(author='xcode', version=1); L = []
for pt in (16, 32, 128, 256, 512):
    for k in (1, 2): f = f'icon_{pt}x{pt}{"@2x" if k == 2 else ""}.png'; mac.resize((pt*k,)*2, Image.LANCZOS).save(f'{A}/{f}'); L.append(dict(filename=f, idiom='mac', scale=f'{k}x', size=f'{pt}x{pt}'))
json.dump(dict(images=L, info=info), open(A+'/Contents.json', 'w'), indent=1); json.dump(dict(info=info), open(C+'/Contents.json', 'w'), indent=1)
# the installer window: 660 x 420 points, drawn at twice the size
W, H = 1320, 840; b = sky(W, H, (14, 22, 38), (44, 58, 84)).convert('RGBA'); d = ImageDraw.Draw(b)
for q, h, sd, col in ((.96, .20, 21, (30, 40, 60)), (1.04, .18, 27, (18, 24, 38))): d.polygon(ridge(W, H, q, h, sd, 14), fill=col)
font = lambda z: next((ImageFont.truetype(p, z) for p in ('/System/Library/Fonts/HelveticaNeue.ttc', '/System/Library/Fonts/Helvetica.ttc') if os.path.exists(p)), ImageFont.load_default())
d.text((W/2, 110), 'A L T I T U D E', font=font(64), fill=(240, 246, 252), anchor='mm'); d.text((W/2, 176), 'Drag the game onto the Applications folder', font=font(28), fill=(164, 184, 208), anchor='mm'); y = 440
d.line((590, y, 712, y), fill=(120, 214, 255), width=8); d.polygon([(734, y), (700, y-22), (700, y+22)], fill=(120, 214, 255)); b.convert('RGB').save(O+'dmg@2x.png'); b.convert('RGB').resize((W//2, H//2), Image.LANCZOS).save(O+'dmg.png'); print('ICONS OK')
