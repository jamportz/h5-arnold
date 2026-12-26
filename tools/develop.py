"""develop.py -- an Arnold exr to a picture, through AgX "punchy" (the view transform is Troy Sobotka's, this fit to it Benjamin Wrensch's).
python3 tools/develop.py IN.exr OUT.jpg [stops] [layer]. Nothing is painted, sharpened or retouched."""
import os, sys, numpy as np, OpenEXR, cv2
IN = np.array([0.842479062253094, 0.0423282422610123, 0.0423756549057051, 0.0784335999999992, 0.878468636469772, 0.0784336, 0.0792237451477643, 0.0791661274605434, 0.879142973793104]).reshape(3, 3)
OUT = np.array([1.19687900512017, -0.0528968517574562, -0.0529716355144438, -0.0980208811401368, 1.15190312990417, -0.0980434501171241, -0.0990297440797205, -0.0989611768448433, 1.15107367264116]).reshape(3, 3)
LO, HI = -12.47393, 4.026069
def agx(c, punchy=1.0):
    e = (np.clip(np.log2(np.maximum(c @ IN, 1e-10)), LO, HI) - LO) / (HI - LO); x2 = e * e; x4 = x2 * x2
    s = 15.5 * x4 * x2 - 40.14 * x4 * e + 31.96 * x4 - 6.868 * x2 * e + 0.4298 * x2 + 0.1191 * e - 0.00232
    if punchy: l = (s @ [0.2126, 0.7152, 0.0722])[..., None]; s = l + (1 + 0.4 * punchy) * (np.maximum(s, 0) ** (1 + 0.35 * punchy) - l)
    return np.clip(s @ OUT, 0, 1)                      # (display-encoded already: the picture is written as it is)
_P = None
def aces(c):
    """The industry's own: ACES 2.0, SDR, by OpenColorIO's built-in config, from linear Rec.709."""
    global _P; import PyOpenColorIO as ocio
    if _P is None: cfg = ocio.Config.CreateFromBuiltinConfig('cg-config-v4.0.0_aces-v2.0_ocio-v2.5'); _P = cfg.getProcessor(ocio.DisplayViewTransform('Linear Rec.709 (sRGB)', 'sRGB - Display', 'ACES 2.0 - SDR 100 nits (Rec.709)')).getOptimizedCPUProcessor(ocio.OPTIMIZATION_LOSSLESS)
    c = np.ascontiguousarray(c, np.float32).copy(); _P.applyRGB(c); return np.clip(c, 0, 1)
def layers(f):
    ch = OpenEXR.File(f).channels(); return {k: np.asarray(v.pixels) for k, v in ch.items()}
def pick(L, name='RGBA_dn'):
    for n in (name, name.replace('_dn', ''), 'RGBA', 'RGB'):
        if n in L: return L[n][..., :3].astype(np.float32)
        if n + '.R' in L: return np.dstack([L[f'{n}.{c}'] for c in 'RGB']).astype(np.float32)
    raise SystemExit(f'no layer {name}: {sorted(L)}')
def save(img, f, q=93): cv2.imwrite(f, (np.clip(img, 0, 1)[..., ::-1] * 255 + 0.5).astype(np.uint8), [cv2.IMWRITE_JPEG_QUALITY, q])
if __name__ == '__main__':
    L = layers(sys.argv[1]); print({k: v.shape for k, v in L.items()}); c = pick(L, sys.argv[4] if len(sys.argv) > 4 else 'RGBA_dn'); ev = float(sys.argv[3]) if len(sys.argv) > 3 else 0.0; print('mean', c.mean(axis=(0, 1)).round(3), 'max', c.max().round(2)); save((agx if os.environ.get('VIEW') == 'agx' else aces)(c * 2 ** ev), sys.argv[2])
