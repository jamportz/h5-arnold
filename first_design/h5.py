"""h5.py -- writes H5 as USD: h5.usda (the asset: parts, looks, colours, a rest pose), studio.usda (the set and its lamps) and shots/*.usda, each a
few overrides on top. Run it again and only these files change; anything an artist keeps in a layer of their own stays theirs."""
import os, sys, math
import numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from usdkit import *
HERE = os.path.dirname(os.path.abspath(__file__)); V = lambda *a: np.array(a, float); unit = lambda v: np.asarray(v, float) / np.linalg.norm(v)
sin = lambda a: math.sin(math.radians(a)); cos = lambda a: math.cos(math.radians(a))

COLOURS = {      # wool, porcelain, the light in his yarn, and the paper he is photographed on
    'oat':      ((0.950, 0.885, 0.775), (0.915, 0.905, 0.880), (1.00, 0.52, 0.17), (0.440, 0.300, 0.190)),
    'clay':     ((0.780, 0.235, 0.110), (0.915, 0.875, 0.840), (1.00, 0.58, 0.27), (0.480, 0.185, 0.110)),
    'moss':     ((0.300, 0.375, 0.160), (0.885, 0.905, 0.850), (1.00, 0.74, 0.30), (0.225, 0.270, 0.145)),
    'ink':      ((0.060, 0.092, 0.175), (0.860, 0.880, 0.910), (0.55, 0.78, 1.00), (0.080, 0.125, 0.215)),
    'marigold': ((0.960, 0.440, 0.030), (0.920, 0.890, 0.830), (1.00, 0.86, 0.55), (0.700, 0.330, 0.045)),
}
CORE = 'reference to where a colour is set: /H5/looks/<name>/surface'

SMILE = '''// The smile and the blush: light under the glaze, in the head's own centimetres. A soft line, not dots: ten years of better lamps.
shader h5_face(float smile = 1 [[ string help = "-1 sad to 1 glad" ]], float blush = 0.5, float width = 0.17, color warm = color(1, 0.50, 0.14), color rose = color(1, 0.20, 0.12), float level = 1, output color out = 0)
{
    point p = transform("object", P); out = 0;
    if (p[2] > 0) {
        float half_w = 2.35, u = p[0] / half_w, s = 1.28 * smile, y = p[1] + 6.95 - s * (u * u - 0.5), k = 2 * s * u / half_w;
        float d = abs(y) / sqrt(1 + k * k), over = max(abs(p[0]) - half_w, 0); d = sqrt(d * d + over * over) / width;
        float line = 1 - smoothstep(0.72, 1.25, d), halo = 0.11 * exp(-0.55 * d) + 0.020 * exp(-0.13 * d);
        float cx = (abs(p[0]) - 11.55) / 1.95, cy = (p[1] + 5.35) / 1.25;
        out = level * (warm * (line + halo) + rose * blush * 0.40 * exp(-(cx * cx + cy * cy)));
    }
}'''
IRIS = '''// The iris: copper at the pupil, amber in the bundles, dark violet at the rim; every strand a little its own colour.
shader h5_iris(float along = 0.5, float tint = 0.5, color inner = color(0.42, 0.120, 0.040), color middle = color(0.96, 0.47, 0.135), color outer = color(0.16, 0.050, 0.075), output color out = 0)
{
    float t = clamp(along, 0, 1); color c = mix(inner, middle, smoothstep(0.02, 0.38, t)); c = mix(c, outer, smoothstep(0.52, 0.98, t));
    out = c * (0.62 + 0.76 * tint) * mix(color(1), color(1.12, 0.94, 0.80), noise("cell", tint * 91));
}'''
WOOL = '''// Wool: no two fibres quite the same shade
shader h5_wool(float tint = 0.5, color shade = color(0.6), float vary = 0.22, output color out = 0) { out = shade * (1 + vary * (2 * tint - 1)); }'''

CORD = '''// Yarn that carries light: a clear sheath round a bright core, so it is brightest down the middle and deeper in colour at its edges
shader h5_cord(color light = color(1, 0.52, 0.17), float level = 1, output color out = 0)
{
    float f = clamp(abs(dot(normalize(N), normalize(I))), 0, 1); color core = mix(light, color(1, 0.93, 0.82), 0.40); out = level * mix(light * light * 0.22, core, pow(f, 2.6));
}'''

def looks(s, R):
    L = R + '/looks'; UsdGeom.Scope.Define(s, L); wool, porc, light, _ = COLOURS['oat']
    M = lambda n, node='openpbr_surface', nodes=None, **k: material(s, f'{L}/{n}', node, nodes, **k)
    glaze = dict(base_color=porc, base_diffuse_roughness=0.0, specular_roughness=0.30, specular_ior=1.5, subsurface_weight=0.90, subsurface_color=porc, subsurface_radius=0.60, subsurface_radius_scale=(1.0, 0.80, 0.60), coat_weight=1.0, coat_roughness=0.035, coat_ior=1.5, coat_darkening=0.35)
    M('porcelain', nodes={'face': ('osl', dict(code=SMILE, smile=1.0, blush=0.5, level=1.0))}, emission_luminance=6200.0, emission_color='@face', thin_film_weight=0.22, thin_film_thickness=0.42, thin_film_ior=1.33, **glaze)
    M('lid', **dict(glaze, specular_roughness=0.34, coat_weight=0.6, coat_roughness=0.10, subsurface_radius=0.28))
    M('eyewhite', **dict(glaze, base_color=(0.70, 0.705, 0.72), subsurface_color=(0.72, 0.725, 0.74), subsurface_radius=0.35))
    M('gasket', base_color=(0.36, 0.345, 0.33), specular_roughness=0.48, base_diffuse_roughness=0.3)
    M('orange', base_color=(0.86, 0.235, 0.022), specular_roughness=0.55, specular_weight=0.6, fuzz_weight=0.25, fuzz_color=(1.0, 0.62, 0.35))
    M('earcloth', base_color=tuple(0.82 * x for x in wool), specular_roughness=0.6, specular_weight=0.5, fuzz_weight=0.35, fuzz_color=(0.95, 0.92, 0.88))
    M('crystal', base_weight=0.0, transmission_weight=1.0, specular_roughness=0.0, specular_ior=1.53, transmission_dispersion_scale=1.0, transmission_dispersion_abbe_number=38.0, transmission_shadow_density=0.0, thin_film_weight=1.0, thin_film_thickness=0.115, thin_film_ior=1.38)
    M('iris', nodes={'along': ('user_data_float', dict(attribute='along', default=0.5)), 'tint': ('user_data_float', dict(attribute='tint', default=0.5)), 'colour': ('osl', dict(code=IRIS, along='@along', tint='@tint'))}, base_color='@colour', base_metalness=0.30, specular_roughness=0.30, specular_weight=1.0, emission_luminance=300.0, emission_color='@colour')
    M('well', base_color=(0.010, 0.010, 0.012), specular_roughness=0.6, specular_weight=0.3)
    M('lens', base_color=(0.003, 0.003, 0.004), specular_roughness=0.0, specular_ior=1.8, thin_film_weight=1.0, thin_film_thickness=0.36, thin_film_ior=1.38)
    M('halo', base_color=(0.7, 0.68, 0.64), emission_luminance=5200.0, emission_color=(1.0, 0.86, 0.68))
    M('earglow', base_color=(0.7, 0.7, 0.7), emission_luminance=5600.0, emission_color=(0.80, 0.92, 1.0))
    M('wool', nodes={'tint': ('user_data_float', dict(attribute='tint', default=0.5)), 'shade': ('osl', dict(code=WOOL, tint='@tint', shade=wool))}, base_color='@shade', base_diffuse_roughness=0.7, specular_roughness=0.55, specular_weight=0.35, fuzz_weight=0.35, fuzz_roughness=0.6, fuzz_color=tuple(min(1.0, x * 1.25 + 0.08) for x in wool))
    M('light', nodes={'cord': ('osl', dict(code=CORD, light=light, level=1.0))}, base_color=(0.55, 0.50, 0.44), specular_roughness=0.12, coat_weight=1.0, coat_roughness=0.05, emission_luminance=7800.0, emission_color='@cord')
    M('silicone', base_weight=0.0, transmission_weight=1.0, transmission_color=(0.985, 0.945, 0.900), transmission_depth=0.70, transmission_scatter=(0.64, 0.575, 0.505), transmission_scatter_anisotropy=0.40, specular_roughness=0.30, specular_ior=1.41, transmission_shadow_density=0.35)
    M('sole', base_color=(0.86, 0.80, 0.73), specular_roughness=0.42, subsurface_weight=0.75, subsurface_color=(0.90, 0.83, 0.75), subsurface_radius=0.28, subsurface_radius_scale=(1.0, 0.75, 0.55))
    M('nail', base_color=(0.90, 0.86, 0.82), specular_roughness=0.22, subsurface_weight=0.6, subsurface_color=(0.93, 0.87, 0.82), subsurface_radius=0.10, coat_weight=0.5, coat_roughness=0.05)
    M('clear', base_weight=0.0, transmission_weight=1.0, transmission_color=(0.985, 0.965, 0.945), transmission_depth=2.0, specular_roughness=0.05, specular_ior=1.41, transmission_shadow_density=0.15)
    M('ceramic', base_color=(0.84, 0.83, 0.805), specular_roughness=0.26, coat_weight=0.6, coat_roughness=0.08)
    M('pearl', base_color=(0.86, 0.84, 0.81), specular_roughness=0.28, coat_weight=1.0, coat_roughness=0.06, thin_film_weight=0.7, thin_film_thickness=0.46, thin_film_ior=1.35)
    M('anodised', base_color=(0.95, 0.30, 0.045), base_metalness=1.0, specular_roughness=0.26)
    M('muscle', nodes={'tint': ('user_data_float', dict(attribute='tint', default=0.5)), 'shade': ('osl', dict(code=WOOL, tint='@tint', shade=(0.90, 0.43, 0.245), vary=0.26))}, base_color='@shade', base_metalness=0.88, specular_roughness=0.27)
    M('tendon', base_color=(0.86, 0.80, 0.70), specular_roughness=0.30, coat_weight=0.4, coat_roughness=0.08)

def part(s, path, name, mat, cell, m=None, **k): return procedural(s, path, 'h5_part', mat, m, part=name, cell=cell, **k)

# ---------------------------------------------------------------- the pose: everything that moves, from a few angles and places
NECK = V(0, 84.0, 0.1); PIVOT = V(0, 88.3, 0.1)
REST = dict(tilt=0.0, turn=0.0, nod=0.0, gaze=(0, 100, 400), lids=(47.0, 24.0), slant=4.0, pupil=1.35, smile=1.0, blush=0.5,
            arm_l=[(2.5, 74.3, 0), (8.6, 74.6, 0.1), (13.8, 71.2, 0.5), (17.9, 63.0, 1.3), (20.0, 53.8, 3.5), (20.6, 45.5, 7.0)], arm_r=[(-2.5, 74.3, 0), (-8.6, 74.6, 0.1), (-13.8, 71.2, 0.5), (-17.9, 63.0, 1.3), (-20.0, 53.8, 3.5), (-20.6, 45.5, 7.0)],
            hand_l=((-0.1, -0.35, 1.0), None), hand_r=((0.1, -0.35, 1.0), None),      # which way each thumb points, and the way the fingers go if not on along the arm
            fingers_l=None, fingers_r=None, leg_l=[(6.4, 50, 0.6), (7.2, 38, 1.0), (7.5, 26, 1.6), (7.5, 15, 0.6)], leg_r=[(-6.4, 50, 0.6), (-7.2, 38, 1.0), (-7.5, 26, 1.6), (-7.5, 15, 0.6)],
            foot_l=((7.5, 0.42, 0), (0.12, 0, 1), (0, 1, 0)), foot_r=((-7.5, 0.42, 0), (-0.12, 0, 1), (0, 1, 0)))      # on the floor under the ankle, the way the toes point, and up
SOCK = [(0, 7.6, -0.5), (0, 4.55, 0.9), (0.1, 3.80, 6.0), (0.25, 3.55, 10.2), (0.31, 3.47, 12.3), (0.34, 3.4, 13.25)]
LEG_R = [6.4, 6.2, 5.3, 4.8, 4.25, 4.1, 3.95, 3.75, 2.75, 0.14]; ARM_R = [4.2, 4.7, 4.5, 3.95, 3.5, 3.1]; HAND = 1.13; EYE = V(7.45, -1.45, 9.55); EYE_S = 1.07

def solve(q):
    """Places for every part, from the pose."""
    q = dict(REST, **q); P = {}
    y = unit(V(-sin(q['tilt']), cos(q['tilt']), sin(q['nod']))); f = V(sin(q['turn']), 0, cos(q['turn'])); z = unit(f - y * (f @ y)); x = np.cross(y, z); c = PIVOT + y * 15.6 + z * 0.9; P['head'] = matrix(c, x, y, z); out = lambda p: c + x * p[0] + y * p[1] + z * p[2]
    for side, sg in (('l', 1), ('r', -1)):
        o = out(EYE * V(sg, 1, 1)); d = unit(V(*q['gaze']) - o); a, b = math.atan2(d @ x, max(d @ z, 1e-3)), math.asin(np.clip(d @ y, -1, 1)); a, b = (float(np.clip(v, *np.radians(l))) for v, l in ((a, (-21, 21)), (b, (-15, 17)))); d = x * (math.sin(a) * math.cos(b)) + y * math.sin(b) + z * (math.cos(a) * math.cos(b)); ex = unit(np.cross(y, d)); L = np.array([[ex @ x, ex @ y, ex @ z], [np.cross(d, ex) @ x, np.cross(d, ex) @ y, np.cross(d, ex) @ z], [d @ x, d @ y, d @ z]]); P['eye_' + side] = matrix(EYE * V(sg, 1, 1), *L, s=EYE_S)
    top = out((0, -10.6, -0.4)) - NECK; P['neck'] = [*map(float, top), *map(float, y), 3.25, 0.30]; pts = []; n = 8
    for i in range(n):
        a = 360 * (i + 0.5) / n; A = NECK + V(2.05 * sin(a), 0.2, 2.05 * cos(a)); b = out((1.95 * sin(a + 14), -10.4, -0.4 + 1.95 * cos(a + 14))); L = np.linalg.norm(b - A); pts += [A, A + V(0, L * 0.33, 0), b - y * L * 0.33, b]
    P['neck_muscles'] = pts; P['neck_counts'] = [4] * n
    for side, sg in (('l', 1), ('r', -1)):
        a = [V(*p) for p in q['arm_' + side]]; P['arm_' + side] = a; th, go = q['hand_' + side]; d = unit(a[-1] - a[-2]) if go is None else unit(V(*go)); t = V(*th); t = unit(t - d * (t @ d)); o = a[-1] + unit(a[-1] - a[-2]) * 0.4
        P['hand_' + side] = matrix(o, t, d, np.cross(t, d), s=HAND) if sg < 0 else matrix(o, -t, d, np.cross(-t, d), s=HAND); P['fingers_' + side] = q['fingers_' + side]      # (the left hand is the right one mirrored, x turned about)
        o, fz, fy = (V(*v) for v in q['foot_' + side]); fz, fy = unit(fz), unit(fy); fx = np.cross(fy, fz); P['foot_' + side] = matrix(o, fx, fy, fz); k = V(sg, 1, 1); P['leg_' + side] = [V(*p) for p in q['leg_' + side]] + [o + fx * (p[0] * sg) + fy * p[1] + fz * p[2] for p in SOCK]
    P['q'] = q; return P

def write_pose(s, R, q):
    """The pose, as values on prims that are there already: in the asset the rest pose, in a shot overrides."""
    P = solve(q); q = P['q']; pr = lambda p: s.OverridePrim(R + p); A = lambda p, n, v: put(pr(p), 'arnold:' + n, v)
    place(pr('/head'), P['head'])
    for p in ('shell', 'gasket', 'lids'): A('/head/' + p, 'lid_upper', float(q['lids'][0])); A('/head/' + p, 'lid_lower', float(q['lids'][1])); A('/head/' + p, 'lid_slant', float(q['slant']))
    for side in 'lr': place(pr('/head/eye_' + side), P['eye_' + side]); A(f'/head/eye_{side}/iris', 'pupil', float(q['pupil'])); A(f'/head/eye_{side}/lens', 'pupil', float(q['pupil']))
    for n, v in (('smile', q['smile']), ('blush', q['blush'])): UsdShade.Shader(pr('/looks/porcelain/face')).CreateInput('param_' + n, Sdf.ValueTypeNames.Float).Set(float(v))
    A('/neck/sleeve', 'size', P['neck']); A('/neck/spine', 'size', P['neck']); A('/neck/muscles', 'points', P['neck_muscles']); A('/neck/muscles', 'counts', P['neck_counts'])
    for n in ('arm_l', 'arm_r', 'leg_l', 'leg_r'): A('/suit', n, P[n])
    for side in 'lr':
        place(pr('/hand_' + side), P['hand_' + side]); place(pr('/foot_' + side), P['foot_' + side])
        if P['fingers_' + side] is not None:
            for p in ('flesh', 'bones', 'pins', 'nails'): A(f'/hand_{side}/{p}', 'fingers', [float(v) for v in P['fingers_' + side]])
    return P

def build(s, R):
    """The asset's prims, at a middling level of detail."""
    looks(s, R); L = lambda n: f'{R}/looks/{n}'; X = lambda p: UsdGeom.Xform.Define(s, R + p)
    X('/head'); H = R + '/head/'; part(s, H + 'shell', 'head.shell', L('porcelain'), 0.08); part(s, H + 'gasket', 'head.gasket', L('gasket'), 0.05); part(s, H + 'lids', 'head.lids', L('lid'), 0.05); part(s, H + 'loop', 'head.loop', L('orange'), 0.018)
    part(s, H + 'ear_ring', 'ear.ring', L('ceramic'), 0.05); part(s, H + 'ear_cloth', 'ear.cloth', L('earcloth'), 0.016); part(s, H + 'ear_glow', 'ear.glow', L('earglow'), 0.03)
    for side in 'lr':
        X('/head/eye_' + side); E = H + f'eye_{side}/'; part(s, E + 'white', 'eye.white', L('eyewhite'), 0.045); part(s, E + 'crystal', 'eye.crystal', L('crystal'), 0.045); part(s, E + 'limbus', 'eye.limbus', L('halo'), 0.02); part(s, E + 'well', 'eye.well', L('well'), 0.035); part(s, E + 'lens', 'eye.lens', L('lens'), 0.03); procedural(s, E + 'iris', 'h5_iris', L('iris'), seed=5 if side == 'l' else 6)
    X('/neck'); N = R + '/neck/'; place(s.GetPrimAtPath(R + '/neck'), None); base = matrix(NECK); part(s, N + 'sleeve', 'neck.sleeve', L('clear'), 0.05, base); part(s, N + 'spine', 'neck.spine', L('ceramic'), 0.05, base)
    procedural(s, N + 'muscles', 'h5_muscle', L('muscle'), kind='braid', radius=[0.50], carriers=9, fibres=5, angle=30.0, neck=0.45)
    procedural(s, R + '/suit', 'h5_suit', L('wool'), only='wool', arm_radius=ARM_R, leg_radius=LEG_R, glow_at=(4.5, 69.3, 11.05), glow_radius=2.05, glow_width=0.44, plies=3, fibres=6, fuzz=1.0); same_but(s, R + '/ring', R + '/suit', L('light'), only='light')
    for side in 'lr':
        X('/hand_' + side); D = f'{R}/hand_{side}/'; mir = side == 'l'; part(s, D + 'flesh', 'hand.flesh', L('silicone'), 0.045, mirror=mir); part(s, D + 'bones', 'hand.bones', L('ceramic'), 0.045, mirror=mir); part(s, D + 'pins', 'hand.pins', L('anodised'), 0.02, mirror=mir); part(s, D + 'nails', 'hand.nails', L('nail'), 0.02, mirror=mir)
        X('/foot_' + side); part(s, f'{R}/foot_{side}/sole', 'foot.sole', L('sole'), 0.05)
    write_pose(s, R, {})

def asset(path):
    s = new(path, doc='H5, 2046. The parts are procedurals of plugin/h5.so; the numbers here are all there is.'); root = UsdGeom.Xform.Define(s, '/H5'); s.SetDefaultPrim(root.GetPrim()); build(s, '/H5')
    vs = root.GetPrim().GetVariantSets().AddVariantSet('colour')
    for n, (wool, porc, light, _) in COLOURS.items():
        vs.AddVariant(n); vs.SetVariantSelection(n)
        with vs.GetVariantEditContext():
            c = lambda p, i, v: UsdShade.Shader(s.OverridePrim('/H5/looks/' + p)).CreateInput(i, Sdf.ValueTypeNames.Color3f).Set(Gf.Vec3f(*v))
            c('wool/shade', 'param_shade', wool); c('wool/surface', 'fuzz_color', tuple(min(1.0, x * 1.25 + 0.08) for x in wool)); c('earcloth/surface', 'base_color', tuple(0.82 * x for x in wool)); c('light/cord', 'param_light', light)
            for m in ('porcelain', 'lid'): c(m + '/surface', 'base_color', porc); c(m + '/surface', 'subsurface_color', porc)
    # the variants must be able to win: what they set is not also set on the prim itself
    for p, names in {'wool/shade': ['param_shade'], 'wool/surface': ['fuzz_color'], 'earcloth/surface': ['base_color'], 'light/cord': ['param_light'], 'porcelain/surface': ['base_color', 'subsurface_color'], 'lid/surface': ['base_color', 'subsurface_color']}.items():
        sp = s.GetRootLayer().GetPrimAtPath('/H5/looks/' + p)
        for n in names: del sp.properties['inputs:' + n]
    vs.SetVariantSelection('oat'); s.GetRootLayer().Save()

# ---------------------------------------------------------------- the set: a studio with a seamless cove, and its lamps
def studio(path, aim=(0, 96, 0), back=-120.0, gain=1.0):
    s = new(path, doc='A tall window on the left, a hard little lamp beside it, a strip behind on the right, a wide soft top. Four light groups.'); r = UsdGeom.Xform.Define(s, '/studio'); s.SetDefaultPrim(r.GetPrim()); a = V(*aim)
    material(s, '/studio/paint', specular_roughness=0.42, specular_weight=0.6, base_diffuse_roughness=0.4); mt = shader(s, '/studio/paint/matte', 'aov_write_float', aov_name='paper', aov_input=1.0); mt.CreateInput('passthrough', Sdf.ValueTypeNames.Token).ConnectToSource(UsdShade.Shader(s.GetPrimAtPath('/studio/paint/surface')).ConnectableAPI(), 'out'); UsdShade.Material(s.GetPrimAtPath('/studio/paint')).GetOutput('arnold:surface').ConnectToSource(mt.ConnectableAPI(), 'out')      # how much of a pixel is paper: a matte of him, for the page
    vs = r.GetPrim().GetVariantSets().AddVariantSet('paper')
    for n, c in {**{n: c[3] for n, c in COLOURS.items()}, 'white': (0.56, 0.54, 0.515), 'sage': (0.250, 0.295, 0.262)}.items():
        vs.AddVariant(n); vs.SetVariantSelection(n)
        with vs.GetVariantEditContext(): UsdShade.Shader(s.OverridePrim('/studio/paint/surface')).CreateInput('base_color', Sdf.ValueTypeNames.Color3f).Set(Gf.Vec3f(*c))
    vs.SetVariantSelection('oat')
    R = 70.0; prof = [(420.0, 0.0), (120.0, 0.0)] + [(back + R - R * sin(t), R - R * cos(t)) for t in np.linspace(0, 90, 25)] + [(back, 260.0), (back, 520.0)]; n = len(prof); m = UsdGeom.Mesh.Define(s, '/studio/cove'); X = (-700.0, 700.0)
    m.CreatePointsAttr([Gf.Vec3f(x, y, z) for z, y in prof for x in X]); m.CreateFaceVertexCountsAttr([4] * (n - 1)); m.CreateFaceVertexIndicesAttr([v for i in range(n - 1) for v in (2 * i, 2 * i + 1, 2 * i + 3, 2 * i + 2)]); m.CreateSubdivisionSchemeAttr('none')
    N = []
    for i in range(n):
        d = V(*prof[min(i + 1, n - 1)]) - V(*prof[max(i - 1, 0)]); d /= np.linalg.norm(d); N += [Gf.Vec3f(0, float(-d[0]), float(d[1]))] * 2
    m.CreateNormalsAttr(N); m.SetNormalsInterpolation('vertex'); bind(m.GetPrim(), '/studio/paint'); L = '/studio/lamps/'; UsdGeom.Scope.Define(s, '/studio/lamps')
    rect_light(s, L + 'window', a + V(-219, 127, 150), a, (115, 219), 17.0 * gain, kelvin(5700), 'window'); rect_light(s, L + 'sun', a + V(-334, 253, 196), a, (35, 35), 600.0 * gain, kelvin(5200), 'sun')
    rect_light(s, L + 'strip', a + V(219, 104, -52), a, (40, 207), 66.0 * gain, kelvin(6600), 'strip'); rect_light(s, L + 'top', a + V(23, 253, 69), a, (184, 104), 4.6 * gain, kelvin(6200), 'top'); s.GetRootLayer().Save()

GROUPS = ('window', 'sun', 'strip', 'top')
AOVS = (('N', 'N', 'normal3h'), ('albedo', 'albedo', 'color3h')); MATTE = AOVS + (('paper', 'paper', 'float'),)
QUALITY = dict(enable_adaptive_sampling=True, AA_adaptive_threshold=0.03, GI_diffuse_depth=3, GI_specular_depth=3, GI_transmission_depth=12, GI_volume_depth=4, GI_total_depth=16, GI_diffuse_samples=1, GI_specular_samples=1, GI_transmission_samples=1, GI_sss_samples=1, GI_volume_samples=1, light_samples=0, low_light_threshold=0.001, indirect_sample_clamp=6.0, AA_sample_clamp=30.0, abort_on_error=False, texture_auto_generate_tx=False)

DN = ('imager_denoiser_oidn', dict(output_suffix='_dn'))
def bloom(strength=0.22, threshold=2.2, blades=7): return ('imager_lens_effects', dict(layer_selection='RGBA_dn', bloom_mode='aperture', bloom_threshold=threshold, bloom_strength=strength, aperture_blades=blades, aperture_blade_curvature=0.6, aperture_dispersion=0.35))

def another(s, path, colour=None, at=None, file='../h5.usda'):
    h = s.DefinePrim(path); h.GetReferences().AddReference(file); place(h, at)
    if colour: h.GetVariantSets().GetVariantSet('colour').SetVariantSelection(colour)
    return h

def shot(name, size, AA=3, AAmax=9, asset_at=None, colour=None, aovs=AOVS, imagers=(DN,), set_='../studio.usda', paper=None, groups=GROUPS, robot=True, **opt):
    """A shot's own layer: it references the set and the asset, and has the camera, the pose and the render settings."""
    os.makedirs(HERE + '/shots', exist_ok=True); s = new(f'{HERE}/shots/{name}.usda')
    if set_:
        st = s.DefinePrim('/studio'); st.GetReferences().AddReference(set_); paper = paper or colour
        if paper: st.GetVariantSets().GetVariantSet('paper').SetVariantSelection(paper)
    if robot: another(s, '/H5', colour, asset_at)
    render(s, '/camera', size, f'{name}.exr', groups, aovs, imagers, AA_samples=AA, AA_samples_max=AAmax, **dict(QUALITY, **opt)); return s

if __name__ == '__main__':
    asset(HERE + '/h5.usda'); studio(HERE + '/studio.usda')
    import shots; shots.main(sys.argv[1:])
