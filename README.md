# H5, in Arnold

![H5](pictures/portrait.jpg)

H5 is an invented household robot from 2046. Everything you see of him is made from code as [Arnold](https://arnoldrenderer.com) renders: an Arnold plug-in in C++, short USD scenes, and the Python that writes them. There are no modelled meshes, no scans and no downloaded assets.

jamportz directed. Claude wrote the code, the scenes and the page: **[Meet H5](https://claude.ai/artifact/Gkdn1ViMrVVmWmXzPWyyyR)**.

This repository has two uses:

- **Render H5**, take him apart, dress him, or change him.
- **Make something of your own the same way**, with Claude and Arnold. Start with [docs/make-your-own.md](docs/make-your-own.md). `CLAUDE.md` tells Claude how to work here, and Claude Code reads it by itself.

| | |
|---|---|
| ![Taken apart](pictures/apart.jpg) | ![Iced water](pictures/drink.jpg) |
| ![One eye](pictures/apart_eye.jpg) | ![Seven hands](pictures/hands.jpg) |
| ![Matching jumpers](pictures/pair.jpg) | ![The winter jumper, close to](pictures/dive.jpg) |

![The first 2,046](pictures/factory.jpg)

**Starting something of your own?** [arnold-sdf-kit](https://github.com/jamportz/arnold-sdf-kit) has the method behind H5 as ten small recipes, each explained line by line, and installs as a Claude skill. This repository is the large worked example.

## What you need

- **Arnold 7.5.4.3**, the version this was made with, on Linux. Others may work and haven't been tried. Without a licence Arnold renders with a watermark.
- **A C++17 compiler.** The build uses AVX2, so a processor from the last ten years or so.
- **Python 3** with `pip install -r requirements.txt`, to change scenes or develop pictures. The USD files here are already written, so rendering them needs only Arnold and the plug-in.

Arnold itself isn't included.

## Render one picture

From this folder:

    export ARNOLD_ROOT=/path/to/arnold                  # it holds bin/kick and include/
    mkdir -p built && bash plugin/build.sh $PWD/built   # about 20 seconds
    $ARNOLD_ROOT/bin/kick -i scenes/shots/portrait.usda -l built -dw -dp -set options.asset_searchpath $PWD/scenes/tex
    VIEW=agx python3 tools/develop.py portrait.exr portrait.jpg

The portrait took 3 minutes 29 seconds on 16 cores and 5 GB of memory. For a quick look, write a half-size scene first:

    cd scenes && python3 h5.py portrait:half

Endings on a shot's name: `:half` is a quick look, `:8k` is 7,680 pixels on the long side, none is the page's size.

## What is here

| Folder | What it holds |
|---|---|
| `plugin/` | About 1,500 lines of C++. Every hard part is a distance function; every stitch, muscle and hair is a curve |
| `scenes/` | Python that writes the USD, and the USD it wrote: the robot, the studio, and one file per picture |
| `first_design/` | An earlier H5. Three of the page's pictures (the glowing yarn, the dandelion, the cutaway arm) still come from it |
| `starter/` | The same method in one small C++ file and one short scene. **Read this first** |
| `farm/` | Rendering on AWS Deadline Cloud |
| `tools/` | EXR to JPEG, statistics from a log, and a check on your own edits |
| `docs/` | How it works, recipes, [making a machine look real](docs/machines.md), faults and their causes, AWS, and prompts |

## Shots

| Shot | Script | What it shows |
|---|---|---|
| `portrait` `eye` `home` `garden` `care` `work` `small` `lineup` `night` | `h5.py` | Him, his outfits, the small one |
| `drink` | `h5.py` | Six clear materials, one inside another |
| `pair` `dive` | `h5.py` | The winter jumper; `dive` goes from the whole robot to one fibre |
| `factory_wide` `him` | `h5.py` | 2,046 robots, and the one who is awake |
| `draw_front` `draw_side` `draw_dressed` `draw_small` | `h5.py` | Line drawings, with Arnold's toon shader |
| `apart` `apart_head` `apart_eye` `lenses` `hands` | `apart.py` | The exploded views |

Most need 32 GB or less. At 8K, `pair` and `factory_wide` want 64 GB. `dive` holds 1.18 billion curve segments and needs about 90 GB; its `fibres=` in `scenes/shots.py` makes a lighter one.

## Change him

His outfit and the colour of his jumper are USD variants on `/H5`:

    over "H5" ( variants = { string wear = "garden"  string colour = "moss" } ) {}

`wear` is `home`, `garden`, `care`, `work` or `bare`. `colour` is `stone`, `oat`, `clay`, `moss`, `ink` or `marigold`.

Keep your changes in a USD layer of your own, with a shot as its sublayer. The files here can then be written again without touching yours. Part names such as `/H5/upper/head/lids` don't change, so your overrides keep landing. To check that they do:

    python3 tools/orphans.py your_layer.usda

To change the design itself, edit the numbers in `scenes/h5.py` (`BIG` and `SMALL` are the two robots, `COLOURS` the wools), then run the script for the shot.

## How far this has been checked

This is a trimmed copy of the kit that made the pictures. It was built and rendered in Arnold on Linux on 26 December 2026, on 16 cores: the starter, `portrait`, `hands`, `drink`, `factory_wide` and the first design's `knit`, all at small sizes. All six rendered correctly, and the portrait matches the original kit's half-size render.

One change came after those renders. `plugin/mesh.h` could leave tiny gaps, seen as thin dark lines on smooth parts, where a grid point fell exactly on a surface. That is fixed and passes a mesh test, but H5 hasn't been rendered again in Arnold since.

Two warnings in the log are harmless:

- `USD arnold attribute imager not recognized in options`: the denoiser still runs. Its result is the layer `RGBA_dn`.
- `/crowd/others (h5_many) ... will be run serially`: true, and it makes no difference to one crowd.

The other shots use the same code but haven't been rendered again from this copy. If something fails, please open an issue with the log.

## Licence

[MIT](LICENSE) for everything in this repository. Arnold is Autodesk's and has its own licence.
