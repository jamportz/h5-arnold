"""make.py -- writes thing.usda: the parts, two materials, a cove, three lamps, a camera and the render settings. python3 starter/make.py [half]"""
import os, sys
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE + '/../scenes')
from usdkit import *

half = 'half' in sys.argv; size = (600, 750) if half else (1200, 1500)
s = new(HERE + '/thing.usda', doc='The starter: two parts, each a procedural of thing.cpp.'); L = '/thing/looks/'
UsdGeom.Xform.Define(s, '/thing'); UsdGeom.Scope.Define(s, '/thing/looks')

# White plastic with light inside it, and copper
material(s, L + 'white', base_color=(0.86, 0.85, 0.83), subsurface_weight=0.6, subsurface_color=(0.93, 0.90, 0.86), subsurface_radius=0.35, subsurface_radius_scale=(1.0, 0.6, 0.4), specular_roughness=0.18, coat_weight=0.5, coat_roughness=0.05)
material(s, L + 'copper', base_color=(0.95, 0.52, 0.34), base_metalness=1.0, specular_roughness=0.22)
procedural(s, '/thing/body', 'thing_part', L + 'white', matrix((0, 5, 0)), part='body', cell=0.05)
procedural(s, '/thing/ring', 'thing_part', L + 'copper', matrix((0, 5, 0)), part='ring', cell=0.03)

# A floor that turns up into a wall
material(s, L + 'paper', base_color=(0.34, 0.37, 0.33), specular_roughness=0.6)
box(s, '/floor', (-400, -2, -120), (400, 0, 300), L + 'paper'); box(s, '/wall', (-400, 0, -124), (400, 400, -120), L + 'paper')

# A large soft window, a small hard sun, a strip from behind. Each is a light group, so each can be turned up or down after the render
aim = (0, 5, 0)
rect_light(s, '/lamps/window', (-46, 34, 40), aim, (30, 46), 9.0, kelvin(5700), 'window')
rect_light(s, '/lamps/sun', (-60, 52, 38), aim, (7, 7), 260.0, kelvin(5200), 'sun')
rect_light(s, '/lamps/strip', (44, 26, -22), aim, (8, 44), 30.0, kelvin(6600), 'strip')
camera(s, '/camera', (14, 13, 68), (0, 5.2, 0), 17.0, size, fstop=5.6)

render(s, '/camera', size, 'thing.exr', groups=('window', 'sun', 'strip'), aovs=(('N', 'N', 'normal3h'), ('albedo', 'albedo', 'color3h')), imagers=(('imager_denoiser_oidn', dict(output_suffix='_dn')),),
       AA_samples=2 if half else 3, AA_samples_max=5 if half else 9, enable_adaptive_sampling=True, AA_adaptive_threshold=0.06 if half else 0.03, GI_diffuse_depth=3, GI_specular_depth=3, abort_on_error=True)
s.GetRootLayer().Save(); print('wrote', HERE + '/thing.usda')
