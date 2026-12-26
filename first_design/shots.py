"""shots.py -- the pictures. Each is a camera, a pose and a few overrides; everything else comes from h5.usda and studio.usda."""
from h5 import *
import grip
A = lambda s, p, **k: [put(s.OverridePrim(p), 'arnold:' + n, v) for n, v in k.items()]
dist = lambda a, b: float(np.linalg.norm(V(*a) - V(*b)))

def portrait(size=(1200, 1500), AA=3, AAmax=9, name='portrait', fibres=6, colour=None, **k):
    """OpenPBR porcelain over random-walk subsurface, wool by the fibre, real glass eyes."""
    k.setdefault('aovs', MATTE); s = shot(name, size, AA, AAmax, colour=colour, **k); cam = V(116, 104, 224); aim = V(0.5, 95.2, 0); q = dict(tilt=7.0, turn=17.0, nod=1.5, gaze=tuple(cam + V(-8, 0, 0)), lids=(48.0, 25.0), smile=1.0, blush=0.55)
    write_pose(s, '/H5', q); camera(s, '/camera', cam, aim, 15.2, size, fstop=5.6, focus=dist(cam, PIVOT + V(3, 14, 11)), aperture_blades=7, aperture_blade_curvature=0.4)
    A(s, '/H5/suit', keep_min=(-60.0, 52.0, -40.0), keep_max=(60.0, 100.0, 40.0), fibres=fibres); s.GetRootLayer().Save(); return s

def eye(size=(1500, 1200), AA=4, AAmax=12, name='eye', **k):
    """Nested glass, dispersion, thin films; an iris of a few thousand strands."""
    s = shot(name, size, AA, AAmax, GI_transmission_depth=16, **k); q = dict(tilt=5.0, turn=6.0, nod=0.0, lids=(52.0, 31.0), smile=1.0, blush=0.5, pupil=1.28); P = solve(q); H = np.array(P['head']); E = (np.append(EYE, 1) @ H)[:3]
    cam = E + V(16, 7.5, 30.0); q['gaze'] = tuple(E + V(5, 2.0, 40)); write_pose(s, '/H5', q); camera(s, '/camera', cam, E + V(0.2, -0.1, 2.2), 22.0, size, fstop=9.0, focus=dist(cam, E + V(0, 0, 3.4)), aperture_blades=9)
    A(s, '/H5/suit', keep_min=(0.0, 0.0, 0.0), keep_max=(1.0, 1.0, 1.0)); A(s, '/H5/head/shell', cell=0.03); A(s, '/H5/head/lids', cell=0.022); A(s, '/H5/head/gasket', cell=0.018); A(s, '/H5/head/eye_l/crystal', cell=0.018); A(s, '/H5/head/eye_l/white', cell=0.02); A(s, '/H5/head/eye_l/iris', strands=900); UsdShade.Shader(s.OverridePrim('/H5/looks/iris/surface')).CreateInput('emission_luminance', Sdf.ValueTypeNames.Float).Set(70.0); lamps(s, window=0.62, strip=0.75, top=0.7); s.GetRootLayer().Save(); return s

def clearer(s):
    """Close to, and lit from behind, his silicone is cast clearer, so that the bones show."""
    m = UsdShade.Shader(s.OverridePrim('/H5/looks/silicone/surface')); [m.CreateInput(n, t).Set(v) for n, t, v in (('transmission_depth', Sdf.ValueTypeNames.Float, 2.2), ('transmission_color', Sdf.ValueTypeNames.Color3f, Gf.Vec3f(0.965, 0.905, 0.845)), ('transmission_scatter', Sdf.ValueTypeNames.Color3f, Gf.Vec3f(0.60, 0.545, 0.49)), ('transmission_scatter_anisotropy', Sdf.ValueTypeNames.Float, 0.5))]

def lamps(s, **k):
    """The studio's lamps as this picture wants them: so many times as bright."""
    base = dict(window=17.0, sun=600.0, strip=66.0, top=4.6); [UsdLux.RectLight(s.OverridePrim('/studio/lamps/' + n)).CreateIntensityAttr(base[n] * v) for n, v in k.items()]

def knit(size=(1500, 1200), AA=4, AAmax=10, name='knit', fibres=10, focus=10, **k):
    """Curves by the million. The ring is yarn that carries light."""
    s = shot(name, size, AA, AAmax, **k); c = V(4.5, 69.3, 11.05); cam = c + V(-11.0, 6.0, 17.5); aim = c + V(-1.15, -0.25, 0.1); write_pose(s, '/H5', dict(tilt=0.0, turn=0.0)); camera(s, '/camera', cam, aim, 15.5, size, fstop=5.6, focus=dist(cam, c + V(-1.5, 0.6, 0.35)), aperture_blades=9)
    lamps(s, window=0.05, strip=0.16, top=0.1); L = UsdLux.RectLight(s.OverridePrim('/studio/lamps/sun')); L.CreateIntensityAttr(330.0); place(L.GetPrim(), look_at(c + V(-300, 95, 60), c)); v = s.OverridePrim('/H5/looks/light/surface'); UsdShade.Shader(v).CreateInput('emission_luminance', Sdf.ValueTypeNames.Float).Set(4200.0)
    A(s, '/H5/suit', fibres=fibres, focus_at=tuple(map(float, c)), focus_radius=6.2, focus_fibres=focus, steps=22, fuzz=2.4, keep_min=(-8.0, 58.0, 0.0), keep_max=(17.0, 81.0, 30.0)); s.GetRootLayer().Save(); return s

def flower(size=(1200, 1500), AA=3, AAmax=9, name='flower', **k):
    """Light scattered inside silicone, with the bones showing through; a dandelion clock of a few hundred thousand hairs."""
    s = shot(name, size, AA, AAmax, set_=None, GI_volume_depth=5, GI_volume_samples=1, GI_transmission_depth=14, **k); g = grip.pinch(); L = g['line']; b = 22.0; a = unit(g['along'] - L * (g['along'] @ L)); up = unit(np.cross(a, L) * cos(b) + a * sin(b)); X = L; Z = np.cross(X, up)
    R = np.array([X, up, Z]); tw = 14.0; Ry = np.array([[cos(tw), 0, sin(tw)], [0, 1, 0], [-sin(tw), 0, cos(tw)]]); tl = -7.0; Rz = np.array([[cos(tl), -sin(tl), 0], [sin(tl), cos(tl), 0], [0, 0, 1]]); R = Rz @ Ry @ R; o = -(R @ g['at']) * HAND; w = lambda p: R @ V(*p) * HAND + o
    clearer(s)
    for n in ('head', 'neck', 'hand_l', 'foot_l', 'foot_r'): s.OverridePrim('/H5/' + n).SetActive(False)
    h = '/H5/hand_r'; place(s.OverridePrim(h), matrix(o, R[:, 0], R[:, 1], R[:, 2], s=HAND)); [A(s, f'{h}/{p}', fingers=g['angles'], cell=c) for p, c in (('flesh', 0.024), ('bones', 0.03), ('pins', 0.012), ('nails', 0.012))]
    d = unit(w((0, -1, 0)) - w((0, 0, 0))); W = w((0, 0, 0)); arm = [W + d * t + V(0, 0, -0.004 * t * t) for t in (30, 22, 14, 7, 0.2)]; A(s, '/H5/suit', body=False, neck=False, arm_r=arm, arm_radius=[4.6, 4.4, 4.0, 3.6, 3.15], fibres=9, fuzz=1.6, steps=16, glow_radius=0.0, folds=1.2); [s.OverridePrim('/H5/suit').CreateAttribute('arnold:' + n, Sdf.ValueTypeNames.Vector3fArray).Set(Vt.Vec3fArray()) for n in ('arm_l', 'leg_l', 'leg_r')]
    # tendons, copper as his muscles are, along the front of each finger's bones
    F, Ax, Th, tax = grip.solve(g['angles']); pts, cnt = [], []
    for j, ax in [(F[i], Ax[i]) for i in range(3)] + [(Th, tax)]:
        line = [V(j[0][0] * 0.35, 0.6, 0.35)] if j is not Th else [V(1.0, 0.6, 0.4)]
        for i in range(4): y = unit(j[min(i + 1, 3)] - j[max(i - 1, 0)]); line.append(j[i] + unit(np.cross(ax, y)) * (0.44 - 0.05 * i))
        pts += [w(p) for p in line]; cnt.append(len(line))
    procedural(s, '/H5/tendons', 'h5_muscle', '/H5/looks/muscle', kind='bundle', points=pts, counts=cnt, radius=[0.15], fibres=26, twist=1.2)
    M = '/flower/looks/'; UsdGeom.Xform.Define(s, '/flower'); material(s, M + 'fluff', 'standard_hair', base=1.0, base_color=(0.97, 0.96, 0.93), melanin=0.0, roughness=0.28, roughness_azimuthal=0.35, ior=1.45, diffuse=0.10, diffuse_color=(0.95, 0.94, 0.9)); material(s, M + 'nut', base_color=(0.34, 0.215, 0.105), specular_roughness=0.5); material(s, M + 'stem', base_color=(0.42, 0.47, 0.19), specular_roughness=0.36, subsurface_weight=0.75, subsurface_color=(0.60, 0.66, 0.27), subsurface_radius=0.22)
    c = V(0.25, 11.6, 0.3); stem = [V(-0.9, -7.6, 0.5), V(-0.35, -3.6, 0.15), V(0, 0, 0), V(0.12, 4.0, 0.0), V(0.26, 8.0, 0.12), c]
    loose = [V(4.9, 14.6, 1.6), V(7.6, 17.4, -1.0), V(9.3, 13.6, -4.0), V(6.6, 20.0, -3.0), V(3.4, 17.6, 3.2)]; ax = [V(0.55, 0.8, 0.1), V(0.7, 0.65, 0.2), V(0.35, 0.9, -0.2), V(0.8, 0.5, 0.1), V(0.2, 0.95, 0.2)]
    procedural(s, '/flower/clock', 'h5_dandelion', M + 'fluff', stem=stem, bare=(0.75, 0.55, 0.15), gone=0.30, loose=loose, loose_axis=ax, stem_radius=0.18, seeds=185, hairs=110, only='fluff'); same_but(s, '/flower/seeds', '/flower/clock', M + 'nut', only='seeds'); same_but(s, '/flower/stem', '/flower/clock', M + 'stem', only='stem')
    aim = V(1.7, 3.9, 0); cam = V(8, 4, 118); material(s, '/set/paint', base_color=(0.030, 0.043, 0.058), specular_roughness=0.6, base_diffuse_roughness=0.5); m = UsdGeom.Mesh.Define(s, '/set/wall'); m.CreatePointsAttr([(-300, -300, -110), (300, -300, -110), (300, 300, -110), (-300, 300, -110)]); m.CreateFaceVertexCountsAttr([4]); m.CreateFaceVertexIndicesAttr([0, 1, 2, 3]); m.CreateSubdivisionSchemeAttr('none'); bind(m.GetPrim(), '/set/paint')
    rect_light(s, '/set/window', V(-90, 45, 70), aim, (70, 110), 3.4, kelvin(5900), 'window'); rect_light(s, '/set/sun', V(62, 74, -84), aim, (26, 26), 230.0, kelvin(4300), 'sun'); rect_light(s, '/set/strip', V(-70, 26, -70), aim, (22, 110), 16.0, kelvin(8200), 'strip'); rect_light(s, '/set/top', V(30, 10, -92), V(30, 10, -110), (150, 150), 1.5, (0.55, 0.75, 1.0), 'top')
    camera(s, '/camera', cam, aim, 11.4, size, fstop=13.0, focus=dist(cam, V(0.4, 7, 1.0)), aperture_blades=9); s.GetRootLayer().Save(); return s

WAVE = dict(arm_r=[(-2.5, 74.3, 0), (-8.8, 74.6, 0.2), (-14.8, 71.4, 1.2), (-20.2, 68.6, 3.6), (-23.9, 73.9, 7.4), (-25.5, 82.2, 9.4)], hand_r=((0.95, 0.15, 0.25), (-0.10, 1.0, 0.10)), fingers_r=[6, 10, 6, 13, 4, 8, 5, 0, 7, 12, 8, -13, 6, 8, 58, 14])
def hello(size=(1200, 1500), AA=3, AAmax=8, name='hello', colour=None, q=None, **k):
    s = shot(name, size, AA, AAmax, colour=colour, **k); cam = V(150, 74, 500); aim = V(-1.5, 60.5, 0); q = q or dict(WAVE, tilt=8.0, turn=15.0, nod=1.0, gaze=tuple(cam), lids=(48.0, 25.0), smile=1.0, blush=0.6); write_pose(s, '/H5', q)
    camera(s, '/camera', cam, aim, 14.6, size, fstop=5.6, focus=dist(cam, (0, 80, 10)), aperture_blades=7); A(s, '/H5/suit', fibres=3); s.GetRootLayer().Save(); return s

LAP = dict(tilt=-13.0, turn=9.0, nod=15.0, gaze=(20, 60, 200), lids=(-15.5, 19.0), slant=-6.0, smile=0.75, blush=0.75, arm_l=[(2.5, 74.0, 0), (8.6, 74.0, 0.1), (14.4, 69.6, 1.2), (18.4, 62.9, 5.4), (17.0, 61.2, 11.4), (13.6, 62.3, 16.4)], arm_r=[(-2.5, 74.0, 0), (-8.6, 74.0, 0.1), (-14.4, 69.6, 1.2), (-18.4, 62.9, 5.4), (-17.0, 61.2, 11.4), (-13.6, 62.3, 16.4)],
           hand_l=((-0.75, 0.1, 0.5), (-0.42, -0.30, 1.0)), hand_r=((0.75, 0.1, 0.5), (0.42, -0.30, 1.0)), fingers_l=[24, 30, 18, 6, 26, 34, 20, 0, 28, 36, 22, -6, 16, 20, 44, 26], fingers_r=[22, 28, 18, 7, 24, 34, 20, 0, 30, 38, 22, -6, 16, 22, 42, 28],
           leg_l=[(6.4, 47.5, 1.0), (9.4, 53.6, 9.5), (11.4, 54.2, 18.6), (12.2, 50.2, 24.8)], leg_r=[(-6.4, 47.5, 1.0), (-9.4, 53.6, 9.5), (-11.4, 54.2, 18.6), (-12.2, 50.2, 24.8)], foot_l=((12.6, 41.5, 27.4), (0.22, 0.05, 1), (0, 1, -0.05)), foot_r=((-12.6, 41.5, 27.4), (-0.22, 0.05, 1), (0, 1, -0.05)))
def sleep(size=(1500, 1200), AA=4, AAmax=10, name='sleep', colour='oat', **k):
    """He charges on a rug whose yarn carries light: strands that glow, a moon through a window, and a little haze in the air."""
    s = shot(name, size, AA, AAmax, colour=colour, set_=None, groups=('moon', 'window', 'room'), asset_at=matrix((0, -39.7, 0)), GI_diffuse_depth=4, GI_diffuse_samples=2, imagers=(DN, bloom(1.0, 1.2)), **k)
    write_pose(s, '/H5', LAP); L = '/room/looks/'; UsdGeom.Xform.Define(s, '/room'); material(s, L + 'wall', base_color=(0.30, 0.33, 0.37), specular_roughness=0.6, base_diffuse_roughness=0.5); material(s, L + 'floor', base_color=(0.215, 0.135, 0.085), specular_roughness=0.34, specular_weight=0.8); material(s, L + 'frame', base_color=(0.55, 0.55, 0.54), specular_roughness=0.4)
    material(s, L + 'rug', nodes={'tint': ('user_data_float', dict(attribute='tint', default=0.5)), 'shade': ('osl', dict(code=WOOL, tint='@tint', shade=(0.50, 0.40, 0.30), vary=0.35))}, base_color='@shade', base_diffuse_roughness=0.7, specular_roughness=0.6, specular_weight=0.3, fuzz_weight=0.3, fuzz_roughness=0.6, fuzz_color=(0.8, 0.7, 0.6)); material(s, L + 'glow', base_color=(0.8, 0.7, 0.55), emission_luminance=2700.0, emission_color=(1.0, 0.40, 0.105))
    for n, v in (('halo', 60.0), ('light', 1500.0), ('iris', 0.0), ('earglow', 700.0), ('porcelain', 2200.0)): UsdShade.Shader(s.OverridePrim(f'/H5/looks/{n}/surface')).CreateInput('emission_luminance', Sdf.ValueTypeNames.Float).Set(v)      # asleep, his own lamps are turned down
    box(s, '/room/floor', (-400, -5, -130), (400, 0, 500), L + 'floor'); box(s, '/room/back', (-400, 0, -140), (400, 320, -130), L + 'wall'); box(s, '/room/skirting', (-400, 0, -130), (400, 9, -128.4), L + 'frame')
    # the window is in the wall on the left; its light falls across the room to the back wall
    W = -190.0; a, b, c, d = (-88.0, 42.0, 70.0, 230.0); [box(s, f'/room/left_{i}', lo, hi, L + 'wall') for i, (lo, hi) in enumerate([((W - 12, 0, -130), (W, 320, a)), ((W - 12, 0, b), (W, 320, 500)), ((W - 12, 0, a), (W, c, b)), ((W - 12, d, a), (W, 320, b))])]
    [box(s, f'/room/bar_{i}', lo, hi, L + 'frame') for i, (lo, hi) in enumerate([((W - 8, c, (a + b) / 2 - 1.6), (W - 4, d, (a + b) / 2 + 1.6)), ((W - 8, (c + d) / 2 - 1.6, a), (W - 4, (c + d) / 2 + 1.6, b))])]
    procedural(s, '/room/rug', 'h5_rug', L + 'rug', matrix((0, 0, 8)), radius=58.0, only='wool'); same_but(s, '/room/rug_light', '/room/rug', L + 'glow', only='light'); place(s.GetPrimAtPath('/room/rug_light'), matrix((0, 0, 8)))
    o = V(-640, 460, 190); rect_light(s, '/room/moon', o, V(-20, 60, -70), (20, 20), 6200.0, (0.50, 0.70, 1.0), 'moon'); rect_light(s, '/room/window', V(-186, 150, 165), V(0, 58, 6), (80, 140), 17.0, (0.60, 0.77, 1.0), 'window'); rect_light(s, '/room/fill', V(150, 200, 420), V(0, 40, 0), (260, 160), 0.14, (0.45, 0.62, 1.0), 'room')
    atmosphere(s, '/room/air', 'atmosphere_volume', density=0.0016, samples=4, eccentricity=0.35, rgb_density=(0.85, 0.92, 1.0)); cam = V(92, 76, 262); aim = V(-1, 37.0, 2); camera(s, '/camera', cam, aim, 21.0, size, fstop=4.0, focus=dist(cam, (0, 62, 14)), aperture_blades=7); A(s, '/H5/suit', fibres=4); s.GetRootLayer().Save(); return s

def under(size=(1800, 1100), AA=4, AAmax=10, name='under', **k):
    """What is under the wool. The flesh is cut by Arnold's clip_geo, as it renders: no mesh was split."""
    s = shot(name, size, AA, AAmax, set_=None, groups=('window', 'sun', 'strip', 'top'), GI_transmission_depth=14, **k); [s.OverridePrim('/H5/' + n).SetActive(False) for n in ('head', 'neck', 'hand_l', 'hand_r', 'foot_l', 'foot_r', 'ring')]
    clearer(s); fingers = [16, 24, 14, 8, 8, 18, 12, 0, 16, 26, 16, -8, 10, 18, 50, 30]; R0 = np.array([[0, 1, 0], [-1, 0, 0], [0, 0, 1]], float); roll, up = 20.0, 9.0; Rx = np.array([[1, 0, 0], [0, cos(roll), -sin(roll)], [0, sin(roll), cos(roll)]]); Rz = np.array([[cos(up), -sin(up), 0], [sin(up), cos(up), 0], [0, 0, 1]]); R = Rz @ Rx @ R0; m_ = lambda p: (-p[0], p[1], p[2])
    g = UsdGeom.Xform.Define(s, '/arm'); place(g.GetPrim(), matrix((0, 0, 0), R[:, 0], R[:, 1], R[:, 2])); K = '/H5/looks/'; Q = '/arm/looks/'; material(s, Q + 'cut', base_color=(0.95, 0.70, 0.55), specular_roughness=0.22, subsurface_weight=1.0, subsurface_color=(0.97, 0.72, 0.57), subsurface_radius=0.45, subsurface_radius_scale=(1.0, 0.6, 0.45))
    mt = UsdShade.Material.Define(s, Q + 'knife'); c = shader(s, Q + 'knife/clip', 'clip_geo', trace_set='flesh', inclusive=True); c.CreateInput('intersection', Sdf.ValueTypeNames.Token).ConnectToSource(UsdShade.Shader(s.GetPrimAtPath(Q + 'cut/surface')).ConnectableAPI(), 'out'); mt.CreateOutput('arnold:surface', Sdf.ValueTypeNames.Token).ConnectToSource(c.ConnectableAPI(), 'out')
    part(s, '/arm/flesh', 'arm.flesh', K + 'silicone', 0.05, mirror=True, fingers=fingers, trace_sets=['flesh']); part(s, '/arm/window', 'arm.window', Q + 'knife', 0.08, mirror=True); part(s, '/arm/bones', 'arm.bones', K + 'ceramic', 0.04, mirror=True); part(s, '/arm/hand_bones', 'hand.bones', K + 'ceramic', 0.035, mirror=True, fingers=fingers); part(s, '/arm/pins', 'hand.pins', K + 'anodised', 0.015, mirror=True, fingers=fingers); part(s, '/arm/nails', 'hand.nails', K + 'nail', 0.015, mirror=True, fingers=fingers)
    n = 11; P, C, T, TC = [], [], [], []; F, Ax, Th, tax = grip.solve(fingers); lines = [[V(j[0][0] * 0.35, 0.6, 0.42)] + [j[i] + unit(np.cross(ax, unit(j[min(i + 1, 3)] - j[max(i - 1, 0)]))) * (0.44 - 0.05 * i) for i in range(4)] for j, ax in [(F[2], Ax[2]), (F[1], Ax[1]), (F[0], Ax[0]), (Th, tax)]]
    for i in range(n):
        a_ = 360.0 * (i + 0.5) / n - 180.0; x, z = sin(a_), cos(a_); r0, r1 = 2.12, 1.80; y1 = -7.4 - 1.1 * (i % 2); at = lambda y, r: V(x * r * 1.08, y, z * r - 0.12); P += [m_(at(-26.0, r0)), m_(at(-20.0, r0 + 0.14)), m_(at(-13.5, r0 + 0.02)), m_(at(y1, r1))]; C.append(4)
        part(s, f'/arm/end_{i}', 'turn.ferrule', K + 'anodised', 0.010, matrix(m_(at(y1 - 0.05, r1)), (1, 0, 0), (0, 1, 0), (0, 0, 1)), size=[0.31, 0.40])
        T_ = [at(y1, r1), at(y1 + 1.6, r1 * 0.90), at(-3.2, 1.45), at(-1.4, 1.15)] + (lines[min(3, max(0, int((x + 1) / 2 * 4)))] if z > 0.2 else [V(x * 1.2, 1.6, -0.62), V(x * 1.7, 5.2, -0.60), V(x * 2.2, 7.7, -0.5), V(x * 2.3, 8.6, -0.42)]); T += [m_(p) for p in T_]; TC.append(len(T_))
    procedural(s, '/arm/muscles', 'h5_muscle', K + 'muscle', kind='braid', points=P, counts=C, radius=[0.60], carriers=22, fibres=5, angle=31.0, neck=0.40, belly=0.45, fill=0.96); procedural(s, '/arm/tendons', 'h5_muscle', K + 'tendon', kind='bundle', points=T, counts=TC, radius=[0.115], fibres=22, twist=2.2)
    sleeve = [tuple(map(float, R @ V(0, y, 0))) for y in (-46, -38, -30, -25, -22.6)]; A(s, '/H5/suit', body=False, neck=False, arm_r=sleeve, arm_radius=[4.9, 4.7, 4.35, 4.0, 3.85], fibres=8, fuzz=1.4, steps=16, glow_radius=0.0, folds=1.6); [s.OverridePrim('/H5/suit').CreateAttribute('arnold:' + q, Sdf.ValueTypeNames.Vector3fArray).Set(Vt.Vec3fArray()) for q in ('arm_l', 'leg_l', 'leg_r')]
    aim = V(-3.6, 0.4, 0); cam = V(-2, 13, 132); material(s, '/set/paint', base_color=(0.013, 0.012, 0.013), specular_roughness=0.6, base_diffuse_roughness=0.5); m = UsdGeom.Mesh.Define(s, '/set/wall'); m.CreatePointsAttr([(-900, -900, -160), (900, -900, -160), (900, 900, -160), (-900, 900, -160)]); m.CreateFaceVertexCountsAttr([4]); m.CreateFaceVertexIndicesAttr([0, 1, 2, 3]); m.CreateSubdivisionSchemeAttr('none'); bind(m.GetPrim(), '/set/paint')
    rect_light(s, '/set/window', V(-52, 84, 62), aim, (90, 70), 7.5, kelvin(5900), 'window'); rect_light(s, '/set/sun', V(58, 46, -78), V(6, 1, 0), (30, 30), 170.0, kelvin(4300), 'sun'); rect_light(s, '/set/strip', V(-10, 60, -62), aim, (130, 16), 34.0, kelvin(7600), 'strip'); rect_light(s, '/set/top', V(20, -70, 40), aim, (120, 40), 1.6, (1.0, 0.62, 0.40), 'top')
    camera(s, '/camera', cam, aim, 14.2, size, fstop=14.0, focus=dist(cam, V(-10, 0, 3)), aperture_blades=9); s.GetRootLayer().Save(); return s

FIVE = [('ink', -112, dict(turn=20, tilt=5, nod=2, gaze=(-40, 104, 160), lids=(48.0, 25.0), smile=1.0)), ('moss', -56, dict(turn=-14, tilt=-7, nod=0, gaze=(-110, 100, 60), lids=(52.0, 22.0), smile=1.1)), ('oat', 0, dict(WAVE, turn=2, tilt=7, nod=0, gaze=(10, 108, 500), lids=(49.0, 24.0), smile=1.1, blush=0.6)), ('clay', 56, dict(turn=16, tilt=-5, nod=6, gaze=(105, 90, 60), lids=(44.0, 26.0), smile=0.9)), ('marigold', 112, dict(turn=-22, tilt=6, nod=-2, gaze=(0, 112, 230), lids=(55.0, 22.0), smile=1.2))]
def lineup(size=(2400, 1100), AA=3, AAmax=8, name='lineup', **k):
    s = shot(name, size, AA, AAmax, robot=False, paper='white', **k)
    for c, x, q in FIVE: another(s, '/' + c, c, matrix((x, 0, 0))); q = dict(q); g = q['gaze']; q['gaze'] = (g[0] - x, g[1], g[2]) if abs(g[2]) < 400 else (g[0] - x, g[1], g[2]); write_pose(s, '/' + c, q); A(s, f'/{c}/suit', fibres=2)
    cam = V(0, 78, 900); camera(s, '/camera', cam, V(0, 59, 0), 8.9, size, fstop=8.0, focus=900.0 - 12); s.GetRootLayer().Save(); return s

def drawing(size=(1600, 1600), AA=6, AAmax=6, name='front', view='front', **k):
    """His outline for the spec sheet: Arnold's toon shader and contour filter on the same asset."""
    s = shot(name, size, AA, AAmax, set_=None, groups=(), aovs=(), imagers=(), enable_adaptive_sampling=False, **k); write_pose(s, '/H5', dict(tilt=0.0, turn=0.0, nod=0.0, gaze=(0, 102, 900), lids=(47.0, 24.0))); A(s, '/H5/suit', mode='surface', only='')
    ink = (0.055, 0.045, 0.040); M = '/toon/'; UsdGeom.Scope.Define(s, '/toon'); made = set(); H = '/H5/head/'
    def flat(n, c, prims, w=1.0):
        if n not in made: material(s, M + n, 'toon', base=0.0, specular=0.0, emission=1.0, emission_color=c, edge_color=ink, edge_width_scale=w, angle_threshold=32.0); made.add(n)
        [bind(s.OverridePrim(p), M + n) for p in prims]
    flat('wool', (0.72, 0.655, 0.555), ['/H5/suit']); flat('white', (1.0, 1.0, 1.0), [H + 'shell', H + 'lids', H + 'ear_ring', H + 'eye_l/white', H + 'eye_r/white', '/H5/neck/spine']); flat('skin', (0.90, 0.745, 0.625), ['/H5/hand_l/flesh', '/H5/hand_r/flesh']); flat('shoe', (0.93, 0.885, 0.825), ['/H5/foot_l/sole', '/H5/foot_r/sole', '/H5/hand_l/nails', '/H5/hand_r/nails'], 0.6)
    flat('grey', (0.50, 0.47, 0.44), [H + 'gasket'], 0.4); flat('cloth', (0.64, 0.58, 0.49), [H + 'ear_cloth', H + 'ear_glow'], 0.0); flat('copper', (0.62, 0.27, 0.12), ['/H5/neck/muscles'], 0.0); flat('orange', (0.86, 0.26, 0.04), [H + 'loop'], 0.5); flat('dark', ink, [H + 'eye_l/lens', H + 'eye_r/lens', H + 'eye_l/well', H + 'eye_r/well'], 0.6); flat('iris', (0.66, 0.29, 0.085), [H + 'eye_l/iris', H + 'eye_r/iris'], 0.0)
    [s.OverridePrim(p).SetActive(False) for p in ('/H5/ring', H + 'eye_l/crystal', H + 'eye_r/crystal', H + 'eye_l/limbus', H + 'eye_r/limbus', '/H5/neck/sleeve', '/H5/hand_l/bones', '/H5/hand_r/bones', '/H5/hand_l/pins', '/H5/hand_r/pins')]
    d = 1400.0; away = dict(front=V(0, 0, 1), side=V(1, 0, 0), back=V(0, 0, -1))[view]; r = UsdGeom.Mesh.Define(s, '/toon/sheet'); c = away * -200 + V(0, 57, 0); u = np.cross(V(0, 1, 0), away) * 900; v = V(0, 900, 0); r.CreatePointsAttr([Gf.Vec3f(*map(float, c + u * a + v * b)) for a, b in ((-1, -1), (1, -1), (1, 1), (-1, 1))]); r.CreateFaceVertexCountsAttr([4]); r.CreateFaceVertexIndicesAttr([0, 1, 2, 3]); r.CreateSubdivisionSchemeAttr('none'); material(s, M + 'paper', 'flat', color=(1.0, 1.0, 1.0)); bind(r.GetPrim(), M + 'paper')
    p = s.GetPrimAtPath('/Render/vars/RGBA'); put(p, 'arnold:filter', 'contour_filter'); put(p, 'arnold:width', 3.4); camera(s, '/camera', V(0, 57, 0) + away * d, V(0, 57, 0), 5.2, size); s.GetRootLayer().Save(); return s

LOOK = (11, 5)
def look(i, j, size=(640, 800), AA=2, AAmax=6, name=None, lids=None, **k):
    """He looks where a finger is: i across, j up. The portrait with a pose of a few numbers on top."""
    u, v = 2 * i / (LOOK[0] - 1) - 1, 2 * j / (LOOK[1] - 1) - 1; k.setdefault('AA_adaptive_threshold', 0.035); k.setdefault('groups', ()); k.setdefault('aovs', ()); s = portrait(size, AA, AAmax, name or f'look_{i}_{j}', 4, 'oat', **k); H = PIVOT + V(0, 15.6, 1); yaw, pitch = 27 + 50 * u, 1 + 23 * v
    write_pose(s, '/H5', dict(tilt=6.5 - 5.5 * u, turn=17 + 33 * u, nod=1.5 - 9.5 * v, gaze=tuple(map(float, H + 230 * V(sin(yaw) * cos(pitch), sin(pitch), cos(yaw) * cos(pitch)))), lids=lids or (47.0 + 9 * v, 25.0 - 5 * v), smile=1.0 + 0.12 * (1 - abs(u)), blush=0.45 + 0.3 * (1 - abs(u)) * (1 - abs(v)))); s.GetRootLayer().Save(); return s

def bloomed(size=(540, 675), AA=2, AAmax=5, name='bloomed', **k): k.setdefault('AA_adaptive_threshold', 0.06); return portrait(size, AA, AAmax, name, 4, 'ink', imagers=(DN, bloom()), **k)
def keep(size=(540, 675), AA=2, AAmax=5, name='keep', **k): k.setdefault('AA_adaptive_threshold', 0.06); return portrait(size, AA, AAmax, name, 3, 'oat', **k)      # a small portrait for the tests in farm/keep.sh
def view(size=(540, 675), AA=2, AAmax=5, name='view', **k):
    """The same, light enough for a viewport: his clothes as smooth sheets."""
    k.setdefault('AA_adaptive_threshold', 0.06); s = portrait(size, AA, AAmax, name, 1, 'oat', **k); A(s, '/H5/suit', mode='surface', fuzz=0.0); s.GetRootLayer().Save(); return s

SHOTS = dict(portrait=portrait, eye=eye, knit=knit, flower=flower, hello=hello, sleep=sleep, under=under, lineup=lineup, front=drawing, side=lambda size=(1600, 1600), AA=6, AAmax=6, name='side', view='side', **k: drawing(size, AA, AAmax, name, view, **k), keep=keep, view=view, bloomed=bloomed)
SHOTS.update({'portrait_' + c: (lambda c: lambda size=(1200, 1500), AA=3, AAmax=9, name='portrait_' + c, colour=c, **k: portrait(size, AA, AAmax, name, 6, colour, **k))(c) for c in COLOURS if c != 'oat'})
SHOTS.update({f'look_{i}_{j}': (lambda i, j: lambda size=(640, 800), AA=2, AAmax=6, **k: look(i, j, size, AA, AAmax, **k))(i, j) for i in range(LOOK[0]) for j in range(LOOK[1])})
SHOTS.update({f'blink_{n}': (lambda n, l: lambda size=(640, 800), AA=2, AAmax=6, **k: look(5, 2, size, AA, AAmax, f'blink_{n}', l, **k))(n, l) for n, l in enumerate(((20.0, 22.0), (-15.0, 19.0)))})
def main(a):
    """name, or name:half for a quick look at half size"""
    for n in (a or [n for n in SHOTS if not n.startswith(('look', 'blink'))]):
        n, _, how = n.partition(':'); f = SHOTS[n]; d = dict(zip(f.__code__.co_varnames, f.__defaults__)); f(**(dict(size=(d['size'][0] // 2, d['size'][1] // 2), AA=2, AAmax=5, AA_adaptive_threshold=0.06) if how else {}))
