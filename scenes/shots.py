"""shots.py -- the pictures. Each is a camera, a pose and a few overrides; everything else comes from h5.usda, h5_small.usda and studio.usda."""
from h5 import *
import grip
A = lambda s, p, **k: [put(s.OverridePrim(p), 'arnold:' + n, v) for n, v in k.items()]
dist = lambda a, b: float(np.linalg.norm(V(*a) - V(*b))); F = Sdf.ValueTypeNames.Float; U = '/H5/upper'
def glow(s, p, v): UsdShade.Shader(s.OverridePrim(p + '/surface')).CreateInput('emission_luminance', F).Set(float(v))
def lamps(s, **k):
    """The studio's lamps as this picture wants them: so many times as bright."""
    base = dict(window=17.0, sun=600.0, strip=66.0, top=4.6); [UsdLux.RectLight(s.OverridePrim('/studio/lamps/' + n)).CreateIntensityAttr(base[n] * v) for n, v in k.items()]
MIR = lambda p: (-p[0], p[1], p[2])

FACE = dict(tilt=6.0, turn=14.0, nod=1.5, gaze=(12.0, 3.0), lids=(46.0, 18.0), slant=3.0, smile=1.0, blush=0.55)
def portrait(size=(1200, 1500), AA=3, AAmax=9, name='portrait', fibres=6, colour=None, pose=None, paper=None, **k):
    """OpenPBR plastic with light scattered inside it, wool by the fibre, eyes of real glass over turned metal."""
    k.setdefault('aovs', MATTE); s = shot(name, size, AA, AAmax, colour=colour, paper=paper, **k); cam = V(112, 153, 232); aim = V(0.5, 138.0, 0); write_pose(s, '/H5', 'big', pose or FACE); camera(s, '/camera', cam, aim, 14.2, size, fstop=5.6, focus=dist(cam, V(3, 148, 11)), aperture_blades=7, aperture_blade_curvature=0.4)
    A(s, U + '/jumper', keep_min=(-60.0, 92.0, -40.0), keep_max=(60.0, 160.0, 40.0), fibres=fibres); s.GetRootLayer().Save(); return s

def eye(size=(1500, 1200), AA=3, AAmax=10, name='eye', **k):
    """A crystal over a bezel cut on a lathe, a light round a black barrel, a coated lens. Nested glass, dispersion, thin films."""
    s = shot(name, size, AA, AAmax, GI_transmission_depth=16, **k); q = dict(FACE, tilt=4.0, turn=6.0, nod=0.0, gaze=(9.0, 4.0), lids=(48.0, 21.0)); P = solve('big', q); c = P['out'](EYE); x, y, z = P['axes']; cam = c + x * 12 + y * 6.5 + z * 34; aim = c + x * -1.6 - y * 0.6 + z * 2.0; write_pose(s, '/H5', 'big', q); camera(s, '/camera', cam, aim, 23.5, size, fstop=9.0, focus=dist(cam, c + z * 3.0 + x * 0.6), aperture_blades=9)
    s.OverridePrim(U + '/jumper').SetActive(False); s.OverridePrim(U + '/ring').SetActive(False); H = U + '/head/'; [A(s, H + p, cell=v) for p, v in (('shell', 0.03), ('lids', 0.022), ('gasket', 0.018), ('eye_l/crystal', 0.018), ('eye_l/white', 0.02), ('eye_l/bezel', 0.0085), ('eye_l/barrel', 0.012))]; s.GetRootLayer().Save(); return s

def face(size=(1500, 1200), AA=4, AAmax=12, name='face', pose=None, **k):
    s = shot(name, size, AA, AAmax, GI_transmission_depth=14, **k); q = dict(FACE, tilt=5.0, turn=5.0, nod=0.0, gaze=(14.0, 3.0), **(pose or {})); P = solve('big', q); c = P['centre']; x, y, z = P['axes']; cam = c + x * 27 + y * 4.5 + z * 70; aim = c + x * 1.2 - y * 2.2 + z * 7; write_pose(s, '/H5', 'big', q); camera(s, '/camera', cam, aim, 21.0, size, fstop=9.0, focus=dist(cam, c + x * 3 + z * 11), aperture_blades=9)
    A(s, U + '/jumper', keep_min=(-60.0, 122.0, -40.0), keep_max=(60.0, 160.0, 40.0)); [A(s, f'{U}/head/{p}', cell=v) for p, v in (('shell', 0.05), ('lids', 0.03), ('gasket', 0.025), ('eye_l/bezel', 0.0125), ('eye_r/bezel', 0.0125))]; s.GetRootLayer().Save(); return s

WAVE = dict(wrist_r=(-30.0, 118.5, 11.0), elbow_r=(-0.35, -1.0, -0.25), thumb_r=(0.95, 0.10, 0.25), fingers_r=[6, 10, 6, 13, 4, 8, 5, 0, 7, 12, 8, -13, 6, 8, 58, 14])
PINCH = grip.pinch()
HOLD = dict(home=dict(FACE, **WAVE, turn=10.0, tilt=6.0, gaze=(9.0, 0.0), lean=(-1.5, 0.0, 3.0), wrist_l=(22.4, 73.0, 6.0), foot_l=((10.4, 0, 3.5), (0.34, 0, 1), (0, 1, 0)), foot_r=((-9.0, 0, -1.0), (-0.10, 0, 1), (0, 1, 0))),
            garden=dict(tilt=5.0, turn=-13.0, nod=7.0, gaze=(-9.0, -9.0), lids=(43.0, 16.0), smile=1.1, blush=0.7, lean=(1.5, 1.0, -4.0), wrist_r=(-15.0, 107.0, 24.0), elbow_r=(-0.6, -1.0, -0.2), thumb_r=(0.55, 0.45, -0.6), fingers_r=PINCH['angles'], wrist_l=(11.2, 104.5, 19.8), elbow_l=(0.8, -1.0, -0.1), thumb_l=(0.1, 1.0, -0.3), fingers_l=[58, 66, 34, 5, 60, 70, 36, 0, 62, 72, 38, -5, 24, 30, 36, 60], foot_l=((9.0, 0, 5.0), (0.20, 0, 1), (0, 1, 0)), foot_r=((-10.0, 0, -3.5), (-0.30, 0, 1), (0, 1, 0))),
            care=dict(tilt=-6.0, turn=8.0, nod=7.0, gaze=(4.0, -6.0), lids=(41.0, 19.0), slant=6.0, smile=0.9, blush=0.7, lean=(1.0, 3.0, 0.0), wrist_l=(11.8, 91.5, 27.0), wrist_r=(-11.8, 90.5, 27.5), elbow_l=(0.8, -0.4, -1.0), elbow_r=(-0.8, -0.4, -1.0), thumb_l=(0.75, 0.65, 0.0), thumb_r=(-0.75, 0.65, 0.0), fingers_l=[16, 24, 14, 6, 16, 26, 15, 0, 20, 30, 16, -6, 8, 10, 20, 4], fingers_r=[16, 24, 14, 6, 16, 26, 15, 0, 20, 30, 16, -6, 8, 10, 20, 4]),
            work=dict(tilt=5.0, turn=6.0, nod=20.0, gaze=(4.0, -14.0), lids=(34.0, 20.0), slant=-1.0, smile=0.7, blush=0.4, lean=(0.0, 1.5, 0.0), wrist_l=(16.0, 100.0, 18.0), wrist_r=(-10.0, 104.0, 24.0), elbow_l=(1.0, -0.9, -0.5), elbow_r=(-1.0, -0.6, -0.5), thumb_l=(0.80, 0.25, 0.45), thumb_r=(0.45, 0.55, -0.6), fingers_l=[24, 44, 30, 8, 22, 44, 30, 0, 24, 46, 32, -8, 14, 26, 58, 40], fingers_r=PINCH['angles'], foot_r=((-10.0, 0, 4.0), (-0.25, 0, 1), (0, 1, 0))),
            bare=dict(FACE, turn=10.0), small=dict(tilt=-8.0, turn=-12.0, nod=-9.0, gaze=(-6.0, 9.0), lids=(51.0, 15.0), slant=5.0, smile=1.2, blush=0.8, wrist_l=(13.6, 26.0, 4.0), wrist_r=(-13.4, 27.0, 4.5), foot_l=((5.8, 0, 0.8), (0.30, 0, 1), (0, 1, 0)), foot_r=((-5.8, 0, 0), (-0.26, 0, 1), (0, 1, 0))))
def reach(who, q, e, at, to):
    """The same pose with one wrist moved, so that a point of that hand (in the hand's own frame) comes to a place in the world."""
    q = dict(q); w = V(*q['wrist_' + e])
    for _ in range(40): q['wrist_' + e] = tuple(w); P = solve(who, q); w = w + 0.8 * (V(*to) - P['up']((np.append(at, 1) @ np.array(P['hand_' + e]))[:3]))
    return q
SPARE = V(0.2, 6.6, 2.75); PART = V(6.0, 113.0, 32.0)      # what he is mending lies in his left palm, here; and there in the world
def mending(q):
    q = reach('big', q, 'l', SPARE, PART); return reach('big', q, 'r', PINCH['at'], PART + V(-8.2, 8.4, 1.0))
def props(s, R, wear, q):
    """What he has in his hands."""
    P = solve('big', q); K = R + '/props'
    if wear == 'garden':      # a dandelion clock, and two more in the pocket of his pack
        M = K + '/looks/'; UsdGeom.Xform.Define(s, K); material(s, M + 'fluff', 'standard_hair', base=1.0, base_color=(0.97, 0.96, 0.93), melanin=0.0, roughness=0.28, roughness_azimuthal=0.35, ior=1.45, diffuse=0.10, diffuse_color=(0.95, 0.94, 0.9)); material(s, M + 'nut', base_color=(0.34, 0.215, 0.105), specular_roughness=0.5); material(s, M + 'stem', base_color=(0.42, 0.47, 0.19), specular_roughness=0.36, subsurface_weight=0.75, subsurface_color=(0.60, 0.66, 0.27), subsurface_radius=0.22)
        h = np.array(P['hand_r']); a = P['up']((np.append(PINCH['at'], 1) @ h)[:3]); b = [P['up'](p) for p in ((-15.0, 107.0, -18.0), (-12.8, 107.0, -19.5))]
        for i, (o, d, n, r) in enumerate(((a, V(0.10, 1, 0.05), 150, 15.0), (b[0], V(-0.22, 1, 0.10), 120, 21.0), (b[1], V(0.05, 1, -0.12), 120, 27.0))):
            d = unit(d); st = [o - d * 6.0 + V(-0.8, 0, 0.3), o - d * 2.5, o, o + d * r * 0.5 + V(0.15, 0, 0), o + d * r]; D = f'{K}/clock_{i}'; procedural(s, D, 'h5_dandelion', M + 'fluff', stem=st, stem_radius=0.18, seeds=n, hairs=72, only='fluff', seed=3 + i, bare=(0.7, 0.6, 0.2), gone=0.0 if i else 0.12); same_but(s, D + '_seeds', D, M + 'nut', only='seeds'); same_but(s, D + '_stem', D, M + 'stem', only='stem')
    if wear == 'care':        # a blanket, folded
        UsdGeom.Xform.Define(s, K); place(s.GetPrimAtPath(K), P['upper']); cloth_look(s, K + '/looks/blanket', (0.36, 0.50, 0.56), 0.16, 0.8, 0.35); o = V(0, 96.4, 24.0)
        for i in range(4): part(s, f'{K}/fold_{i}', 'turn.box', K + '/looks/blanket', 0.06, matrix(o + V((-0.4, 0.3, -0.2, 0.4)[i], 2.15 * i, (0.2, -0.2, 0.3, 0)[i])), size=[15.6 - 0.25 * i, 1.10, 10.6, 1.05])
    if wear == 'work':        # one of his own elbows, in his left palm, and a screwdriver
        UsdGeom.Xform.Define(s, K); L = lambda n: f'{R}/looks/{n}'; h = np.array(P['hand_l']); X_ = UsdGeom.Xform.Define(s, K + '/part'); c = P['up']((np.append(SPARE, 1) @ h)[:3]); Qm = np.array(P['upper'])[:3, :3]; ax = [unit(h[i, :3]) @ Qm for i in range(3)]; f = ax[2]; x = ax[1]; place(X_.GetPrim(), matrix(c, f, x, np.cross(f, x))); [part(s, f'{K}/part/{n}', 'joint.' + n, L(m), 0.03, size=[3.6, 1.5]) for n, m in (('core', 'graphite'), ('face', 'copper'), ('cap', 'white'))]
        g = P['up']((np.append(PINCH['at'], 1) @ np.array(P['hand_r']))[:3]); tip = c + f * 1.75; d = unit(tip - g); part(s, K + '/blade', 'rod', L('chrome'), 0.02, size=[*tip, *(g + d * 0.5), 0.16]); part(s, K + '/handle', 'rod', L('orange'), 0.03, size=[*(g + d * 1.4), *(g - d * 8.5), 0.62])
SIZE = dict(home=(81.0, 176, 0.0), garden=(83.0, 180, 0.0), care=(81.0, 176, 4.0), work=(81.0, 176, 4.0), bare=(81.0, 176, 0.0), small=(35.0, 82, 0.0))      # where to aim, how tall a picture, and how far forward he comes
ANGLE = dict(home=17, garden=-26, care=22, work=24, bare=20, small=-14)
HOLD['work'] = mending(HOLD['work'])
def solo(who, size=(1200, 1500), AA=3, AAmax=8, name=None, **k):
    """One outfit, whole."""
    k.setdefault('aovs', MATTE); small = who == 'small'; s = shot(name or who, size, AA, AAmax, who='small' if small else 'big', wear='home' if small else who, colour='marigold' if small else None, paper=k.pop('paper', {'work': 'sky', 'bare': 'stone', 'small': 'marigold'}.get(who)), **k); mid, tall, z = SIZE[who]; a, h = ANGLE[who], 5.0; d = 760.0 if not small else 420.0; aim = V(0, mid, z); cam = aim + d * V(sin(a) * cos(h), sin(h), cos(a) * cos(h)); q = HOLD[who]
    write_pose(s, '/H5', 'small' if small else 'big', q, 'home' if small else who)
    if not small: props(s, '/H5', who, q)
    camera(s, '/camera', cam, aim, math.degrees(2 * math.atan(tall * 1.06 * min(1, size[0] / size[1]) / 2 / d)), size, fstop=8.0, focus=d - 12)
    if who in ('home', 'garden', 'care', 'small'): A(s, U + '/jumper', fibres=4)
    s.GetRootLayer().Save(); return s

ROW = [('garden', -127, 10), ('care', -63, 6), ('home', 0, 0), ('small', 44, -8), ('work', 91, -12)]
def lineup(size=(2400, 1200), AA=3, AAmax=8, name='lineup', **k):
    """One robot, dressed for what there is to do; and a small one."""
    s = shot(name, size, AA, AAmax, None, paper='white', **k)
    for who, x, turn in ROW:
        small = who == 'small'; R = '/' + who; another(s, R, 'small' if small else 'big', 'home' if small else who, 'marigold' if small else None, matrix((x, 0, 6 if small else 0), (cos(turn), 0, -sin(turn)), (0, 1, 0), (sin(turn), 0, cos(turn)))); write_pose(s, R, 'small' if small else 'big', HOLD[who], 'home' if small else who); [A(s, R + '/upper/jumper', fibres=2) for _ in (0,) if who != 'work']
        if not small: props(s, R, who, HOLD[who])
    d = 1250.0; cam = V(-16, 104, d); camera(s, '/camera', cam, V(-16, 82.5, 0), 8.9, size, fstop=11.0, focus=d - 14); s.GetRootLayer().Save(); return s

FL = 70.3      # how far he comes down to sit: the floor is at this height in his own frame
SIT = dict(tilt=-12.0, turn=7.0, nod=17.0, gaze=(0.0, -12.0), lids=(-15.5, 18.0), slant=-6.0, smile=0.8, blush=0.75, lean=(0.0, 13.0, 0.0), foot_l=((8.0, FL, 37.0), (0.16, 0, 1), (0, 1, 0)), foot_r=((-8.0, FL, 37.0), (-0.16, 0, 1), (0, 1, 0)), knee_l=(0.22, 1, 0.1), knee_r=(-0.22, 1, 0.1), wrist_l=(5.0, 100.0, 34.0), wrist_r=(-4.0, 97.5, 35.5), elbow_l=(1.0, -0.25, 0.0), elbow_r=(-1.0, -0.25, 0.0), thumb_l=(-0.1, 1.0, 0.1), thumb_r=(0.1, 1.0, 0.1), fingers_l=[22, 26, 14, 5, 24, 28, 16, 0, 26, 30, 18, -5, 14, 18, 40, 30], fingers_r=[22, 26, 14, 5, 24, 28, 16, 0, 26, 30, 18, -5, 14, 18, 40, 30])
def night(size=(1500, 1200), AA=3, AAmax=9, name='night', colour='oat', **k):
    """He charges on a rug whose yarn carries light: strands that glow, a moon through a window, and a little haze in the air."""
    s = shot(name, size, AA, AAmax, colour=colour, set_=None, groups=('moon', 'window', 'room'), asset_at=matrix((0, -FL, -8)), GI_diffuse_depth=4, GI_diffuse_samples=2, imagers=(DN, bloom(1.0, 1.2)), **k); write_pose(s, '/H5', 'big', SIT); y, r = BIG['wool']; A(s, U + '/jumper', trunk_y=[80.0] + y[3:], trunk=[(14.2, 10.6, 0.2)] + r[3:], hem=2.4); L = '/room/looks/'      # sitting down, his jumper rides up; UsdGeom.Xform.Define(s, '/room')
    material(s, L + 'wall', base_color=(0.30, 0.33, 0.37), specular_roughness=0.6, base_diffuse_roughness=0.5); material(s, L + 'floor', base_color=(0.215, 0.135, 0.085), specular_roughness=0.34, specular_weight=0.8); material(s, L + 'frame', base_color=(0.55, 0.55, 0.54), specular_roughness=0.4)
    material(s, L + 'rug', nodes={**TINT, 'shade': ('osl', dict(code=WOOL, tint='@tint', shade=(0.50, 0.40, 0.30), vary=0.35))}, base_color='@shade', base_diffuse_roughness=0.7, specular_roughness=0.6, specular_weight=0.3, fuzz_weight=0.3, fuzz_roughness=0.6, fuzz_color=(0.8, 0.7, 0.6)); material(s, L + 'glow', base_color=(0.8, 0.7, 0.55), emission_luminance=2700.0, emission_color=(1.0, 0.40, 0.105))
    for n, v in (('halo', 60.0), ('light', 1600.0), ('earglow', 700.0), ('face', 2200.0)): glow(s, '/H5/looks/' + n, v)      # asleep, his own lamps are turned down
    box(s, '/room/floor', (-400, -5, -130), (400, 0, 500), L + 'floor'); box(s, '/room/back', (-400, 0, -140), (400, 320, -130), L + 'wall'); box(s, '/room/skirting', (-400, 0, -130), (400, 9, -128.4), L + 'frame'); W = -190.0; a, b, c, d = (-88.0, 42.0, 70.0, 230.0)
    [box(s, f'/room/left_{i}', lo, hi, L + 'wall') for i, (lo, hi) in enumerate([((W - 12, 0, -130), (W, 320, a)), ((W - 12, 0, b), (W, 320, 500)), ((W - 12, 0, a), (W, c, b)), ((W - 12, d, a), (W, 320, b))])]; [box(s, f'/room/bar_{i}', lo, hi, L + 'frame') for i, (lo, hi) in enumerate([((W - 8, c, (a + b) / 2 - 1.6), (W - 4, d, (a + b) / 2 + 1.6)), ((W - 8, (c + d) / 2 - 1.6, a), (W - 4, (c + d) / 2 + 1.6, b))])]
    procedural(s, '/room/rug', 'h5_rug', L + 'rug', matrix((0, 0, 10)), radius=64.0, only='wool'); same_but(s, '/room/rug_light', '/room/rug', L + 'glow', only='light'); place(s.GetPrimAtPath('/room/rug_light'), matrix((0, 0, 10)))
    rect_light(s, '/room/moon', V(-640, 460, 190), V(-20, 60, -70), (20, 20), 6200.0, (0.50, 0.70, 1.0), 'moon'); rect_light(s, '/room/window', V(-186, 150, 165), V(0, 58, 6), (80, 140), 16.0, (0.60, 0.77, 1.0), 'window'); rect_light(s, '/room/fill', V(150, 200, 420), V(0, 40, 0), (260, 160), 0.14, (0.45, 0.62, 1.0), 'room')
    atmosphere(s, '/room/air', 'atmosphere_volume', density=0.0014, samples=4, eccentricity=0.35, rgb_density=(0.85, 0.92, 1.0)); cam = V(104, 84, 285); aim = V(-1, 45.0, 6); camera(s, '/camera', cam, aim, 21.0, size, fstop=4.0, focus=dist(cam, (0, 80, 20)), aperture_blades=7); A(s, U + '/jumper', fibres=3); s.GetRootLayer().Save(); return s

def winter(size=(1200, 1500), AA=3, AAmax=9, name='winter', pose=None, **k):
    """The winter jumper, as a portrait."""
    k.setdefault('aovs', MATTE); s = shot(name, size, AA, AAmax, wear='winter', paper=k.pop('paper', 'oat'), **k); q = dict(FACE, tilt=5.0, turn=12.0, nod=4.0, gaze=(6.0, -2.0), smile=1.1, blush=0.7, wrist_l=(20.8, 84.0, 9.0), wrist_r=(-20.8, 84.0, 9.0)); write_pose(s, '/H5', 'big', pose or q, 'winter'); d = 700.0; a, h = 14.0, 4.0; aim = V(0, 118.5, 0); cam = aim + d * V(sin(a) * cos(h), sin(h), cos(a) * cos(h)); camera(s, '/camera', cam, aim, math.degrees(2 * math.atan(80.0 / 2 / d)), size, fstop=0.0, focus=d - 12); s.GetRootLayer().Save(); return s

def pair(size=(1200, 1500), AA=3, AAmax=9, name='pair', fibres=24, near_hands=False, **k):
    """Both of them in the winter jumper, hand in hand. The small one's is red."""
    k.setdefault('aovs', MATTE); B0, S0 = V(16.0, 0, 0), V(-33.0, 0, 5.0); s = shot(name, size, AA, AAmax, wear='winter', paper=k.pop('paper', 'stone'), asset_at=matrix(B0), **k); another(s, '/small', 'small', 'winter', None, matrix(S0)); hold = V(-8.0, 62.8, 9.0)
    big = dict(FACE, tilt=9.0, turn=-24.0, nod=15.0, gaze=(-9.0, -10.0), lids=(40.0, 20.0), slant=5.0, smile=1.15, blush=0.75, lean=(1.4, 1.5, 4.0), wrist_r=(-23.0, 74.0, 8.0), elbow_r=(-1.0, -0.1, -0.5), thumb_r=(1.0, 0.0, 0.10), fingers_r=[34, 58, 42, 2, 38, 62, 44, 0, 42, 64, 46, -2, 24, 34, 44, 40], wrist_l=(21.6, 74.0, 5.0), foot_l=((9.8, 0, 3.0), (0.30, 0, 1), (0, 1, 0)), foot_r=((-8.6, 0, 0.0), (-0.20, 0, 1), (0, 1, 0)))
    tot = dict(tilt=-7.0, turn=22.0, nod=-17.0, gaze=(9.0, 12.0), lids=(53.0, 15.0), slant=5.0, smile=1.25, blush=0.85, lean=(-3.0, 0.0, 0.0), wrist_l=(20.0, 57.0, 3.0), elbow_l=(0.3, -0.6, 0.5), thumb_l=(-1.0, 0.3, 0.0), fingers_l=[38, 60, 44, 3, 40, 62, 44, 0, 42, 64, 46, -3, 20, 30, 40, 40], wrist_r=(-13.4, 27.0, 4.5), foot_l=((5.6, 0, 0.6), (0.26, 0, 1), (0, 1, 0)), foot_r=((-5.8, 0, 0), (-0.26, 0, 1), (0, 1, 0)))
    big = reach('big', big, 'r', (0.0, 11.3, 0.0), hold - B0); tot = reach('small', tot, 'l', (0.0, 11.0, 0.0), hold + V(0.0, 0.9, -2.1) - S0); write_pose(s, '/H5', 'big', big, 'winter'); write_pose(s, '/small', 'small', tot, 'winter')
    A(s, U + '/jumper', fibres=fibres, fibre=float(0.0030 * (28 / fibres) ** 0.5)); A(s, '/small/upper/jumper', fibres=fibres, fibre=float(0.0019 * (28 / fibres) ** 0.5), lining=0.165); wool = UsdShade.Shader(s.OverridePrim('/small/looks/heather/shade'))
    for n, c in (('a', (0.42, 0.010, 0.030)), ('b', (0.74, 0.115, 0.050)), ('d', (0.10, 0.03, 0.13))): wool.CreateInput('param_' + n, Sdf.ValueTypeNames.Color3f).Set(Gf.Vec3f(*c))
    d = 640.0; a, h = -5.0, 3.5; aim = V(-6.0, 80.0, 0); cam = aim + d * V(sin(a) * cos(h), sin(h), cos(a) * cos(h)); fov = math.degrees(2 * math.atan(180.0 * size[0] / size[1] / 2 / d)); camera(s, '/camera', cam, aim, fov, size, fstop=5.6, focus=d - 10)
    if near_hands: camera(s, '/camera_hands', cam, aim, fov, size, window=(-0.02, -0.17, 0.16))
    s.GetRootLayer().Save(); return s

AT = (3.55, 113.4, 11.9)      # where the dive goes: a place on his jumper, and the camera finds what is there
def dive(size=(1200, 1500), AA=3, AAmax=8, name='dive', levels=7, step=4.2, to=None, fibres=212, first=0, **k):
    """One jumper, seen from across the room and then nearer, step by step, to a single fibre. One load of the scene, a camera for each step, all at the same place: only the window closes in."""
    s = shot(name, size, AA, AAmax, wear='winter', paper=k.pop('paper', 'oat'), aovs=(), groups=(), **k); q = dict(FACE, tilt=5.0, turn=14.0, nod=4.0, gaze=(7.0, -2.0), smile=1.1, blush=0.7, wrist_l=(20.8, 84.0, 9.0), wrist_r=(-20.8, 84.0, 9.0), foot_l=((10.4, 0, 3.5), (0.34, 0, 1), (0, 1, 0)), foot_r=((-9.0, 0, -1.0), (-0.10, 0, 1), (0, 1, 0))); write_pose(s, '/H5', 'big', q, 'winter'); T = V(*(to or AT)); A(s, U + '/jumper', fibres=fibres, fibre=float(0.0012 * (212 / fibres) ** 0.5), focus_at=tuple(map(float, T)), focus_radius=0.8)
    d = 620.0; a, h = 14.0, 4.0; aim = V(0, 81.0, 0); z = V(sin(a) * cos(h), sin(h), cos(a) * cos(h)); cam = aim + d * z; fov = math.degrees(2 * math.atan(186.0 * size[0] / size[1] / 2 / d)); x = unit(np.cross((0, 1, 0), z)); y = np.cross(z, x); v = T - cam; f = math.tan(math.radians(fov) / 2); t = V(v @ x / -(v @ z) / f, v @ y / -(v @ z) / f * size[0] / size[1])
    for i in range(levels): w = step ** -(i + first); c = t * (1 - w); camera(s, f'/camera_{i}' if i else '/camera', cam, aim, fov, size, window=(float(c[0]), float(c[1]), w)); (also(s, i, f'/camera_{i}', f'{name}_{i}.exr') if i else None)
    a, h = 14.0, 4.0; aim = V(0, 119.5, 0); camera(s, '/camera_p', aim + 640.0 * V(sin(a) * cos(h), sin(h), cos(a) * cos(h)), aim, math.degrees(2 * math.atan(94.0 * size[0] / size[1] / 2 / 640.0)), size); also(s, 'p', '/camera_p', name + '_p.exr')      # and a portrait
    s.GetRootLayer().Save(); return s

STAND = '''// Which jumper: the wool of whoever stands here. The floor is laid out in places, and the colour is the place's, so two thousand robots can share one jumper's threads
shader h5_stand(float tint = 0.5, float wide = 92, float deep = 112, float vary = 0.22, output color out = 0)
{
    float i = floor(P[0] / wide + 0.5), j = floor(P[2] / deep + 0.5), h = cellnoise(i * 1.31 + 7.7, j * 2.17 + 3.1), g = cellnoise(i + 40.5, j + 90.5); color c[7] = {color(0.870, 0.860, 0.840), color(0.930, 0.840, 0.700), color(0.780, 0.235, 0.110), color(0.300, 0.375, 0.160), color(0.060, 0.092, 0.175), color(0.940, 0.440, 0.040), color(0.330, 0.470, 0.540)};
    int k = h < 0.24 ? 0 : h < 0.40 ? 1 : h < 0.52 ? 2 : h < 0.66 ? 3 : h < 0.78 ? 4 : h < 0.90 ? 5 : 6; out = c[k] * (0.86 + 0.28 * g) * (1 + vary * (2 * tint - 1));
}'''
ACROSS, DEEP, WIDE_, DEEP_ = 33, 62, 92.0, 112.0      # 33 x 62 = 2,046 places on the floor
AWAKE = (1, 3)      # and this one cannot sleep: across from the middle, back from the front
SKY = '''// Early morning, through mist: warm low down, paler above
shader h5_sky(output color out = 0) { out = mix(color(1.75, 1.20, 0.72), color(0.70, 0.98, 1.35), smoothstep(150, 1100, P[1])); }'''
def factory(size=(2000, 2500), AA=3, AAmax=6, name='factory', fine=3, wide=False, **k):
    """The first 2,046, the morning they go home. The sun comes in by the rooflights in bars, and the first has just reached row four, where one is awake."""
    s = shot(name, size, AA, AAmax, who=None, set_=None, **{**dict(groups=(), GI_diffuse_depth=3, imagers=(DN, bloom(0.8, 1.6)), light_samples=2), **k}); L = '/hall/looks/'; UsdGeom.Xform.Define(s, '/hall'); rng = np.random.default_rng(46); N = 8
    r = lambda a: float(rng.uniform(-a, a)); place_ = lambda i, j: (float((i - ACROSS // 2) * WIDE_), 0.0, float(-j * DEEP_)); first = [(int(rng.integers(ACROSS)), int(rng.integers(14, DEEP))) for _ in range(N)]; UsdGeom.Xform.Define(s, '/crowd'); parts = None
    for i, c in enumerate(first):      # eight who are really there, each asleep in his own way; the other 2,037 are instances of them
        R = f'/crowd/p{i}'; another(s, R, 'big', 'home', 'stone', matrix(place_(*c))); write_pose(s, R, 'big', dict(tilt=r(7), turn=r(9), nod=9 + r(6), gaze=(0.0, -10.0), lids=(-15.5, 18.0), slant=-5.0, smile=0.75, blush=0.5, lean=(r(1.2), r(1.0), r(3)), wrist_l=(21.0 + r(1), 74.0 + r(1), 5.0 + r(2)), wrist_r=(-21.0 + r(1), 74.0 + r(1), 5.0 + r(2)), foot_l=((9.0 + r(1), 0, r(1)), (0.16 + r(.08), 0, 1), (0, 1, 0)), foot_r=((-9.0 + r(1), 0, r(1)), (-0.16 + r(.08), 0, 1), (0, 1, 0))), 'home'); have = []
        for p in Usd.PrimRange(s.GetPrimAtPath(R)):      # seen from farther off: coarser parts, fewer threads
            if p.GetTypeName() == 'ArnoldProceduralCustom': have.append(str(p.GetPath())[len(R) + 1:])
            a = p.GetAttribute('arnold:cell')
            if a and a.HasValue(): put(s.OverridePrim(p.GetPath()), 'arnold:cell', float(a.Get() * 2.0))
        parts = have if parts is None else parts; assert parts == have; A(s, R + '/upper/jumper', fibres=2, fuzz=0.45, steps=10)
        for e in 'lr': q = R + f'/upper/arm_{e}/low/shell'; z = [float(v) for v in s.GetPrimAtPath(q).GetAttribute('arnold:size').Get()]; z[1] *= 0.84; A(s, q, size=z)      # slimmer under the sleeve, where it bends
        material(s, f'/crowd/wool_{i}', nodes={**TINT, 'stand': ('osl', dict(code=STAND, tint='@tint'))}, base_color='@stand', base_diffuse_roughness=0.7, specular_roughness=0.55, specular_weight=0.35, fuzz_weight=0.3, fuzz_roughness=0.6, fuzz_color=(0.9, 0.86, 0.8)); bind(s.OverridePrim(R + '/upper/jumper'), f'/crowd/wool_{i}')
        for n, v in (('halo', 40.0), ('light', 2600.0), ('earglow', 1100.0), ('face', 2600.0)): glow(s, f'{R}/looks/{n}', v)
    at, tn, like = [], [], []
    for j in range(DEEP):
        for i in range(ACROSS):
            if (i - ACROSS // 2, j) == AWAKE: spot = V(*place_(i, j))
            elif (i, j) not in first: x, _, z = place_(i, j); at.append((x + r(1.5), 0.0, z + r(1.5))); tn.append(r(3.0)); like.append(int(rng.integers(N)))
    assert len(at) + N + 1 == ACROSS * DEEP == 2046; procedural(s, '/crowd/others', 'h5_many', None, of=[f'/crowd/p{i}' for i in range(N)], stands=[place_(*c) for c in first], parts=parts, like=like, at=at, turned=tn)
    another(s, '/awake', 'big', 'home', 'marigold', matrix(spot)); write_pose(s, '/awake', 'big', dict(HOLD['home'], turn=6.0, tilt=9.0, nod=-9.0, gaze=(2.0, 10.0), lids=(52.0, 14.0), smile=1.25, blush=0.8, wrist_r=(-23.0, 146.0, 10.0), elbow_r=(-1.0, -0.2, 0.0), thumb_r=(0.95, 0.1, 0.25), foot_l=((9.2, 0, 0), (0.14, 0, 1), (0, 1, 0)), foot_r=((-9.2, 0, 0), (-0.14, 0, 1), (0, 1, 0))), 'home'); A(s, '/awake/upper/jumper', fibres=fine)
    material(s, L + 'floor', base_color=(0.30, 0.292, 0.28), specular_roughness=0.17, specular_weight=1.0, base_diffuse_roughness=0.3); material(s, L + 'line', base_color=(0.80, 0.30, 0.05), specular_roughness=0.4); material(s, L + 'wall', base_color=(0.70, 0.69, 0.665), specular_roughness=0.6); material(s, L + 'steel', base_color=(0.62, 0.62, 0.61), specular_roughness=0.4)
    X, Z0, Z1, H, W0 = 2150.0, 900.0, -7600.0, 980.0, 460.0; box(s, '/hall/floor', (-X, -20, Z1), (X, 0, Z0), L + 'floor'); box(s, '/hall/right', (X, 0, Z1), (X + 20, H, Z0), L + 'wall'); box(s, '/hall/front', (-X, 0, Z0), (X, H + 24, Z0 + 20), L + 'wall')
    n = 12; step = (Z0 - Z1) / n; away = unit(V(-0.50 * cos(38), sin(38), 0.866 * cos(38))); up = (H - 126.0) / away[1]; pane = spot + V(0, 126, 0) + away * up      # away: to the sun; pane: where its light must come through the roof to fall on his face
    for i in range(n):      # the left wall is windows
        z = Z0 - (i + 0.5) * step; box(s, f'/hall/sill_{i}', (-X - 20, 0, z - step / 2), (-X, 70, z + step / 2), L + 'wall'); box(s, f'/hall/head_{i}', (-X - 20, 930, z - step / 2), (-X, H, z + step / 2), L + 'wall'); box(s, f'/hall/pier_{i}', (-X - 30, 0, z - step / 2 - 60), (-X + 10, H, z - step / 2 + 60), L + 'wall'); [box(s, f'/hall/mull_{i}_{j}', (-X - 14, 70, z + (j - 1) * 145 - 5), (-X - 4, 930, z + (j - 1) * 145 + 5), L + 'steel') for j in range(3)]; box(s, f'/hall/tran_{i}', (-X - 14, 500, z - step / 2), (-X - 4, 510, z + step / 2), L + 'steel')
        [box(s, f'/hall/post_{i}_{j}', (x - 14, 0, z - step / 2 - 14), (x + 14, H, z - step / 2 + 14), L + 'steel') for j, x in enumerate((-X + 260, X - 260))]
    P, W_, D_ = 6 * DEEP_, 330.0, 236.0; zs = [pane[2] - P * j for j in range(-1, 13)]; far = pane[2] + 2 * P      # the roof: a row of rooflights to every six rows of robots
    for j, z in enumerate(zs):
        box(s, f'/hall/roof_{j}', (-X, H, z + D_ / 2), (X, H + 24, far), L + 'wall'); far = z - D_ / 2; box(s, f'/hall/beam_{j}', (-X, H - 46, z + P / 2 - 11), (X, H, z + P / 2 + 11), L + 'steel')
        for i in range(-6, 7): x = pane[0] + (i + 0.5) * 460.0; box(s, f'/hall/rib_{j}_{i + 6}', (max(-X, x - (460 - W_) / 2), H, z - D_ / 2), (min(X, x + (460 - W_) / 2), H + 24, z + D_ / 2), L + 'wall') if abs(x) < X + 60 else None
    box(s, '/hall/roof_end', (-X, H, Z1 - 200), (X, H + 24, far), L + 'wall')
    for i in range(3): z = Z0 - (i + 0.5) * (Z0 - Z1) / 3; rect_light(s, f'/lamps/window_{i}', V(-X - 40, 500, z), V(0, 380, z), ((Z0 - Z1) / 3, 860), 2.2, (0.66, 0.82, 1.0)); rect_light(s, f'/lamps/roof_{i}', V(0, H - 60, z), V(0, 0, z - 1), (2 * X - 60, (Z0 - Z1) / 3), 0.42, (0.72, 0.86, 1.0))      # the sky: seven large lamps
    rect_light(s, '/lamps/end', V(0, 480, Z1 - 60), V(0, 300, 0), (2 * X, 940), 2.6, (1.0, 0.84, 0.66)); material(s, L + 'sky', nodes={'sky': ('osl', dict(code=SKY))}, base_weight=0.0, specular_weight=0.0, emission_luminance=1000.0, emission_color='@sky')
    for n_, q in (('left', [(-X - 60, -40, Z0 + 400), (-X - 60, -40, Z1 - 900), (-X - 60, 1500, Z1 - 900), (-X - 60, 1500, Z0 + 400)]), ('end', [(-X - 900, -40, Z1 - 80), (X + 900, -40, Z1 - 80), (X + 900, 2300, Z1 - 80), (-X - 900, 2300, Z1 - 80)]), ('top', [(-X - 60, H + 60, Z0 + 900), (X + 60, H + 60, Z0 + 900), (X + 60, H + 60, Z1 - 900), (-X - 60, H + 60, Z1 - 900)])):      # what is seen through the glass: it is only looked at, and casts nothing
        m = UsdGeom.Mesh.Define(s, '/hall/sky_' + n_); m.CreatePointsAttr([Gf.Vec3f(*map(float, v)) for v in q]); m.CreateFaceVertexCountsAttr([4]); m.CreateFaceVertexIndicesAttr([0, 1, 2, 3]); m.CreateSubdivisionSchemeAttr('none'); m.CreateDoubleSidedAttr(True); bind(m.GetPrim(), L + 'sky'); [put(m.GetPrim(), 'primvars:arnold:visibility:' + v, False) for v in ('shadow', 'diffuse_reflect', 'diffuse_transmit', 'volume', 'subsurface')]
    [box(s, f'/hall/bar_{j}', (x - 9, 0, Z1 - 16), (x + 9, H + 24, Z1 + 16), L + 'steel') for j, x in enumerate(np.linspace(-X, X, 17))]; [box(s, f'/hall/rail_{j}', (-X, y - 7, Z1 - 10), (X, y + 7, Z1 + 10), L + 'steel') for j, y in enumerate((245, 490, 735))]
    for i in range(ACROSS + 1): x = (i - ACROSS / 2) * WIDE_; box(s, f'/hall/line_{i}', (x - 1.6, 0.0, -(DEEP - 0.5) * DEEP_), (x + 1.6, 0.06, 0.5 * DEEP_), L + 'line')
    sun = UsdLux.DistantLight.Define(s, '/lamps/sun'); sun.CreateNormalizeAttr(True); sun.CreateIntensityAttr(7.0); sun.CreateAngleAttr(0.6); sun.CreateColorAttr(Gf.Vec3f(1.0, 0.74, 0.46)); place(sun.GetPrim(), look_at(away * 1000, V(0, 0, 0))); atmosphere(s, '/hall/air', 'atmosphere_volume', density=0.000040, samples=2, eccentricity=0.0, rgb_density=(1.0, 0.98, 0.95))
    cam = V(210, 430, 720); aim = V(-40, 117, -560) if wide else V(70, 98, -560); camera(s, '/camera', cam, aim, 37.0 if wide else 36.0, size, fstop=0.0); s.GetRootLayer().Save(); pinned(s, name, {'him': (spot + V(0, 128, 0), 200 if wide else 118)}); return s

TALL = 0.45      # a phone's picture is this much of the wide one, across, with him in the middle
def him(size=(2400, 3000), AA=2, AAmax=6, name='him', **k):
    """The one who is awake, through the wide picture's own lens: the part of it that a phone flies into."""
    s = factory((2400, 1350), AA, AAmax, name, fine=12, wide=True, **k); x, y, w = json.load(open(f'{SHOTS_}/{name}.pins.json'))['him']; os.remove(f'{SHOTS_}/{name}.pins.json'); z, l, t = closer(0.5, y, w * 0.59 / TALL, 9.0); x0 = x - TALL / 2 + l * TALL; UsdRender.Settings(s.GetPrimAtPath('/Render/settings')).GetResolutionAttr().Set(Gf.Vec2i(*size))
    c = UsdGeom.Camera(s.GetPrimAtPath('/camera')); W, H = c.GetHorizontalApertureAttr().Get(), c.GetVerticalApertureAttr().Get(); c.GetHorizontalApertureAttr().Set(float(W * TALL / z)); c.GetVerticalApertureAttr().Set(float(H / z)); c.CreateHorizontalApertureOffsetAttr(float((x0 + 0.5 * TALL / z - 0.5) * W)); c.CreateVerticalApertureOffsetAttr(float((0.5 - t - 0.5 / z) * H)); s.GetRootLayer().Save(); return s

GLASS = grip.wrap()
def drink(size=(1600, 2000), AA=4, AAmax=14, name='drink', priorities=True, close=False, **k):
    """He hands you a glass of water. Glass, water, ice, air in the ice, air in the water, a straw with water in it, drops outside: each is a closed shape, they overlap where they touch, and every one knows its place."""
    s = shot(name, size, AA, AAmax, wear='winter', paper=k.pop('paper', 'rose'), GI_transmission_depth=32, GI_total_depth=36, GI_specular_depth=6, dielectric_priorities=priorities, **{**dict(groups=()), **k}); be = 47.0; d2 = V(sin(be), 0, cos(be)); zh = np.cross((0, 1, 0), d2); S = BIG['S'] * side(-1); y = 119.0; best = None
    for z in np.linspace(30, 48, 181):      # as far out as his arm goes with the forearm level
        W = V(1.5, y, z) - d2 * GLASS['at'][1] - zh * GLASS['at'][2]; E = W - d2 * BIG['arm'][1]; e = abs(np.linalg.norm(E - S) - BIG['arm'][0]); best = (e, z, W, E) if best is None or e < best[0] else best
    _, z, W, E = best; G = V(1.5, y - 3.5, z); q = dict(FACE, tilt=7.0, turn=5.0, nod=7.0, gaze=(5.0, -3.0), lids=(45.0, 19.0), smile=1.15, blush=0.75, wrist_r=tuple(W), elbow_r=tuple(E - 0.5 * (S + W)), thumb_r=(0, 1, 0), fingers_r=GLASS['angles'], wrist_l=(21.0, 80.0, 8.0)); write_pose(s, '/H5', 'big', q, 'winter'); A(s, U + '/jumper', fibres=24, fibre=0.0032)
    L = '/drink/looks/'; UsdGeom.Xform.Define(s, '/drink'); place(s.GetPrimAtPath('/drink'), matrix(G, (cos(-30), 0, -sin(-30)), (0, 1, 0), (sin(-30), 0, cos(-30)))); clear = lambda n, ior, pr, **c: material(s, L + n, base_weight=0.0, transmission_weight=1.0, specular_roughness=0.0, specular_ior=ior, transmission_shadow_density=0.0, dielectric_priority=pr, **c)
    clear('glass', 1.52, 6, transmission_color=(0.93, 0.975, 0.955), transmission_depth=6.0); clear('straw', 1.47, 5); clear('air', 1.0, 4); clear('ice', 1.31, 3, transmission_color=(0.93, 0.975, 1.0), transmission_depth=9.0); clear('water', 1.333, 1, transmission_color=(0.90, 0.965, 0.98), transmission_depth=24.0); clear('drops', 1.333, 2)
    material(s, L + 'lemon', nodes={'slice': ('osl', dict(code=LEMON))}, base_color='@slice', subsurface_weight=0.75, subsurface_color='@slice', subsurface_radius=0.12, subsurface_radius_scale=(1.0, 0.6, 0.2), specular_roughness=0.25, coat_weight=0.6, coat_roughness=0.08)
    for n, c in (('glass', .022), ('water', .030), ('ice', .026), ('straw', .018), ('lemon', .014), ('air', .1), ('drops', .1)): part(s, '/drink/' + n, 'drink.' + n, L + n, c)
    g = G + V(0, 6.0, 0); rect_light(s, '/drink/spark', g + V(-46, 26, -34), g, (14, 40), 60.0, kelvin(6200), 'strip'); rect_light(s, '/drink/glint', g + V(52, 10, -26), g, (10, 46), 40.0, kelvin(5400), 'strip')      # two narrow lamps behind him, for the ice
    if close: a, h = 13.0, 13.0; aim = g + V(0.4, 0.8, 0); D = 120.0; cam = aim + D * V(sin(a) * cos(h), sin(h), cos(a) * cos(h)); camera(s, '/camera', cam, aim, math.degrees(2 * math.atan(18.0 * size[0] / size[1] / 2 / D)), size, fstop=11.0, focus=D - 2.5, aperture_blades=7); s.GetRootLayer().Save(); return s
    a, h = 9.0, 6.0; aim = V(-1.0, 136.5, 18.0); D = 128.0; cam = aim + D * V(sin(a) * cos(h), sin(h), cos(a) * cos(h)); camera(s, '/camera', cam, aim, math.degrees(2 * math.atan(61.0 * size[0] / size[1] / 2 / D)), size, fstop=8.0, focus=dist(cam, g + V(0, 0, 3)), aperture_blades=7, aperture_blade_curvature=0.4); s.GetRootLayer().Save(); pinned(s, name, {'glass': (g + V(0.4, 0.6, 0), 14.6)}); return s
LEMON = '''// A slice of lemon: rind, pith, nine segments of fine cells and the skins between them, in the slice's own centimetres
shader h5_lemon(output color out = 0)
{
    point p = transform("object", P) - point(1.35, 9.1, 1.95); vector n = normalize(vector(0.40, 0.10, 1)), x = normalize(cross(vector(0, 1, 0), n)), y = cross(n, x); float a = dot(p, x), b = dot(p, y), r = sqrt(a * a + b * b), t = atan2(b, a) / M_2PI * 9, f = abs(mod(t, 1) - 0.5) * 2;
    float skin = smoothstep(1 - 0.13 / max(r, 0.2), 1 - 0.05 / max(r, 0.2), f), g = (mod(t, 1) - 0.5) * 0.7, cells = noise("perlin", vector((r - 0.3) * 4.5, (g + 0.06 * sin(r * 9)) * r * 15, floor(t) * 3.7)); color flesh = mix(color(0.86, 0.64, 0.05), color(0.99, 0.89, 0.30), cells); out = mix(flesh, color(0.99, 0.95, 0.74), max(0.85 * skin, max(1 - smoothstep(0.13, 0.22, r), smoothstep(1.14, 1.20, r)))); out = mix(out, color(0.95, 0.60, 0.006), smoothstep(1.30, 1.35, r));
}'''

LOOK = (11, 5)
def look(i, j, size=(640, 800), AA=2, AAmax=6, name=None, lids=None, **k):
    """He looks where a finger is: i across, j up. The portrait with a pose of a few numbers on top."""
    u, v = 2 * i / (LOOK[0] - 1) - 1, 2 * j / (LOOK[1] - 1) - 1; [k.setdefault(*p) for p in (('AA_adaptive_threshold', 0.035), ('groups', ()), ('aovs', ()))]
    return portrait(size, AA, AAmax, name or f'look_{i}_{j}', 4, None, dict(tilt=6.0 - 5.0 * u, turn=17 + 31 * u, nod=1.5 - 9.0 * v, gaze=(6.0 + 13.0 * u, 1.0 + 12.0 * v), lids=lids or (46.0 + 7 * v, 18.0 - 4 * v), slant=3.0, smile=1.0 + 0.12 * (1 - abs(u)), blush=0.45 + 0.3 * (1 - abs(u)) * (1 - abs(v))), **k)

DRAWN = SMILE.replace('shader h5_face(', 'shader h5_face_drawn(').replace('out = level * (warm * (line + halo) + rose * blush * 0.40 * exp(-(cx * cx + cy * cy)));', 'out = mix(color(1), color(0.90, 0.30, 0.05), line); out = mix(out, color(0.98, 0.72, 0.62), blush * 0.75 * (1 - smoothstep(0.9, 1.1, cx * cx + cy * cy)));').replace('point p = transform("object", P); out = 0;', 'point p = transform("object", P); out = 1;')
def drawing(size=(1600, 1600), AA=6, AAmax=6, name='front', view='front', who='big', wear='bare', **k):
    """An outline for the spec sheet: Arnold's toon shader and contour filter on the same asset."""
    s = shot(name, size, AA, AAmax, who, wear, set_=None, groups=(), aovs=(), imagers=(), enable_adaptive_sampling=False, **k); q = dict(gaze=(0, 0)); write_pose(s, '/H5', who, q, wear); ink = (0.055, 0.045, 0.040); M = '/toon/'; UsdGeom.Scope.Define(s, '/toon'); made = set(); H = U + '/head/'; T = [f'{U}/arm_{e}' for e in 'lr'] + [f'/H5/leg_{e}' for e in 'lr']
    def flat(n, c, prims, w=1.0):
        if n not in made: material(s, M + n, 'toon', base=0.0, specular=0.0, emission=1.0, emission_color=c, edge_color=ink, edge_width_scale=w, angle_threshold=32.0); made.add(n)
        [bind(s.OverridePrim(p), M + n) for p in prims]
    lim = [(f'{U}/arm_{e}/top', 'shoulder') for e in 'lr' if wear in ('bare', 'work')] + [(f'{U}/arm_{e}/low', 'elbow') for e in 'lr'] + [(f'/H5/leg_{e}/thigh', 'hip') for e in 'lr'] + [(f'/H5/leg_{e}/shin', n) for e in 'lr' for n in ('knee', 'ankle')]
    material(s, M + 'face', 'toon', nodes={'drawn': ('osl', dict(code=DRAWN, width=0.20))}, base=0.0, specular=0.0, emission=1.0, emission_color='@drawn', edge_color=ink, edge_width_scale=1.0, angle_threshold=32.0); bind(s.OverridePrim(H + 'shell'), M + 'face'); flat('white', (1.0, 1.0, 1.0), [H + 'lids', H + 'ear_ring', H + 'eye_l/white', H + 'eye_r/white', U + '/neck/spine', '/H5/pelvis', '/H5/foot_l/upper', '/H5/foot_r/upper'] + [p + '/shell' for p, n in lim if n != 'ankle'] + [f'{p}/{n}_cap' for p, n in lim]); flat('copper', (0.86, 0.50, 0.33), [f'{p}/{n}_face' for p, n in lim] + [f'{U}/arm_{e}/low/cuff' for e in 'lr'] + [U + '/neck/muscles'], 0.4); flat('dark', (0.22, 0.21, 0.205), [f'{p}/{n}_core' for p, n in lim] + [H + 'gasket', H + 'dot'], 0.4)
    flat('skin', (0.955, 0.90, 0.85), [f'{U}/hand_{e}/{p}' for e in 'lr' for p in ('flesh', 'nails')], 0.8); flat('sole', (0.60, 0.585, 0.56), ['/H5/foot_l/tread', '/H5/foot_r/tread'], 0.6); flat('cloth', (0.72, 0.70, 0.66), [H + 'ear_cloth', H + 'ear_glow'], 0.0); flat('orange', (0.86, 0.26, 0.04), [H + 'loop'], 0.5); flat('ink', ink, [f'{H}eye_{e}/{p}' for e in 'lr' for p in ('barrel', 'lens')], 0.3); flat('metal', (0.80, 0.80, 0.80), [f'{H}eye_{e}/bezel' for e in 'lr'], 0.4); flat('lamp', (1.0, 0.86, 0.66), [f'{H}eye_{e}/halo' for e in 'lr'], 0.0)
    if wear == 'bare': flat('white', None, [U + '/chest']); flat('dark', None, [U + '/waist', U + '/axle_l', U + '/axle_r', U + '/collar']); flat('copper', None, [U + '/dial_rim']); flat('orange', None, [U + '/dial'])
    if wear == 'home': A(s, U + '/jumper', mode='surface', only=''); flat('wool', (0.80, 0.785, 0.755), [U + '/jumper']); s.OverridePrim(U + '/ring').SetActive(False)
    [s.OverridePrim(p).SetActive(False) for p in [f'{H}eye_{e}/crystal' for e in 'lr'] + [U + '/neck/sleeve']]
    d = 1800.0; mid = 81.0 if who == 'big' else 35.5; away = dict(front=V(0, 0, 1), side=V(1, 0, 0), back=V(0, 0, -1))[view]; r = UsdGeom.Mesh.Define(s, '/toon/sheet'); c = away * -200 + V(0, mid, 0); u = np.cross(V(0, 1, 0), away) * 900; v = V(0, 900, 0); r.CreatePointsAttr([Gf.Vec3f(*map(float, c + u * a + v * b)) for a, b in ((-1, -1), (1, -1), (1, 1), (-1, 1))]); r.CreateFaceVertexCountsAttr([4]); r.CreateFaceVertexIndicesAttr([0, 1, 2, 3]); r.CreateSubdivisionSchemeAttr('none'); material(s, M + 'paper', 'flat', color=(1.0, 1.0, 1.0)); bind(r.GetPrim(), M + 'paper')
    p = s.GetPrimAtPath('/Render/vars/RGBA'); put(p, 'arnold:filter', 'contour_filter'); put(p, 'arnold:width', 3.4); camera(s, '/camera', V(0, mid, 0) + away * d, V(0, mid, 0), math.degrees(2 * math.atan((176.0 if who == 'big' else 80.0) / 2 / d)), size); s.GetRootLayer().Save(); return s

SHOTS = dict(portrait_8k=lambda size=(1200, 1500), AA=3, AAmax=9, **k: portrait(name='portrait_8k', fibres=20, **eight(size)), pair=pair, him=him, factory_wide=lambda size=(2400, 1350), AA=3, AAmax=6, **k: factory(size, AA, AAmax, k.pop('name', 'factory_wide'), wide=True, **k), portrait=portrait, winter=winter, factory=factory, dive=dive, drink=drink, drink_close=lambda size=(1600, 2000), AA=4, AAmax=14, **k: drink(size, AA, AAmax, 'drink_close', close=True, **k), drink_off=lambda size=(1600, 2000), AA=4, AAmax=14, **k: drink(size, AA, AAmax, 'drink_off', priorities=False, close=True, **k), eye=eye, face=face, lineup=lineup, night=night)
SHOTS.update({w: (lambda w: lambda size=(1200, 1500), AA=3, AAmax=8, **k: solo(w, size, AA, AAmax, **k))(w) for w in HOLD})
SHOTS.update({n: (lambda n, v, w, d: lambda size=(1600, 1600), AA=6, AAmax=6, **k: drawing(size, AA, AAmax, n, v, w, d, **k))(n, v, w, d) for n, v, w, d in (('draw_front', 'front', 'big', 'bare'), ('draw_side', 'side', 'big', 'bare'), ('draw_dressed', 'front', 'big', 'home'), ('draw_small', 'front', 'small', 'home'))})
SHOTS.update({f'look_{i}_{j}': (lambda i, j: lambda size=(640, 800), AA=2, AAmax=6, **k: look(i, j, size, AA, AAmax, **k))(i, j) for i in range(LOOK[0]) for j in range(LOOK[1])})
SHOTS.update({f'blink_{n}': (lambda n, l: lambda size=(640, 800), AA=2, AAmax=6, **k: look(5, 2, size, AA, AAmax, f'blink_{n}', l, **k))(n, l) for n, l in enumerate(((14.0, 14.0), (-15.0, 18.0)))})
def main(a):
    """name, or name:half for a quick look at half size"""
    for n in (a or [n for n in SHOTS if not n.startswith(('look', 'blink'))]):
        n, _, how = n.partition(':'); f = SHOTS[n]; d = dict(zip(f.__code__.co_varnames, f.__defaults__)); f(**(eight(d['size']) if how == '8k' else dict(size=(d['size'][0] // 2, d['size'][1] // 2), AA=2, AAmax=5, AA_adaptive_threshold=0.06) if how else {}))
