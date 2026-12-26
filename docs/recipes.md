# Recipes

Each says what it does, where the code is, and what to copy.

## Glass inside glass

*`drink` in `scenes/shots.py`, `plugin/drink.h`; `lenses` in `scenes/apart.py`*

| With priorities | Without |
|---|---|
| ![](../pictures/priority_on.jpg) | ![](../pictures/priority_off.jpg) |

The same scene twice. (The lemon differs only because its colour was corrected in between.)

Model every clear thing as a whole, closed shape. Let each one overlap whatever it touches by a fraction of a millimetre. Then number them: where two overlap, the higher `dielectric_priority` is the one really there.

| Material | `specular_ior` | `dielectric_priority` |
|---|---|---|
| Glass | 1.52 | 6 |
| Straw | 1.47 | 5 |
| Air bubbles | 1.0 | 4 |
| Ice | 1.31 | 3 |
| Drops outside | 1.333 | 2 |
| Water | 1.333 | 1 |

Air is a material too: bubbles in ice are shapes with an index of 1. Raise `GI_transmission_depth` (32 here) or the middle goes black.

## Knitting

*`plugin/knit.h`, `plugin/wool.h`; `h5_wool` in `plugin/h5.cpp`*

1. **Lay out a surface.** The body and sleeves are tubes: rings of points with a known length round.
2. **Knit it.** Rows of loops run round as one spiral. Each loop hangs from the one below.
3. **Follow a chart.** `"h16-2r6-2d14..."` is a letter and a number of stitches: `h` honeycomb, `r` rope, `d` diamonds, `p` plait, `m` moss. Where a rope crosses, its stitches cross.
4. **Spin the yarn.** Three plies twist one way. Hundreds of fibres in each twist the other way.
5. **Make it wool.** Every fibre has two ends of its own, some crimp, its own shade, and now and then it strays.

The winter jumper has 90,480 stitches, 995 metres of yarn and 15 million fibres. For anything seen from farther off, use fewer, thicker fibres: `fibres` and `fibre` are parameters.

This places stitches by rule. It doesn't simulate cloth, so a garment won't drape or fold by itself.

## Exploded views

*`scenes/apart.py`, `plugin/inside.h`*

- Pull things apart **along the line they assemble on**. A joint comes out like beads on a string, in order.
- Leave one side whole and open the other, so the eye can compare.
- Repeat one joint everywhere. The same collar, lugs and ring of gold at every size make him look designed.
- Give each part one small true detail: teeth that mesh, windings, a serial number.
- `pinned()` writes where each named part lands in the picture, as JSON. The page's labels and close-ups are placed from that file.

## Many pictures from one load

*`also()` and `near()` in `scenes/usdkit.py`, `plugin/views.cpp`, `farm/views.sh`*

When geometry takes minutes to make, load it once and render many cameras. `apart_near` makes a close-up of every labelled part this way. `dive` goes from the whole robot to one fibre using a single camera position: each step only lets in a smaller window of the same view.

`kick` sent every such picture through the first camera, so `views.cpp` is a small program that assigns them.

## Thousands

*`factory` in `scenes/shots.py`, `h5_many` in `plugin/h5.cpp`*

Eight robots are really there, each asleep in his own way. The rest are Arnold `ginstance` nodes of those eight, slightly moved and turned: 134,442 instances, 11.8 billion triangles, 21 GB at 8K.

Two thousand identical jumpers would show. The wool's shader works out which place on the floor it is standing in and picks a colour from that, so instances share geometry but not colour.

## Line drawings

*`drawing` in `scenes/shots.py`*

The same robot with Arnold's `toon` shader and a flat camera. The drawing can't disagree with the render, because it is the same model.

## Light you can change afterwards

Give each lamp a light group (`group=` in `rect_light`) and list the groups in `render()`. Multiply and add the layers in linear light, before the view transform.

## 8K

*`eight()` in `scenes/usdkit.py`*

8K has between ten and 26 times the pixels of the page's size, so each needs far fewer samples: `AA_samples` 2, up to 5, with a threshold of 0.05. Then look at it at full size. Expect to find faults no smaller picture showed, and repair them with a render region.
