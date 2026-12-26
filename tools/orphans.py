"""orphans.py LAYER...: which of a layer's changes no longer land on anything? For each prim a layer changes with `over`, and each value it sets there,
says whether the scene under it still has that prim and that value. Run it whenever the layers below have been written again."""
import sys
from pxr import Usd, Sdf
def check(path):
    top = Sdf.Layer.FindOrOpen(path); below = Usd.Stage.CreateInMemory(); below.GetRootLayer().subLayerPaths = [top.ComputeAbsolutePath(p) for p in top.subLayerPaths]; lost, kept = [], 0
    def walk(spec):
        nonlocal kept
        if spec.specifier == Sdf.SpecifierOver:
            p = below.GetPrimAtPath(spec.path)
            if not p or not p.IsDefined(): lost.append(f'{spec.path}: the scene has no such object now'); return
            for a in spec.properties:
                if p.HasProperty(a.name): kept += 1
                else: lost.append(f'{spec.path}.{a.name}: it is there, but has no such value')
        for c in spec.nameChildren: walk(c)
    for c in top.rootPrims: walk(c)
    return kept, lost
if __name__ == '__main__':
    for f in sys.argv[1:]: k, l = check(f); print(f'{f}: {k} changes still land, {len(l)} do not'); [print('  ', x) for x in l]
