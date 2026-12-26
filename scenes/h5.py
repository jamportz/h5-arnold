"""h5.py -- writes H5 as USD: h5.usda and h5_small.usda (the two robots: parts, looks, and two variant sets, what he wears and its colour), studio.usda
(the set) and shots/*.usda, a few overrides each. Run it again and only these files change; anything an artist keeps in a layer of their own stays theirs."""
import os, sys, math
import numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from usdkit import *
HERE = os.path.dirname(os.path.abspath(__file__)); V = lambda *a: np.array(a, float); unit = lambda v: np.asarray(v, float) / np.linalg.norm(v)
sin = lambda a: math.sin(math.radians(a)); cos = lambda a: math.cos(math.radians(a)); mix = lambda a, b, t: a + (b - a) * t; side = lambda sg: V(sg, 1, 1)

COLOURS = {      # wool, the light in the yarn, and the paper behind
    'stone':    ((0.870, 0.860, 0.840), (1.00, 0.52, 0.17), (0.250, 0.295, 0.262)),
    'oat':      ((0.950, 0.885, 0.775), (1.00, 0.52, 0.17), (0.440, 0.300, 0.190)),
    'clay':     ((0.780, 0.235, 0.110), (1.00, 0.58, 0.27), (0.480, 0.185, 0.110)),
    'moss':     ((0.300, 0.375, 0.160), (1.00, 0.74, 0.30), (0.225, 0.270, 0.145)),
    'ink':      ((0.060, 0.092, 0.175), (0.55, 0.78, 1.00), (0.080, 0.125, 0.215)),
    'marigold': ((0.960, 0.440, 0.030), (1.00, 0.86, 0.55), (0.700, 0.330, 0.045)),
}
PAPERS = {**{n: c[2] for n, c in COLOURS.items()}, 'white': (0.60, 0.59, 0.575), 'sky': (0.235, 0.330, 0.400), 'rose': (0.560, 0.330, 0.270)}
WHITE = (0.895, 0.890, 0.875)

# ---------------------------------------------------------------- shaders of his own, in OSL
SMILE = '''// The smile and the blush: light under the skin of his face, in the head's own centimetres.
shader h5_face(float smile = 1 [[ string help = "-1 sad to 1 glad" ]], float blush = 0.5, float width = 0.17, color warm = color(1, 0.44, 0.105), color rose = color(1, 0.20, 0.12), float level = 1, output color out = 0)
{
    point p = transform("object", P); out = 0;
    if (p[2] > 0) {
        float half_w = 2.35, u = p[0] / half_w, s = 1.28 * smile, y = p[1] + 6.45 - s * (u * u - 0.5), k = 2 * s * u / half_w;
        float d = abs(y) / sqrt(1 + k * k), over = max(abs(p[0]) - half_w, 0); d = sqrt(d * d + over * over) / width;
        float line = 1 - smoothstep(0.72, 1.25, d), halo = 0.11 * exp(-0.55 * d) + 0.020 * exp(-0.13 * d);
        float cx = (abs(p[0]) - 11.75) / 1.95, cy = (p[1] + 5.55) / 1.25;
        out = level * (warm * (line + halo) + rose * blush * 0.40 * exp(-(cx * cx + cy * cy)));
    }
}'''
WOOL = '''// Wool: no two fibres quite the same shade
shader h5_wool(float tint = 0.5, color shade = color(0.6), float vary = 0.22, output color out = 0) { out = shade * (1 + vary * (2 * tint - 1)); }'''
CORD = '''// Yarn that carries light: a clear sheath round a bright core, so it is brightest down the middle and deeper in colour at its edges
shader h5_cord(color light = color(1, 0.52, 0.17), float level = 1, output color out = 0)
{
    float f = clamp(abs(dot(normalize(N), normalize(I))), 0, 1); color core = mix(light, color(1, 0.93, 0.82), 0.40); out = level * mix(light * light * 0.22, core, pow(f, 2.6));
}'''
WEAVE = '''// Cloth seen from farther off than its threads: a plain weave, in the part's own centimetres
shader h5_weave(color shade = color(0.4), float pitch = 0.09, float depth = 0.30, output color out = 0)
{
    point p = transform("object", P); normal n = transform("object", N); n = normalize(n); float ax = abs(n[0]), ay = abs(n[1]), az = abs(n[2]); float s, w; if (ax > ay && ax > az) { s = p[2]; w = p[1]; } else if (ay > az) { s = p[0]; w = p[2]; } else { s = p[0]; w = p[1]; }
    s /= pitch; w /= pitch; float a = 0.5 + 0.5 * cos(M_2PI * s) * cos(M_2PI * w), t = noise("cell", floor(s * 2), 3) * 0.6 + noise("cell", floor(w * 2), 7) * 0.4; out = shade * (1 - depth * a) * (0.88 + 0.24 * t);
}'''
HEATHER = '''// Heather yarn: every fibre is of one plain colour, and the colour of the cloth is what they come to together. tint: a fibre's own number; over 1 it is of a fleck.
// Where a fibre knows how far along it we are (a close look), it has the scales that wool has, eleven thousandths of a millimetre apart
shader h5_heather(float tint = 0.5, float along = -1, color a = color(0.02, 0.26, 0.42), float some_a = 0.46, color b = color(0.72, 0.56, 0.03), float some_b = 0.44, color c = color(0.86, 0.82, 0.72), float some_c = 0.07, color d = color(0.62, 0.13, 0.03), float vary = 0.20, float scale = 0.0011, output color out = 0)
{
    if (tint < 0) { out = 0.85 * (some_a * a + some_b * b + some_c * c + (1 - some_a - some_b - some_c) * d); return; }      // the lining has none
    float t = tint, w = 1 + vary * (2 * mod(t * 97.13, 1) - 1); if (t >= 1) { float k = floor(t); out = w * (k < 2 ? color(0.86, 0.30, 0.03) : k < 3 ? color(0.88, 0.84, 0.74) : k < 4 ? color(0.10, 0.42, 0.62) : color(0.78, 0.60, 0.06)); }
    else out = w * (t < some_a ? a : t < some_a + some_b ? b : t < some_a + some_b + some_c ? c : d);
    float px = max(length(Dx(P)), length(Dy(P))), near = 1 - smoothstep(0.12 * scale, 0.5 * scale, px); if (along >= 0 && near > 0) { float s = along / scale + 0.9 * noise("snoise", N * 1.6 + vector(t * 40), along / (3 * scale)); float f = s - floor(s); out *= mix(1, 0.90 + 0.20 * cellnoise(floor(s), t * 100) - 0.55 * smoothstep(0.80, 0.97, f) + 0.25 * smoothstep(0.16, 0.0, f), near); }
}'''
TINT = {'tint': ('user_data_float', dict(attribute='tint', default=0.5))}
fuzz = lambda wool: tuple(min(1.0, x * 1.25 + 0.08) for x in wool)
def wool_look(s, path, wool): material(s, path, nodes={**TINT, 'shade': ('osl', dict(code=WOOL, tint='@tint', shade=wool))}, base_color='@shade', base_diffuse_roughness=0.7, specular_roughness=0.55, specular_weight=0.35, fuzz_weight=0.35, fuzz_roughness=0.6, fuzz_color=fuzz(wool))
def heather_look(s, path, **k): material(s, path, nodes={'tint': ('user_data_float', dict(attribute='tint', default=-1.0)), 'far_along': ('user_data_float', dict(attribute='along', default=-1.0)), 'shade': ('osl', dict(code=HEATHER, tint='@tint', along='@far_along', **k))}, base_color='@shade', base_diffuse_roughness=0.6, specular_roughness=0.42, specular_weight=0.55, specular_ior=1.55)
def cloth_look(s, path, shade, pitch=0.09, f=0.35, depth=0.30): material(s, path, nodes={'weave': ('osl', dict(code=WEAVE, shade=shade, pitch=pitch, depth=depth))}, base_color='@weave', base_diffuse_roughness=0.6, specular_roughness=0.6, specular_weight=0.45, fuzz_weight=f, fuzz_roughness=0.55, fuzz_color=fuzz(shade))

def looks(s, R):
    L = R + '/looks'; UsdGeom.Scope.Define(s, L); wool, light, _ = COLOURS['stone']; M = lambda n, node='openpbr_surface', nodes=None, **k: material(s, f'{L}/{n}', node, nodes, **k)
    # white plastic, as on every H since the first: a clear coat over a little depth
    gloss = dict(base_color=WHITE, base_diffuse_roughness=0.0, specular_roughness=0.30, specular_ior=1.5, subsurface_weight=0.80, subsurface_color=WHITE, subsurface_radius=0.42, subsurface_radius_scale=(1.0, 0.80, 0.62), coat_weight=1.0, coat_roughness=0.055, coat_ior=1.5, coat_darkening=0.35)
    M('face', nodes={'light': ('osl', dict(code=SMILE, smile=1.0, blush=0.5, level=1.0))}, emission_luminance=5000.0, emission_color='@light', **gloss); M('white', **gloss)
    M('lid', **dict(gloss, base_color=(0.80, 0.795, 0.78), subsurface_color=(0.80, 0.795, 0.78), specular_roughness=0.36, coat_weight=0.55, coat_roughness=0.13, subsurface_radius=0.25)); M('eyewhite', **dict(gloss, base_color=(0.80, 0.80, 0.80), subsurface_color=(0.80, 0.80, 0.80), subsurface_radius=0.30, coat_roughness=0.02))
    M('dark', base_color=(0.018, 0.018, 0.019), specular_roughness=0.42); M('black', base_color=(0.006, 0.006, 0.007), specular_roughness=0.5, specular_weight=0.35); M('graphite', base_color=(0.040, 0.040, 0.043), specular_roughness=0.36)
    M('chrome', base_color=(0.940, 0.940, 0.950), base_metalness=1.0, specular_roughness=0.045); M('copper', base_color=(0.940, 0.560, 0.385), base_metalness=1.0, specular_roughness=0.20); M('anodised', base_color=(0.95, 0.30, 0.045), base_metalness=1.0, specular_roughness=0.26)
    M('crystal', base_weight=0.0, transmission_weight=1.0, specular_roughness=0.0, specular_ior=1.53, transmission_shadow_density=0.0)
    M('lens', base_color=(0.003, 0.0025, 0.004), specular_roughness=0.0, specular_ior=1.85, thin_film_weight=1.0, thin_film_thickness=0.315, thin_film_ior=1.38); M('halo', base_color=(0.7, 0.69, 0.68), emission_luminance=3800.0, emission_color=(1.0, 0.90, 0.80)); M('earglow', base_color=(0.7, 0.7, 0.7), emission_luminance=3000.0, emission_color=(1.0, 0.70, 0.40))
    cloth_look(s, L + '/earcloth', (0.52, 0.505, 0.475)); M('orange', base_color=(0.86, 0.235, 0.022), specular_roughness=0.55, specular_weight=0.6, fuzz_weight=0.25, fuzz_color=(1.0, 0.62, 0.35))
    M('clear', base_weight=0.0, transmission_weight=1.0, transmission_color=(0.985, 0.965, 0.945), transmission_depth=2.0, specular_roughness=0.05, specular_ior=1.41, transmission_shadow_density=0.15); M('ceramic', base_color=(0.84, 0.83, 0.805), specular_roughness=0.26, coat_weight=0.6, coat_roughness=0.08)
    M('silicone', base_color=(0.880, 0.858, 0.830), specular_roughness=0.36, specular_ior=1.41, subsurface_weight=1.0, subsurface_color=(0.905, 0.878, 0.846), subsurface_radius=0.95, subsurface_radius_scale=(1.0, 0.72, 0.52))      # milk-white and soft; for the close-ups it was cast clear, with all that is in it
    M('nail', base_color=(0.90, 0.86, 0.82), specular_roughness=0.22, subsurface_weight=0.6, subsurface_color=(0.93, 0.87, 0.82), subsurface_radius=0.10, coat_weight=0.5, coat_roughness=0.05); M('sole', base_color=(0.42, 0.405, 0.385), specular_roughness=0.5)
    M('muscle', nodes={**TINT, 'shade': ('osl', dict(code=WOOL, tint='@tint', shade=(0.90, 0.43, 0.245), vary=0.26))}, base_color='@shade', base_metalness=0.88, specular_roughness=0.27); M('tendon', base_color=(0.86, 0.80, 0.70), specular_roughness=0.30, coat_weight=0.4, coat_roughness=0.08)
    wool_look(s, L + '/wool', wool); material(s, L + '/light', nodes={'cord': ('osl', dict(code=CORD, light=light, level=1.0))}, base_color=(0.55, 0.50, 0.44), specular_roughness=0.12, coat_weight=1.0, coat_roughness=0.05, emission_luminance=7800.0, emission_color='@cord')
    M('ring', base_color=(0.8, 0.75, 0.66), emission_luminance=6400.0, emission_color=(1.0, 0.56, 0.20))

def part(s, path, name, mat, cell, m=None, **k): return procedural(s, path, 'h5_part', mat, m, part=name, cell=cell, **k)

# ---------------------------------------------------------------- two robots: the same code, two sets of numbers. Centimetres; y up, z forward, his left is +x
ROWS = lambda y, *r: (list(map(float, y)), [tuple(map(float, q)) for q in zip(*r)])
DOWN = 6.5        # his legs were cut by this much, to 1.62 m: everything over them comes down with them
D_ = lambda v: V(*v) - V(0, DOWN, 0)
BIG = dict(file='h5', head=0.96, neck=D_((0, 136.4, 0)), lift=4.0, collar=1.0, S=D_((17.6, 126.6, 0)), arm=(26.0, 23.6), H=D_((8.0, 86.0, 0)), leg=(35.2, 32.1), hand=1.02, shoe=1.0, foot=(9.2, 0.0), glove=9.8,
    joint=dict(shoulder=(4.35, 3.9), elbow=(3.5, 3.35), hip=(5.7, 4.9), knee=(4.65, 4.35), ankle=(3.0, 2.9)), shell=dict(up=(4.6, 4.05), fore=(4.05, 3.72), thigh=(6.7, 5.3), shin=(5.05, 3.6)), calf=-1.1,
    chest=ROWS([y - DOWN for y in (100.5, 102, 106, 112, 118, 123, 127, 130.5, 133.2, 135.4)], [8.6, 10.2, 11.8, 12.9, 13.3, 12.6, 11.2, 9.0, 6.8, 5.2], [6.6, 7.9, 9.0, 9.7, 9.8, 9.1, 8.2, 7.1, 6.0, 5.0], [.2, .3, .4, .5, .5, .4, .2, 0, 0, 0]), waist=ROWS([y - DOWN for y in (92.5, 95, 98, 101, 103.5)], [9.6, 9.0, 8.8, 9.0, 9.6], [7.3, 7.0, 6.9, 7.0, 7.3], [.1, .1, .2, .3, .3]),
    pelvis=ROWS([y - DOWN for y in (78, 80, 84, 88, 91.5, 94, 95.5)], [5, 9, 12.2, 12.9, 12.2, 10.6, 9.4], [5.5, 7.4, 9.0, 9.4, 9.0, 8.1, 7.4], [0, 0, 0, 0, .1, .1, .1]), trunk=ROWS([y - DOWN for y in (78, 84, 90, 96, 102, 108, 114, 120, 125, 129, 132, 135)], [12.6, 13.2, 13.0, 12.4, 12.6, 13.2, 13.6, 13.7, 12.6, 10.6, 8.2, 5.6], [9.3, 9.8, 9.7, 9.4, 9.6, 10.0, 10.3, 10.2, 9.4, 8.0, 6.8, 5.6], [0, 0, .1, .2, .3, .4, .5, .5, .3, .1, 0, 0]),
    wool=ROWS([y - DOWN for y in (81.0, 82.5, 87, 93, 99, 106, 113, 120, 126, 130, 133, 135.9)], [14.9, 15.2, 15.2, 14.6, 14.1, 14.3, 15.0, 15.8, 15.6, 13.6, 10.2, 6.1], [11.3, 11.5, 11.4, 10.8, 10.3, 10.4, 10.9, 11.0, 10.2, 9.0, 7.6, 6.1], [.2, .2, .2, .2, .3, .4, .5, .5, .3, .1, 0, 0]), hem=3.2,
    sleeve=dict(at=[D_((2.5, 124.6, 0)), D_((9.8, 127.0, 0)), D_((16.4, 124.8, 0))], r=[5.0, 5.7, 5.6, 5.1, 4.9, 4.8], cut=0.36), glow=(D_((4.3, 117.2, 11.0)), 2.05), knit=dict(stitch=0.36, row=0.27, yarn=0.095))
SMALL = dict(file='h5_small', head=0.62, neck=V(0, 50.4, 0), lift=2.5, collar=0.62, S=V(9.0, 44.0, 0), arm=(10.8, 10.4), H=V(4.3, 28.2, 0), leg=(10.6, 10.6), hand=0.62, shoe=0.62, foot=(5.2, 0.0), glove=4.3,
    joint=dict(shoulder=(2.7, 2.5), elbow=(2.15, 2.1), hip=(3.4, 3.3), knee=(2.75, 2.6), ankle=(1.85, 1.8)), shell=dict(up=(2.8, 2.5), fore=(2.5, 2.25), thigh=(4.0, 3.2), shin=(3.05, 2.25)), calf=-0.45,
    chest=None, waist=None, pelvis=ROWS([22.6, 24, 26.5, 29.5, 32, 34], [2.6, 5.0, 6.6, 7.0, 6.6, 5.4], [3.0, 4.4, 5.5, 5.8, 5.5, 4.6], [0, 0, 0, .1, .1, .1]), trunk=None,
    wool=ROWS([24.2, 25.0, 26.6, 28.8, 31.8, 35.4, 39.0, 42.3, 45.3, 47.4, 48.9, 50.1], [7.7, 8.0, 8.4, 8.8, 8.9, 8.6, 8.0, 7.3, 6.4, 5.2, 4.1, 3.4], [6.8, 7.0, 7.3, 7.6, 7.7, 7.4, 6.8, 6.2, 5.4, 4.6, 3.9, 3.4], [.2, .2, .3, .4, .4, .4, .3, .2, .1, 0, 0, 0]), hem=2.2,
    sleeve=dict(at=[(1.5, 44.2, 0), (5.2, 44.8, 0), (8.2, 43.2, 0)], r=[2.7, 3.0, 3.05, 2.9, 2.75, 2.7], cut=0.42), glow=(V(2.7, 40.4, 6.6), 1.45), knit=dict(stitch=0.36, row=0.27, yarn=0.095))
WHO = {'big': BIG, 'small': SMALL}
WEAR = dict(home='stone', winter='stone', garden='moss', care='clay', work=None, bare=None)      # his outfits, and the colour of the jumper that each comes with, if any
EYE = V(7.45, -1.45, 9.55); EYE_S = 1.07; ANKLE = V(0, 12.6, -1.0)
RELAX = [14, 20, 12, 7, 12, 22, 13, 0, 16, 26, 15, -7, 12, 18, 48, 32]
REST = dict(tilt=0.0, turn=0.0, nod=0.0, gaze=(0.0, 0.0), lids=(39.0, 15.0), slant=3.0, smile=1.0, blush=0.5, lean=(0.0, 0.0, 0.0))      # head: tilt to his right, turn to his left, nod down; gaze: degrees to his left and up, from straight ahead of his face; lean: sideways, forward, twist

def two(A, B, a, b, pole):
    """The middle joint of two bones of length a and b from A to B, bent toward `pole`; and B, brought within reach."""
    d = B - A; D = float(np.linalg.norm(d)); u = d / D; D = min(D, 0.9985 * (a + b)); x = (a * a - b * b + D * D) / (2 * D); h = math.sqrt(max(a * a - x * x, 0)); n = unit(V(*pole) - u * (V(*pole) @ u)); return A + u * x + n * h, A + u * D
def rot(lean):
    a, b, c = lean; Z = np.array([[cos(a), -sin(a), 0], [sin(a), cos(a), 0], [0, 0, 1]]); X = np.array([[1, 0, 0], [0, cos(b), -sin(b)], [0, sin(b), cos(b)]]); Y = np.array([[cos(c), 0, sin(c)], [0, 1, 0], [-sin(c), 0, cos(c)]]); return Y @ X @ Z
def bone(A, B, axle, sg=1):
    """A limb's frame: 0 at its upper joint, y down to the lower one, x along the joint's axle."""
    y = unit(B - A); x = unit(axle - y * (axle @ y)); return matrix(A, x, y, np.cross(x, y))
def solve(who, q):
    """Places for every part, from the pose. Everything from the waist up is in the frame of `upper`, which leans about his waist."""
    B = WHO[who]; q = dict(REST, **q); P = {'q': q}; k = B['head']; W = V(0, B['H'][1] + 9 * k / 0.86, 0); Q = rot(q['lean']); P['upper'] = matrix(W - Q @ W, Q[:, 0], Q[:, 1], Q[:, 2]); up = lambda p: Q @ (V(*p) - W) + W; down = lambda p: Q.T @ (V(*p) - W) + W; P['up'] = up
    y = unit(V(-sin(q['tilt']), cos(q['tilt']), sin(q['nod']))); f = V(sin(q['turn']), 0, cos(q['turn'])); z = unit(f - y * (f @ y)); x = np.cross(y, z); N = B['neck']; c = N + V(0, B['lift'], 0) + y * 15.6 * k + z * 0.9 * k; P['head'] = matrix(c, x, y, z, s=k); P['centre'] = c; P['axes'] = (x, y, z); out = lambda p: c + k * (x * p[0] + y * p[1] + z * p[2]); P['out'] = lambda p: up(out(p))
    for e, sg in (('l', 1), ('r', -1)):
        a, b = math.radians(float(np.clip(q['gaze'][0] - 2.0 * sg, -21, 21))), math.radians(float(np.clip(q['gaze'][1], -15, 17))); d = V(math.sin(a) * math.cos(b), math.sin(b), math.cos(a) * math.cos(b)); ex = unit(np.cross((0, 1, 0), d)); P['eye_' + e] = matrix(EYE * side(sg), ex, np.cross(d, ex), d, s=EYE_S)
    top = out((0, -10.6, -0.4)) - N; r = B['collar']; P['neck'] = [*map(float, top), *map(float, y), 3.25 * r, 0.30 * r]; pts = []; n = 8
    for i in range(n): a = 360 * (i + 0.5) / n; A = N + V(2.05 * r * sin(a), 0.2, 2.05 * r * cos(a)); b = out((0, 0, 0)) + (out((1.95 * r / k * sin(a + 14), -10.4, -0.4 + 1.95 * r / k * cos(a + 14))) - out((0, 0, 0))); L = np.linalg.norm(b - A); pts += [A, A + V(0, L * 0.33, 0), b - y * L * 0.33, b]
    P['neck_muscles'] = pts; P['neck_counts'] = [4] * n
    for e, sg in (('l', 1), ('r', -1)):
        S = B['S'] * side(sg); w = q.get('wrist_' + e); w = down(w) if w is not None else S + V(3.2 * sg, -0.965 * sum(B['arm']), 0.16 * sum(B['arm'])); E, w = two(S, w, *B['arm'], q.get('elbow_' + e, (0.35 * sg, -0.1, -1.0))); d1, d2 = unit(E - S), unit(w - E); ax = np.cross(d1, d2); ax = unit(ax) if np.linalg.norm(ax) > 0.06 else V(1, 0, 0); ax = ax if ax[0] > 0 else -ax
        P['top_' + e] = bone(S, E, ax); P['low_' + e] = bone(E, w, ax); t = V(*q.get('thumb_' + e, (-0.25 * sg, -0.1, 1.0))); t = unit(t - d2 * (t @ d2)); P['hand_' + e] = matrix(w, t, d2, np.cross(t, d2), s=B['hand']) if sg < 0 else matrix(w, -t, d2, np.cross(-t, d2), s=B['hand']); P['wrist_' + e] = up(w)
        SL = B['sleeve']; g = [V(*p) * side(sg) for p in SL['at']]; P['arm_' + e] = g + [mix(S, E, 0.48), E, mix(E, w, SL['cut'])]; P['fingers_' + e] = q.get('fingers_' + e, RELAX)
        s = B['shoe']; fo = q.get('foot_' + e, ((B['foot'][0] * sg, 0, B['foot'][1]), (0.14 * sg, 0, 1), (0, 1, 0))); o, fz, fy = (V(*v) for v in fo); fz, fy = unit(fz), unit(fy); fx = np.cross(fy, fz); P['foot_' + e] = matrix(o, fx, fy, fz, s=s); H = B['H'] * side(sg); K, a_ = two(H, o + s * (fy * ANKLE[1] + fz * ANKLE[2]), *B['leg'], q.get('knee_' + e, (0.12 * sg, 0, 1))); d1, d2 = unit(K - H), unit(a_ - K); ax = np.cross(d1, d2); ax = unit(ax) if np.linalg.norm(ax) > 0.04 else V(1, 0, 0); ax = ax if ax[0] > 0 else -ax; P['thigh_' + e] = bone(H, K, ax); P['shin_' + e] = bone(K, a_, ax); P['knee_' + e] = K
    return P

def write_pose(s, R, who, q, wear='home'):
    """The pose, as values on prims that are there already: in the asset the rest pose, in a shot overrides."""
    P = solve(who, q); q = P['q']; B = WHO[who]; pr = lambda p: s.OverridePrim(R + p); A = lambda p, n, v: put(pr(p), 'arnold:' + n, v); U = '/upper'; place(pr(U), P['upper']); place(pr(U + '/head'), P['head'])
    for p in ('shell', 'gasket', 'lids'): A(f'{U}/head/{p}', 'lid_upper', float(q['lids'][0])); A(f'{U}/head/{p}', 'lid_lower', float(q['lids'][1])); A(f'{U}/head/{p}', 'lid_slant', float(q['slant']))
    for n, v in (('smile', q['smile']), ('blush', q['blush'])): UsdShade.Shader(pr('/looks/face/light')).CreateInput('param_' + n, Sdf.ValueTypeNames.Float).Set(float(v))
    A(U + '/neck/sleeve', 'size', P['neck']); A(U + '/neck/spine', 'size', P['neck']); A(U + '/neck/muscles', 'points', P['neck_muscles']); A(U + '/neck/muscles', 'counts', P['neck_counts'])
    for e, sg in (('l', 1), ('r', -1)):
        place(pr(f'{U}/head/eye_{e}'), P['eye_' + e]); place(pr(f'{U}/arm_{e}/top'), P['top_' + e]); place(pr(f'{U}/arm_{e}/low'), P['low_' + e]); place(pr(f'{U}/hand_{e}'), P['hand_' + e]); [place(pr(f'/leg_{e}/{n}'), P[f'{n}_{e}']) for n in ('thigh', 'shin')]; place(pr('/foot_' + e), P['foot_' + e])
        [A(f'{U}/hand_{e}/{p}', 'fingers', [float(v) for v in P['fingers_' + e]]) for p in ('flesh', 'nails')]
        if wear in ('home', 'winter', 'garden', 'care'): A(U + '/jumper', 'arm_' + e, P['arm_' + e])
        if wear == 'care': place(pr(f'{U}/arm_{e}/pad'), P['top_' + e])
    return P

# ---------------------------------------------------------------- the parts
def turned(axis='x'):      # a part turned about y, laid along x
    return ((0, -1, 0), (1, 0, 0), (0, 0, 1))
def joint(s, path, L, size, cell=0.06, both=True):
    r, w = size; part(s, path + '_core', 'joint.core', L('graphite'), cell, size=[r, w]); part(s, path + '_face', 'joint.face', L('copper'), cell * 0.7, size=[r, w]); part(s, path + '_cap', 'joint.cap', L('white'), cell * 0.7, size=[r, w])
def body(path, who):
    B = WHO[who]; s = new(path, doc='H5, 2046. The parts are procedurals of plugin/h5.so; the numbers here are all there is.'); root = UsdGeom.Xform.Define(s, '/H5'); s.SetDefaultPrim(root.GetPrim()); R = '/H5'; looks(s, R); L = lambda n: f'{R}/looks/{n}'; X = lambda p: UsdGeom.Xform.Define(s, R + p); U = R + '/upper'; k = B['head']; c = lambda v: v * (0.55 + 0.45 * k / 0.86)
    X('/upper'); X('/upper/head'); H = U + '/head/'; part(s, H + 'shell', 'head.shell', L('face'), 0.08); part(s, H + 'gasket', 'head.gasket', L('dark'), 0.05); part(s, H + 'lids', 'head.lids', L('lid'), 0.05); part(s, H + 'loop', 'head.loop', L('orange'), 0.018); part(s, H + 'dot', 'head.dot', L('lens'), 0.03); part(s, H + 'ear_ring', 'ear.ring', L('white'), 0.05); part(s, H + 'ear_cloth', 'ear.cloth', L('earcloth'), 0.016); part(s, H + 'ear_glow', 'ear.glow', L('earglow'), 0.03)
    for e in 'lr':
        X('/upper/head/eye_' + e); E = H + f'eye_{e}/'
        for n, m, cell in (('white', 'eyewhite', 0.045), ('crystal', 'crystal', 0.045), ('bezel', 'chrome', 0.020), ('barrel', 'black', 0.03), ('halo', 'halo', 0.014), ('lens', 'lens', 0.03)): part(s, E + n, 'eye.' + n, L(m), cell)
    X('/upper/neck'); N = U + '/neck/'; base = matrix(B['neck']); part(s, N + 'sleeve', 'neck.sleeve', L('clear'), 0.05, base); part(s, N + 'spine', 'neck.spine', L('ceramic'), 0.05, base); procedural(s, N + 'muscles', 'h5_muscle', L('muscle'), kind='braid', radius=[0.50 * B['collar']], carriers=9, fibres=5, angle=30.0, neck=0.45)
    cut = lambda rows, *a: [2.35, *map(float, a)] + [float(v) for y, r in zip(*B[rows]) for v in (y, *r)]; J, SH = B['joint'], B['shell']; r_ = lambda n: J[n][0] + 0.35
    part(s, R + '/pelvis', 'trunk.pelvis', L('white'), 0.08, size=cut('pelvis', B['H'][1], 0.27 * B['H'][0], r_('hip') + 0.2))
    for e, sg in (('l', 1), ('r', -1)):
        for n in (f'/upper/arm_{e}', f'/upper/arm_{e}/top', f'/upper/arm_{e}/low', f'/upper/hand_{e}', f'/leg_{e}', f'/leg_{e}/thigh', f'/leg_{e}/shin', f'/foot_{e}'): X(n)
        T, F, D = f'{U}/arm_{e}/top/', f'{U}/arm_{e}/low/', f'{U}/hand_{e}/'; joint(s, T + 'shoulder', L, J['shoulder']); part(s, T + 'shell', 'shell.limb', L('white'), 0.06, mirror=sg < 0, size=[B['arm'][0], *SH['up'], 0.0, J['shoulder'][0], J['elbow'][0]]); joint(s, F + 'elbow', L, J['elbow'], 0.05)
        g = B['glove']; part(s, F + 'shell', 'shell.limb', L('white'), 0.06, mirror=sg < 0, size=[g, *SH['fore'], 0.0, J['elbow'][0], 0.05]); y = g + 0.10; r1 = SH['fore'][1]; part(s, F + 'cuff', 'turn.ring', L('copper'), 0.02, matrix((0, y, 0)), size=[r1 - 0.05, 0.20 * k / 0.86, 0.17 * k / 0.86, 0.07]); fore = (B['arm'][1] - g - 0.25) / B['hand']
        part(s, D + 'flesh', 'arm.flesh', L('silicone'), 0.05, mirror=sg > 0, size=[fore]); part(s, D + 'nails', 'hand.nails', L('nail'), 0.02, mirror=sg > 0)
        T, F, D = f'{R}/leg_{e}/thigh/', f'{R}/leg_{e}/shin/', f'{R}/foot_{e}/'; joint(s, T + 'hip', L, J['hip'], 0.07); part(s, T + 'shell', 'shell.limb', L('white'), 0.07, mirror=sg < 0, size=[B['leg'][0], *SH['thigh'], 0.0, J['hip'][0], J['knee'][0]]); joint(s, F + 'knee', L, J['knee']); part(s, F + 'shell', 'shell.limb', L('white'), 0.07, mirror=sg < 0, size=[B['leg'][1], *SH['shin'], B['calf'], J['knee'][0], J['ankle'][0]])
        a_ = matrix((0, B['leg'][1], 0)); [part(s, F + 'ankle' + t, 'joint.' + t[1:], L(m), 0.045, a_, size=list(J['ankle'])) for t, m in (('_core', 'graphite'), ('_face', 'copper'), ('_cap', 'white'))]; part(s, D + 'upper', 'shoe.upper', L('white'), 0.06, mirror=sg < 0); part(s, D + 'tread', 'shoe.tread', L('sole'), 0.05, mirror=sg < 0)
    vs = root.GetPrim().GetVariantSets().AddVariantSet('wear')
    for w in (WEAR if who == 'big' else ('home', 'winter')):
        vs.AddVariant(w); vs.SetVariantSelection(w)
        with vs.GetVariantEditContext(): dress(s, R, who, w)
    write_pose(s, R, who, {}, 'home'); vs.SetVariantSelection('home')
    vc = root.GetPrim().GetVariantSets().AddVariantSet('colour')
    SETS = lambda c: {'wool/shade': ('param_shade', c[0]), 'wool/surface': ('fuzz_color', fuzz(c[0])), 'light/cord': ('param_light', c[1])}
    for n, col in COLOURS.items():
        vc.AddVariant(n); vc.SetVariantSelection(n)
        with vc.GetVariantEditContext(): [UsdShade.Shader(s.OverridePrim(f'{R}/looks/{p}')).CreateInput(i, Sdf.ValueTypeNames.Color3f).Set(Gf.Vec3f(*v)) for p, (i, v) in SETS(col).items()]
    for p, (i, v) in SETS(COLOURS['stone']).items(): del s.GetRootLayer().GetPrimAtPath(f'{R}/looks/{p}').properties['inputs:' + i]      # the variants must be able to win: what they set is not also set on the prim itself
    vc.SetVariantSelection('stone'); s.GetRootLayer().Save()

def dress(s, R, who, w):
    """What he wears, as prims of one variant."""
    B = WHO[who]; U = R + '/upper'; G = R + '/wear'; UsdGeom.Scope.Define(s, G); L = lambda n: f'{R}/looks/{n}'; Q = lambda n: f'{G}/{n}'; k = B['collar']; off = lambda *p: [s.OverridePrim(R + n).SetActive(False) for n in p]; X = lambda p: UsdGeom.Xform.Define(s, p)
    rows = lambda n, *a: [2.35, *map(float, a)] + [float(v) for y, r in zip(*B[n]) for v in (y, *r)]
    if w == 'winter':        # a jumper with cables, knitted to a chart, every fibre of it: plugin/wool.h
        heather_look(s, L('heather')); y0 = B['neck'][1]; ty, tr = B['wool']; col = [(a * k, y0 + d * k, b * k) for a, d, b in ((7.7, -3.6, 7.1), (7.0, -2.0, 6.6), (6.5, -0.4, 6.3), (6.25, 1.2, 6.1), (6.0, 2.1, 5.9), (5.45, 1.9, 5.4), (5.1, 0.4, 5.1), (5.0, -1.6, 5.0))]
        procedural(s, U + '/jumper', 'h5_wool', L('heather'), trunk=tr, trunk_y=ty, collar=col, arm_radius=[r * (1.0 if k > 0.9 else 1.09) for r in B['sleeve']['r']], fibres=20, fibre=0.0035, neps=1.6, **({} if k > 0.9 else dict(stitch=0.211, row=0.160, yarn=0.0563, hem=2.6, cuff=1.7)))      # the small one's is the same pattern, stitch for stitch, after a hot wash
        for e in 'lr': s.OverridePrim(f'{U}/arm_{e}/top').SetActive(False)
    if w in ('home', 'garden', 'care'):
        y0 = B['neck'][1]; col = [(a * k, y0 + d * k, b * k) for a, d, b in ((7.5, -3.4, 6.9), (6.75, -2.1, 6.45), (6.25, -0.7, 6.1), (5.95, 0.7, 5.85), (5.62, 1.45, 5.55), (5.22, 1.2, 5.18), (5.05, 0.2, 5.05), (5.0, -1.6, 5.0))]; g, gr = B['glow']; ty, tr = B['wool']
        procedural(s, U + '/jumper', 'h5_suit', L('wool'), only='wool', hem=B['hem'], trunk=tr, trunk_y=ty, collar=col, arm_radius=B['sleeve']['r'], glow_at=tuple(map(float, g)), glow_radius=gr, glow_width=0.44 if k > 0.9 else 0.38, plies=3, fibres=4, fuzz=0.9, folds=0.55, elbow=0.62, **B['knit']); same_but(s, U + '/ring', U + '/jumper', L('light'), only='light')
        for e in 'lr': s.OverridePrim(f'{U}/arm_{e}/top').SetActive(False)      # what the wool hides need not be made
    if w in ('work', 'bare'):
        c = B['S']; part(s, U + '/chest', 'trunk.chest', L('white'), 0.07, size=rows('chest', c[1], c[0] - 6.8, B['joint']['shoulder'][0] + 0.45)); part(s, U + '/waist', 'trunk.waist', L('graphite'), 0.06, size=rows('waist', 0, 0, 0))
        for e, sg in (('l', 1), ('r', -1)): part(s, f'{U}/axle_{e}', 'turn.disc', L('graphite'), 0.05, matrix((sg * 12.2, c[1], 0), *turned()), size=[2.3, 2.6, 0.2])
        z = 9.55; m = matrix((3.9, c[1] - 9.0, z), (1, 0, 0.10), (-0.2, 0.0, 1), (0.10, -1, 0)); part(s, U + '/dial', 'turn.ring', L('ring'), 0.02, matrix((3.9, c[1] - 9.0, z), (1, 0, 0), (0, 0, 1), (0, -1, 0)), size=[1.46, 0.10, 0.10, 0.05]); part(s, U + '/dial_rim', 'turn.ring', L('copper'), 0.015, matrix((3.9, c[1] - 9.0, z), (1, 0, 0), (0, 0, 1), (0, -1, 0)), size=[1.70, 0.12, 0.16, 0.05])
        part(s, U + '/collar', 'turn.ring', L('graphite'), 0.04, matrix(B['neck'] + V(0, -1.0, 0)), size=[4.25, 0.45, 1.3, 0.3])
    if w == 'garden':
        cloth_look(s, L('canvas'), (0.285, 0.275, 0.175), 0.13); wool_look(s, L('straw'), (0.86, 0.66, 0.33)); cloth_look(s, L('strap'), (0.80, 0.215, 0.030), 0.10); material(s, L('rubber'), base_color=(0.075, 0.105, 0.062), specular_roughness=0.30, coat_weight=0.35, coat_roughness=0.12); material(s, L('roll'), base_color=(0.62, 0.52, 0.40), base_diffuse_roughness=0.8, specular_roughness=0.7, specular_weight=0.3, fuzz_weight=0.5, fuzz_color=(0.8, 0.7, 0.58))
        h = U + '/head/hat'; t = unit(V(0.04, 1, -0.13)); f = unit(V(0, 0.13, 1)); x = unit(np.cross(t, f)); f = np.cross(x, t); g = 0.61; m = np.eye(4); m[0, :3] = x * g * 1.05; m[1, :3] = t * g; m[2, :3] = f * g * 0.96; m[3, :3] = (0, 7.0, -0.7); procedural(s, h, 'h5_rug', L('straw'), m, radius=57.0, crown=26.6, tall=15.6, light=False, only='wool', fibres=9, fuzz=0.25, seed=8)
        part(s, U + '/harness', 'trunk.harness', L('strap'), 0.05, size=rows('wool', B['S'][1] + 5, 0, 0)); part(s, U + '/hstrap', 'trunk.hstrap', L('strap'), 0.05, size=rows('wool', B['S'][1] + 5, 0, 0)); part(s, U + '/buckle', 'turn.box', L('ceramic'), 0.04, matrix((0, B['S'][1] - 4.5, 12.55)), size=[1.35, 1.0, 0.32, 0.25])
        P = matrix((0, 114.5 - DOWN, -17.6), (0, 0, 1), (0, 1, 0), (-1, 0, 0)); part(s, U + '/pack', 'turn.bag', L('canvas'), 0.08, P, size=[6.2, 14.2, 11.2, 3.6]); part(s, U + '/flap', 'turn.box', L('canvas'), 0.07, matrix((0, 127.4 - DOWN, -17.8), (0, 0, 1), (0, 1, 0), (-1, 0, 0)), size=[6.9, 3.4, 11.9, 2.6]); part(s, U + '/roll', 'turn.disc', L('roll'), 0.08, matrix((0, 135.4 - DOWN, -18.0), *turned()), size=[4.1, 14.2, 1.1])
        for i, x in enumerate((-7.0, 7.0)): part(s, f'{U}/tie_{i}', 'turn.ring', L('strap'), 0.05, matrix((x, 135.4 - DOWN, -18.0), *turned()), size=[4.18, 0.16, 0.80, 0.08]); part(s, f'{U}/pocket_{i}', 'turn.bag', L('canvas'), 0.07, matrix((1.98 * x, 107.8 - DOWN, -17.8)), size=[2.9, 6.6, 4.6, 1.8])
        for e, sg in (('l', 1), ('r', -1)): part(s, f'{R}/foot_{e}/boot', 'shoe.boot', L('rubber'), 0.07, mirror=sg < 0); off(f'/foot_{e}/upper', f'/foot_{e}/tread')
    if w == 'care':
        cloth_look(s, L('quilt'), (0.86, 0.82, 0.755), 0.07, 0.5, 0.12); cloth_look(s, L('strap'), (0.80, 0.215, 0.030), 0.10); part(s, U + '/vest', 'pad.sleeve', L('quilt'), 0.08, matrix((0, 108.6 - DOWN, 0.4)), size=[15.4, 16.3, 27.0, 12, 5, 1.35, 0.725])
        for e, sg in (('l', 1), ('r', -1)):
            part(s, f'{U}/arm_{e}/low/pad', 'pad.sleeve', L('quilt'), 0.06, matrix((0, 9.0, 0)), size=[5.2, 4.4, 16.0, 7, 4, 1.0]); X(f'{U}/arm_{e}/pad'); part(s, f'{U}/arm_{e}/pad/upper', 'pad.sleeve', L('quilt'), 0.06, matrix((0, 13.0, 0)), size=[5.9, 5.3, 14.5, 7, 3, 1.05])
        part(s, U + '/shoulders', 'trunk.harness', L('quilt'), 0.06, size=rows('wool', B['S'][1] + 5, 0, 0)); [s.OverridePrim(U + n).SetActive(False) for n in ('/ring',)]
    if w == 'work':
        cloth_look(s, L('apron'), (0.055, 0.082, 0.125), 0.085, 0.25, 0.45); part(s, U + '/apron', 'apron', L('apron'), 0.06, size=[2.35] + [float(v) for y, r in zip(*B['trunk']) for v in (y, *r)]); H = U + '/head/'
        o = V(7.7, -0.7, 17.2); f = unit(V(0.10, 0.04, 1)); x = unit(np.cross((0, 1, 0), f)); m = matrix(o, x, np.cross(f, x), f); part(s, H + 'loupe', 'loupe.barrel', L('copper'), 0.03, m); part(s, H + 'loupe_glass', 'loupe.glass', L('crystal'), 0.03, m); a, b, c = V(18.0, 2.6, -1.0), V(15.8, 4.0, 15.6), V(10.9, 1.1, 17.2); part(s, H + 'loupe_arm', 'rod', L('copper'), 0.04, size=[*a, *b, 0.24]); part(s, H + 'loupe_wrist', 'rod', L('copper'), 0.04, size=[*b, *c, 0.20]); part(s, H + 'loupe_hub', 'turn.disc', L('graphite'), 0.04, matrix((17.9, 2.2, -1.2), *turned()), size=[1.35, 0.55, 0.2])

# ---------------------------------------------------------------- the set: a studio with a seamless cove, and its lamps
def studio(path, aim=(0, 134, 0), back=-150.0, gain=1.0, k=1.0):      # k: the lamps so many times as far and as large, for something tall
    s = new(path, doc='A tall window on the left, a hard little lamp beside it, a strip behind on the right, a wide soft top. Four light groups.'); r = UsdGeom.Xform.Define(s, '/studio'); s.SetDefaultPrim(r.GetPrim()); a = V(*aim)
    material(s, '/studio/paint', specular_roughness=0.42, specular_weight=0.6, base_diffuse_roughness=0.4); mt = shader(s, '/studio/paint/matte', 'aov_write_float', aov_name='paper', aov_input=1.0); mt.CreateInput('passthrough', Sdf.ValueTypeNames.Token).ConnectToSource(UsdShade.Shader(s.GetPrimAtPath('/studio/paint/surface')).ConnectableAPI(), 'out'); UsdShade.Material(s.GetPrimAtPath('/studio/paint')).GetOutput('arnold:surface').ConnectToSource(mt.ConnectableAPI(), 'out')      # how much of a pixel is paper: a matte of him, for the page
    vs = r.GetPrim().GetVariantSets().AddVariantSet('paper')
    for n, c in PAPERS.items():
        vs.AddVariant(n); vs.SetVariantSelection(n)
        with vs.GetVariantEditContext(): UsdShade.Shader(s.OverridePrim('/studio/paint/surface')).CreateInput('base_color', Sdf.ValueTypeNames.Color3f).Set(Gf.Vec3f(*c))
    vs.SetVariantSelection('oat')
    R = 80.0; prof = [(520.0, 0.0), (120.0, 0.0)] + [(back + R - R * sin(t), R - R * cos(t)) for t in np.linspace(0, 90, 25)] + [(back, 300.0), (back, 620.0)]; n = len(prof); m = UsdGeom.Mesh.Define(s, '/studio/cove'); X = (-900.0, 900.0)
    m.CreatePointsAttr([Gf.Vec3f(x, y, z) for z, y in prof for x in X]); m.CreateFaceVertexCountsAttr([4] * (n - 1)); m.CreateFaceVertexIndicesAttr([v for i in range(n - 1) for v in (2 * i, 2 * i + 1, 2 * i + 3, 2 * i + 2)]); m.CreateSubdivisionSchemeAttr('none'); N = []
    for i in range(n): d = V(*prof[min(i + 1, n - 1)]) - V(*prof[max(i - 1, 0)]); d /= np.linalg.norm(d); N += [Gf.Vec3f(0, float(-d[0]), float(d[1]))] * 2
    m.CreateNormalsAttr(N); m.SetNormalsInterpolation('vertex'); bind(m.GetPrim(), '/studio/paint'); L = '/studio/lamps/'; UsdGeom.Scope.Define(s, '/studio/lamps')
    rect_light(s, L + 'window', a + k * V(-219, 127, 150), a, (115 * k, 219 * k), 17.0 * gain, kelvin(5700), 'window'); rect_light(s, L + 'sun', a + k * V(-334, 253, 196), a, (35 * k, 35 * k), 600.0 * gain, kelvin(5200), 'sun')
    rect_light(s, L + 'strip', a + k * V(219, 104, -52), a, (40 * k, 207 * k), 66.0 * gain, kelvin(6600), 'strip'); rect_light(s, L + 'top', a + k * V(23, 253, 69), a, (184 * k, 104 * k), 4.6 * gain, kelvin(6200), 'top'); s.GetRootLayer().Save()

GROUPS = ('window', 'sun', 'strip', 'top')
AOVS = (('N', 'N', 'normal3h'), ('albedo', 'albedo', 'color3h')); MATTE = AOVS + (('paper', 'paper', 'float'),)
QUALITY = dict(enable_adaptive_sampling=True, AA_adaptive_threshold=0.03, GI_diffuse_depth=3, GI_specular_depth=3, GI_transmission_depth=12, GI_volume_depth=4, GI_total_depth=16, GI_diffuse_samples=1, GI_specular_samples=1, GI_transmission_samples=1, GI_sss_samples=1, GI_volume_samples=1, light_samples=0, low_light_threshold=0.001, indirect_sample_clamp=6.0, AA_sample_clamp=30.0, abort_on_error=False, texture_auto_generate_tx=False)
DN = ('imager_denoiser_oidn', dict(output_suffix='_dn'))
def bloom(strength=0.22, threshold=2.2, blades=7): return ('imager_lens_effects', dict(layer_selection='RGBA_dn', bloom_mode='aperture', bloom_threshold=threshold, bloom_strength=strength, aperture_blades=blades, aperture_blade_curvature=0.6, aperture_dispersion=0.35))

def another(s, path, who='big', wear='home', colour=None, at=None, file=None):
    h = s.DefinePrim(path); h.GetReferences().AddReference(file or f"../{WHO[who]['file']}.usda"); place(h, at)
    if not file: v = h.GetVariantSets(); v.GetVariantSet('wear').SetVariantSelection(wear); v.GetVariantSet('colour').SetVariantSelection(colour or WEAR[wear] or 'stone')
    return h

def shot(name, size, AA=3, AAmax=9, who='big', wear='home', asset_at=None, colour=None, aovs=AOVS, imagers=(DN,), set_='../studio.usda', paper=None, groups=GROUPS, **opt):
    """A shot's own layer: it references the set and a robot, and has the camera, the pose and the render settings."""
    os.makedirs(HERE + '/shots', exist_ok=True); s = new(f'{HERE}/shots/{name}.usda')
    if set_: st = s.DefinePrim('/studio'); st.GetReferences().AddReference(set_); st.GetVariantSets().GetVariantSet('paper').SetVariantSelection(paper or colour or (who and WEAR[wear]) or 'white')
    if who: another(s, '/H5', who, wear, colour, asset_at)
    render(s, '/camera', size, f'{name}.exr', groups, aovs, imagers, AA_samples=AA, AA_samples_max=AAmax, **dict(QUALITY, **opt)); return s

if __name__ == '__main__':
    [body(f"{HERE}/{WHO[w]['file']}.usda", w) for w in WHO]; studio(HERE + '/studio.usda')
    import shots; shots.main(sys.argv[1:])
