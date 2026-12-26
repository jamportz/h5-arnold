"""usdkit.py -- a few helpers over pxr for writing scenes that Arnold reads as they are: its procedurals, its shaders, its lights' extras and
its render settings, all as plain USD. Nothing here knows about H5."""
from pxr import Usd, UsdGeom, UsdShade, UsdLux, UsdRender, Sdf, Gf, Vt
import numpy as np, json, os
SHOTS_ = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'shots')

def new(path, up='Y', cm=1.0, doc=None):
    s = Usd.Stage.CreateNew(path); UsdGeom.SetStageUpAxis(s, up); UsdGeom.SetStageMetersPerUnit(s, 0.01 * cm)
    if doc: s.GetRootLayer().documentation = doc
    return s

T = {bool: Sdf.ValueTypeNames.Bool, int: Sdf.ValueTypeNames.Int, float: Sdf.ValueTypeNames.Float, str: Sdf.ValueTypeNames.String}
def kind(v, colour=False):
    """The USD type for a Python value, and the value as USD wants it."""
    N = Sdf.ValueTypeNames
    if isinstance(v, (bool, int, float, str)): return T[type(v)], v
    if isinstance(v, np.ndarray): v = v.tolist()
    if isinstance(v, (tuple, list)):
        if len(v) and isinstance(v[0], (tuple, list, np.ndarray)): return N.Vector3fArray, Vt.Vec3fArray([Gf.Vec3f(*map(float, p)) for p in v])
        if isinstance(v, tuple) and len(v) == 3: return (N.Color3f if colour else N.Vector3f), Gf.Vec3f(*map(float, v))
        if len(v) and all(isinstance(x, str) for x in v): return N.StringArray, Vt.StringArray(v)
        if len(v) and all(isinstance(x, int) and not isinstance(x, bool) for x in v): return N.IntArray, Vt.IntArray(v)
        return N.FloatArray, Vt.FloatArray([float(x) for x in v])
    raise TypeError(type(v))

def put(prim, name, v, colour=False):
    t, x = kind(v, colour); prim.CreateAttribute(name, t, custom=False).Set(x)

def matrix(o=(0, 0, 0), x=(1, 0, 0), y=(0, 1, 0), z=(0, 0, 1), s=1.0):
    m = np.eye(4); m[0, :3] = np.array(x) * s; m[1, :3] = np.array(y) * s; m[2, :3] = np.array(z) * s; m[3, :3] = o; return Gf.Matrix4d(m.tolist())

def place(prim, m):
    if m is None: return
    x = UsdGeom.Xformable(prim); x.ClearXformOpOrder(); x.AddTransformOp().Set(m if isinstance(m, Gf.Matrix4d) else Gf.Matrix4d(np.asarray(m).tolist()))

def bind(prim, material):
    if material: UsdShade.MaterialBindingAPI.Apply(prim).Bind(UsdShade.Material(prim.GetStage().GetPrimAtPath(material)))

def procedural(stage, path, node, material=None, m=None, **params):
    """An Arnold procedural of our plug-in, with its parameters as ordinary attributes."""
    p = stage.DefinePrim(path, 'ArnoldProceduralCustom'); p.CreateAttribute('arnold:node_entry', Sdf.ValueTypeNames.String, custom=False, variability=Sdf.VariabilityUniform).Set(node)
    for k, v in params.items(): put(p, 'arnold:' + k, v)
    place(p, m); bind(p, material); return p

def same_but(stage, path, base, material=None, **params):
    """The same procedural as the prim at `base`, whatever changes there later, with a few parameters and the material its own (an inherits arc)."""
    p = stage.DefinePrim(path, 'ArnoldProceduralCustom'); p.GetInherits().AddInherit(base)
    for k, v in params.items(): put(p, 'arnold:' + k, v)
    bind(p, material); return p

class Ref(str):
    """A connection to another shader's output, by its path."""
FLOATS = ('weight', 'roughness', 'luminance', 'opacity', 'thickness', 'along', 'tint', 'density', 'metalness', 'open', 'edge', 'enamel', 'ior')

def shader(stage, path, node, **params):
    """An Arnold shader. A value that is a Ref is a connection."""
    s = UsdShade.Shader.Define(stage, path); s.CreateIdAttr('arnold:' + node)
    for k, v in params.items():
        if node == 'osl' and k != 'code': k = 'param_' + k          # what Arnold calls an OSL shader's own parameters
        if isinstance(v, Ref):
            src = UsdShade.Shader(stage.GetPrimAtPath(str(v))); s.CreateInput(k, Sdf.ValueTypeNames.Float if k.endswith(FLOATS) else Sdf.ValueTypeNames.Color3f).ConnectToSource(src.ConnectableAPI(), 'out')
        else:
            t, x = kind(v, True); s.CreateInput(k, t).Set(x)
    s.CreateOutput('out', Sdf.ValueTypeNames.Token); return s

def material(stage, path, node='openpbr_surface', nodes=None, **params):
    """A material of one Arnold surface; `nodes` are the shaders it is fed by: name -> (node, params)."""
    mat = UsdShade.Material.Define(stage, path)
    for n, (kind_, q) in (nodes or {}).items(): shader(stage, f'{path}/{n}', kind_, **{k: (Ref(f'{path}/{v[1:]}') if isinstance(v, str) and v.startswith('@') else v) for k, v in q.items()})
    s = shader(stage, path + '/surface', node, **{k: (Ref(f'{path}/{v[1:]}') if isinstance(v, str) and v.startswith('@') else v) for k, v in params.items()})
    mat.CreateOutput('arnold:surface', Sdf.ValueTypeNames.Token).ConnectToSource(s.ConnectableAPI(), 'out'); return mat

def atmosphere(stage, path, node, **params):
    """A shader on the whole of the air, set in the render settings."""
    g = stage.DefinePrim(path, 'ArnoldNodeGraph'); a = shader(stage, path + '/air', node, **params); g.CreateAttribute('outputs:atmosphere', Sdf.ValueTypeNames.Token).AddConnection(a.GetPath().AppendProperty('outputs:out')); stage.GetPrimAtPath('/Render/settings').CreateAttribute('arnold:global:atmosphere', Sdf.ValueTypeNames.String).Set(path)

def box(stage, path, lo, hi, material=None):
    m = UsdGeom.Mesh.Define(stage, path); a, b = lo, hi; m.CreatePointsAttr([Gf.Vec3f(x, y, z) for x in (a[0], b[0]) for y in (a[1], b[1]) for z in (a[2], b[2])]); m.CreateFaceVertexCountsAttr([4] * 6); m.CreateFaceVertexIndicesAttr([0, 1, 3, 2, 4, 6, 7, 5, 0, 4, 5, 1, 2, 3, 7, 6, 0, 2, 6, 4, 1, 5, 7, 3]); m.CreateSubdivisionSchemeAttr('none'); bind(m.GetPrim(), material); return m

def kelvin(t):
    """The colour of light at a temperature, linear Rec.709, its brightest channel 1 (as the first pictures' lamps had it)."""
    from pxr import UsdLux
    c = UsdLux.BlackbodyTemperatureAsRgb(t); c = np.array([c[0], c[1], c[2]]); return tuple(float(x) for x in c / c.max())

def look_at(o, t, up=(0, 1, 0)):
    """Axes of something at o whose -z looks at t (cameras and lights)."""
    o, t, up = map(lambda a: np.array(a, float), (o, t, up)); z = o - t; z /= np.linalg.norm(z); x = np.cross(up, z); n = np.linalg.norm(x); x = x / n if n > 1e-6 else np.array([1., 0, 0]); return matrix(o, x, np.cross(z, x), z)

def rect_light(stage, path, at, aim, size, radiance, colour=(1, 1, 1), group=None, **arnold):
    l = UsdLux.RectLight.Define(stage, path); l.CreateWidthAttr(size[0]); l.CreateHeightAttr(size[1]); l.CreateIntensityAttr(float(radiance)); l.CreateColorAttr(Gf.Vec3f(*colour)); place(l.GetPrim(), look_at(at, aim))
    if group: put(l.GetPrim(), 'primvars:arnold:aov', group)
    for k, v in arnold.items(): put(l.GetPrim(), 'primvars:arnold:' + k, v)
    return l

def camera(stage, path, at, aim, fov, size, fstop=0.0, focus=None, up=(0, 1, 0), window=None, **arnold):
    """fov: across the picture's shorter side, in degrees. The lens is on a sensor 24 mm along that side; fstop 0 is a pinhole.
    window: only a part of that picture, (across, up, scale): where its middle is (-1 to 1) and how large it is to the whole."""
    c = UsdGeom.Camera.Define(stage, path); W, H = size; f = 12.0 / np.tan(np.radians(fov) / 2); short = 24.0; hw, vh = (short * W / H, short) if W > H else (short, short * H / W)
    c.CreateFocalLengthAttr(float(f)); c.CreateHorizontalApertureAttr(float(hw)); c.CreateVerticalApertureAttr(float(vh)); c.CreateFStopAttr(float(fstop)); c.CreateClippingRangeAttr(Gf.Vec2f(0.1, 100000))
    c.CreateFocusDistanceAttr(float(focus if focus is not None else np.linalg.norm(np.array(at, float) - np.array(aim, float)))); place(c.GetPrim(), look_at(at, aim, up))
    if window: a, b, k = window; c.GetHorizontalApertureAttr().Set(float(hw * k)); c.GetVerticalApertureAttr().Set(float(vh * k)); c.CreateHorizontalApertureOffsetAttr(float(a * hw / 2)); c.CreateVerticalApertureOffsetAttr(float(b * vh / 2))
    for k, v in arnold.items(): put(c.GetPrim(), 'primvars:arnold:' + k, v)
    return c

def also(stage, n, camera_path, out):
    """One more picture from the same load of the scene: a render product with a camera of its own."""
    a = UsdRender.Product(stage.GetPrimAtPath('/Render/product')); p = UsdRender.Product.Define(stage, f'/Render/product_{n}'); p.CreateProductNameAttr(out); p.CreateProductTypeAttr('arnold'); p.CreateCameraRel().SetTargets([camera_path]); p.CreateOrderedVarsRel().SetTargets(a.GetOrderedVarsRel().GetTargets()); r = UsdRender.Settings(stage.GetPrimAtPath('/Render/settings')).GetProductsRel(); r.SetTargets(r.GetTargets() + [p.GetPath()]); return p

def eight(size):
    """The same picture with 7,680 pixels along its longer side. There are ten times as many of them or more, so each needs fewer samples."""
    k = 7680 / max(size); return dict(size=(round(size[0] * k), round(size[1] * k)), AA=2, AAmax=5, AA_adaptive_threshold=0.05, groups=(), aovs=())

def pinned(s, name, pins):
    """Writes where each named place comes in the picture (0 to 1, from the top left) and how wide a view of it wants to be, beside the shot."""
    c = UsdGeom.Camera(s.GetPrimAtPath('/camera')); m = np.array(c.GetPrim().GetAttribute('xformOp:transform').Get()); f, w, h = c.GetFocalLengthAttr().Get(), c.GetHorizontalApertureAttr().Get(), c.GetVerticalApertureAttr().Get(); out = {}
    for n, (p, wide) in pins.items(): q = np.array(p, float) - m[3, :3]; x, y, z = q @ m[0, :3], q @ m[1, :3], -(q @ m[2, :3]); out[n] = [round(0.5 + x / z * f / w, 4), round(0.5 - y / z * f / h, 4), round(wide / z * f / w, 4)]
    json.dump(out, open(f'{SHOTS_}/{name}.pins.json', 'w'), indent=0)

def closer(x, y, w, most=7.0):
    """The part of a picture to show for a place in it: how many times nearer, and its left and top edges, kept inside the picture."""
    k = max(1.2, min(most, 0.96 / w)); return k, max(0.0, min(1 - 1 / k, x - 0.5 / k)), max(0.0, min(1 - 1 / k, y - 0.5 / k))

def near(make, name, size, most=7.0, only=None, **k):
    """Every named place of a shot once more, close to, from one load of it: the same camera and lens, with only a part of the picture let in. Run with farm/views.sh."""
    make(); pins = json.load(open(f'{SHOTS_}/{name}.pins.json')); s = make(size=size, name=name + '_near', **k); os.remove(f'{SHOTS_}/{name}_near.pins.json'); layer = s.GetRootLayer(); c = UsdGeom.Camera(s.GetPrimAtPath('/camera')); W, H = c.GetHorizontalApertureAttr().Get(), c.GetVerticalApertureAttr().Get(); names = [n for n in pins if not only or n in only]
    for i, n in list(enumerate(names))[::-1]:      # the first is the camera itself, so it is changed last
        z, left, top = closer(*pins[n], most); path = f'/camera_{n}' if i else '/camera'
        if i: Sdf.CopySpec(layer, '/camera', layer, path); also(s, n, path, f'{name}_near_{n}.exr')
        q = UsdGeom.Camera(s.GetPrimAtPath(path)); q.GetHorizontalApertureAttr().Set(float(W / z)); q.GetVerticalApertureAttr().Set(float(H / z)); q.CreateHorizontalApertureOffsetAttr(float((left + 0.5 / z - 0.5) * W)); q.CreateVerticalApertureOffsetAttr(float((0.5 - top - 0.5 / z) * H))
    layer.Save(); return names

def render(stage, camera_path, size, out, groups=(), aovs=(), imagers=(), **options):
    """Render settings: one exr with the beauty, a layer for each light group and the extra layers named in aovs (name, source, type)."""
    rs = UsdRender.Settings.Define(stage, '/Render/settings'); stage.SetMetadata('renderSettingsPrimPath', '/Render/settings'); rs.CreateResolutionAttr(Gf.Vec2i(*size)); rs.CreateCameraRel().SetTargets([camera_path])
    pr = UsdRender.Product.Define(stage, '/Render/product'); pr.CreateProductNameAttr(out); pr.CreateProductTypeAttr('arnold'); rs.CreateProductsRel().SetTargets([pr.GetPath()]); V = []
    def var(name, src, typ, filt=None):
        v = UsdRender.Var.Define(stage, '/Render/vars/' + name.replace('.', '_')); v.CreateSourceNameAttr(src); v.CreateDataTypeAttr(typ); v.CreateSourceTypeAttr('raw'); put(v.GetPrim(), 'driver:parameters:aov:name', name); put(v.GetPrim(), 'arnold:filter', filt or 'gaussian_filter'); V.append(v.GetPath())
        if not filt: put(v.GetPrim(), 'arnold:width', 2.0)
    var('RGBA', 'RGBA', 'color4h')
    for g in groups: var('RGBA_' + g, 'RGBA_' + g, 'color4h')
    for a in aovs: var(*a)
    pr.CreateOrderedVarsRel().SetTargets(V)
    for k, v in options.items(): put(rs.GetPrim(), 'arnold:global:' + k, v)
    if imagers:
        g = stage.DefinePrim('/Render/imagers', 'ArnoldNodeGraph'); last = None
        for n, q in imagers:
            s = shader(stage, '/Render/imagers/' + n, n, **q)
            if last is not None: s.CreateInput('input', Sdf.ValueTypeNames.Token).ConnectToSource(last.ConnectableAPI(), 'out')
            last = s
        g.CreateAttribute('outputs:input', Sdf.ValueTypeNames.Token).AddConnection(last.GetPath().AppendProperty('outputs:out')); rs.GetPrim().CreateAttribute('arnold:global:imager', Sdf.ValueTypeNames.String).Set('/Render/imagers')
    return rs
