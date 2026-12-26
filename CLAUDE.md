# For Claude

This repository makes pictures in Arnold from code. You may be here to render or change H5, or to help someone build a subject of their own by the same method.

## Read in this order

1. `starter/thing.cpp` and `starter/make.py`: the whole method, small
2. `docs/how-it-works.md`: why it is built this way
3. `docs/recipes.md`: the section for what you are making
4. `docs/machines.md`: if it is a machine, or has to look used, heavy or physically posed
5. `docs/faults.md`: before the first render, and whenever a picture looks wrong

`plugin/` is dense. Find things by name with grep; don't read it from end to end.

## Find out first

- Is Arnold on this machine? Look for `$ARNOLD_ROOT/bin/kick`. If it isn't, ask where it is, or whether they mean to use a farm. You can still write code and scenes without it.
- How many cores and how much memory? See the sizes in `README.md` before choosing a shot.
- Never download Arnold, enter a licence, or start paid machines without the person's yes.

## How to work

1. **Make one thing appear.** Render a single part at small size before writing the second.
2. **Render, look, fix.** Open every picture and judge it as a stranger would. A clean log is not a good picture.
3. **Test small.** Half size with few samples settles shape, framing, light and colour. Final samples come once, at the end.
4. **Read the log each time.** Run `kick` with `-v 4 -logfile x.log`, then grep for `ERROR|WARNING`. A job can succeed and still be wrong.
5. **Change what is in doubt.** Render only the shots a change touches. For a small fault in a large picture, render just those pixels with `-rg`.
6. **Say what you didn't check.**

## Rules for the code

- Centimetres, y up, z to the front.
- C++ makes shapes. Python writes USD. USD holds the numbers, materials and poses. Don't put a pose or a colour in C++.
- Never edit a generated `.usda` by hand. Change the Python and write it again, or put the change in a layer of its own.
- Prim names are a contract. Values may change; names stay.
- Random numbers depend only on what they are for (`Rng(seed, which, index)`), so the same scene grows the same way on any number of threads.
- Parts that meet overlap a little. Surfaces that only touch give black lines and light leaks.
- One material to a prim. Two materials means two prims.
- Give every C++ node its own namespace, and set `parallel_init`.

## Commands

    bash plugin/build.sh $PWD/built                       # needs ARNOLD_ROOT
    cd scenes && python3 h5.py portrait:half              # write a scene; apart.py for exploded views
    $ARNOLD_ROOT/bin/kick -i scenes/shots/NAME.usda -l built -dw -dp -nstdin -v 4 -logfile NAME.log -set options.asset_searchpath $PWD/scenes/tex
    VIEW=agx python3 tools/develop.py NAME.exr NAME.jpg   # then open the JPEG and look
