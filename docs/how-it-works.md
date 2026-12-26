# How it works

    numbers in Python  ->  short USD files  ->  Arnold loads them  ->  the plug-in makes the geometry  ->  the picture

A scene holds decisions, not triangles. "A shin 38 cm long, this wide at the knee, cells of half a millimetre" is a line of text. The plug-in turns it into geometry when the picture is rendered. That is why the scene for 2,046 robots is under half a megabyte, and why every change shows up in a text diff.

## Hard parts: distance functions, turned into meshes

A distance function takes a point and says how far it is from the surface: below zero inside, above zero outside. Shapes combine with small functions:

| To do this | Use (in `plugin/sdf.h`) |
|---|---|
| Join two solids with a fillet | `round_union(a, b, radius)` |
| Cut one from another with a softened edge | `round_sub(a, b, radius)` |
| Blend like flesh | `smin(a, b, radius)` |
| Sink a shape into a face | `sink(...)` |
| Draw a shut line between two panels | `line(...)` |
| Repeat something round a ring | `around(...)` |

This suits a language model. A screw or a vent is one line, a fillet is a number, and nothing has to be selected by eye.

`plugin/mesh.h` turns the function into quads as the scene loads:

1. It searches the box from coarse to fine, so only cells near the surface are looked at.
2. Each cell the surface crosses gets one vertex, moved onto the true surface.
3. Its normal comes from the function's own gradient, so shading stays smooth where the mesh is coarse.

`cell` sets the size of a quad in centimetres. It is an ordinary attribute in the scene: 0.05 for a portrait, twice that for a crowd.

**One rule matters most: a distance must never be overstated.** If a function returns more than the real distance, the search skips cells and the mesh has holes. Stretching space does this. Multiply the result by a number under 1, or pass a larger `lipschitz` to `mesh()`.

## Soft parts: curves

Knitting, muscles, bristles and dandelion hairs are Arnold `curves`, with a radius at each point. See "Knitting" in [recipes.md](recipes.md).

Each strand carries numbers for its shader: `tint`, one value for a whole strand, and `along`, from 0 to 1 along it. A thousand slightly different fibres then need only one material.

## The plug-in

Each kind of object is an Arnold procedural node. `plugin/h5.cpp` has them all:

| Node | Makes |
|---|---|
| `h5_part` | Any hard part, by name: `head.shell`, `eye.crystal`, `in.gear` ... |
| `h5_suit` | A knitted garment |
| `h5_wool` | A jumper knitted to a chart, with every fibre |
| `h5_muscle` | Braided muscles, tendons, cables, brushes |
| `h5_iris` `h5_dandelion` `h5_rug` | What they say |
| `h5_many` | More copies of robots that are already in the scene |

A procedural reads its parameters, makes child nodes (`polymesh` or `curves`), and hands them the material bound to it in USD. `starter/thing.cpp` does this in 60 lines.

## The scenes

`scenes/usdkit.py` is a small layer over Pixar's USD library for writing what Arnold reads. Nothing in it knows about H5, so you can take it as it is.

- `procedural()` places one of the plug-in's nodes, with its parameters as plain attributes
- `material()` makes an `openpbr_surface`, with other shaders wired in by name (`'@tint'`)
- `rect_light()`, `camera()` and `render()` do what they say

`h5.py` builds the robot from tables of numbers. `write_pose()` turns a pose of about twenty numbers into where every part goes. Shots hold a pose, a camera and what is around him.

Three USD features do real work:

- **Variants** hold his outfits and colours, so one file is five robots.
- **References** put him in a shot without copying him.
- **Layers** keep a person's changes apart from generated files. Regenerate the robot, and the changes still apply.

## Materials

Nearly all are [OpenPBR](https://academysoftwarefoundation.github.io/OpenPBR/) surfaces with a few numbers each. His white shell is a base colour, subsurface scattering and a coat. Where a colour varies, a short OSL shader is written as text inside the USD file: the smile, the lemon, the wool of each robot in the crowd.

## Light

A studio of four lamps: a large soft window, a small hard sun, a strip from behind and a wide soft top. The mix of one soft and one hard source gives the shell its long highlights and still draws edges.

Each lamp is a light group with its own layer in the EXR. The page's lamp mixer adds those layers up in the browser, with no new render.
