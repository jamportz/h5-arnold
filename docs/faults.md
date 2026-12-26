# Faults and their causes

These happened while H5 was made, except the last table, which comes from an earlier robot.

## The picture

| What you see | Cause | What to do |
|---|---|---|
| A material renders plain white | An OSL shader didn't compile. Arnold logs an error and carries on | Set `abort_on_error`, and read the log. `u` and `v` are already names in OSL |
| An OSL shader ignores its settings | In USD, an OSL shader's own parameters need the prefix `param_` | `shader()` in `usdkit.py` adds it |
| An OSL blend is the same everywhere | `smoothstep` with its two edges the wrong way round | Put the lower edge first |
| Glass has a yellow-green cast | `transmission_dispersion` together with sample clamps | Leave dispersion off, or raise both clamps very high |
| Holes in a mesh | A distance function that overstates | See the rule in [how-it-works.md](how-it-works.md) |
| Dark lines or silver splinters where clear things meet | Surfaces that only touch, or no priorities | Overlap them and set `dielectric_priority` |
| NaN in curves | A power of a very small negative number | Clamp to zero first |
| Limbs show through sleeves | A mesh inside a garment that bends | Make the hidden part slimmer. Check at full size |
| Grainy picture, but the job succeeded | The denoiser ran out of memory at the very end | Look for `out of memory` in the log. Use a larger machine, or denoise the finished picture on its own |

## Arnold and USD

| What happens | What to do |
|---|---|
| A crowd made as a USD PointInstancer of these procedurals crashed 7.5.4.3 as shading began | Make `ginstance` nodes from a procedural of your own, as `h5_many` does |
| Every render product comes out through the first camera | Use `plugin/views.cpp` |
| A shader named by path in a procedural's parameter comes out unset, with no warning | Only bound materials are made. Give each material its own prim, and use USD `inherits` for what they share |
| Procedurals load one at a time | Set the `parallel_init` metadata |
| Several nodes in one file don't compile | Arnold's macros define the same names each time. Put each node in a namespace |
| Other programs show nothing | The shapes exist only once the plug-in has run. `kick -bakegeo -resave` writes plain geometry, and it is large: 277 MB for one small portrait |

## The work

| What went wrong | What helped |
|---|---|
| Hours could go on final renders of the wrong design | Final samples only after half-size tests are approved. Four rounds of tests took about 20 minutes |
| A change of brief meant starting again | Numbers in tables. The third design took 31 minutes from the new brief to final renders |
| Small print unreadable, thumbs through a blanket | Zoom in on every picture before calling it done |
| One bad patch in a picture that took an hour | `-rg x0 y0 x1 y1` renders only those pixels, to be set into the first render |

## From RYS, an earlier robot

He was built straight through Arnold's C++ API, without USD. These haven't been met with H5. See [machines.md](machines.md) for the rest of what he taught.

| What happens | What to do |
|---|---|
| Speckles are left after denoising | A wide pixel filter spreads each noisy sample over its neighbours. Use `box_filter` at width 1, and give the denoiser albedo and normal layers. H5 kept the usual Gaussian and Arnold's own denoiser without trouble, so change this only if you see speckles |
| Instances of a hidden shape are hidden too | With the `instancer` node, set `instance_visibility` to 255 for every instance |
| An `instancer` ignores the shape's own matrix | Put the whole transform in `instance_matrix` |
| `noise`, `curvature`, `add` and `subtract` won't link to a float | They output colours. Put `rgb_to_float` between |
| `min_pixel_width` does nothing | It works only on ribbon curves. Give thick curves a radius you can see |
| `implicit` refuses subsurface scattering | Mesh the shape instead |
| Tile seams in a `.tx` texture made by another tool | Load the original image |
| Textures on an imported glTF are upside down | Flip v |
| Fog can't be seen | It is as bright as what is behind it. Darken the background, or light the fog from the side |
| A glowing part doesn't light the fog | Put a small real lamp beside it |
| `windows.h` breaks the build | Include it after `ai.h`, and don't name anything `near`, `far`, `small` or `RGB` |
| Unsure of a node or a parameter | `kick -nodes` and `kick -info openpbr_surface` list them. Never guess a name |
