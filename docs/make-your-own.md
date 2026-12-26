# Make your own, with Claude

You need Arnold on a machine Claude can run commands on. Claude Code in a clone of this repository is the simplest arrangement. It works best when Claude can render, look at the result and try again without you.

## 1. Check that it runs

> Read CLAUDE.md. Check that Arnold is installed, build the starter, and render it at half size. Show me the picture, and tell me anything that failed.

By hand, that is:

    export ARNOLD_ROOT=/path/to/arnold
    bash starter/build.sh
    python3 starter/make.py half
    $ARNOLD_ROOT/bin/kick -i starter/thing.usda -l starter/built -dw -dp
    VIEW=agx python3 tools/develop.py thing.exr thing.jpg

It should look like this, after about half a minute on 16 cores:

![The starter](../pictures/starter.jpg)

## 2. Give it a brief

Say what the thing is for and how it should feel, not how to model it. These prompts are written for you to adapt; they aren't the ones H5 was made with.

> Using the method in starter/ and docs/, design a [desk lamp from 2040 that follows you as you read]. It should look like a real product: white plastic, one warm metal, soft shapes, shut lines where panels would meet. Write a new plug-in and scenes in a folder of its own. Start with the overall form in one material and show me three quick renders from different angles before adding any detail.

Pictures of real objects you like help more than adjectives.

## 3. Work in rounds

> Good shape, but the head is too heavy and it looks like a toy. Make it calmer and more grown-up. Keep the hinge.

> Now the details a real one would have: seams, screws, a cable, a maker's mark. Look at it close to and fix what doesn't hold up.

> Light it like a product photograph: one large soft source, one small hard one, and an edge from behind. Half size. Give me two versions to choose from.

React to pictures, and say what you want kept as well as what you want changed.

Questions work as well as orders. This one, asked about an earlier robot, produced the checklist in [machines.md](machines.md):

> What sells a robot as a real object and not a CG toy? Write the list, then fix this one against it.

Say why something looks wrong, too. "The waist is too weak to carry that chest" gets a better fix than "make it cooler".

## 4. Show it off

> Take it apart. Every piece separates along the line it assembles on. Leave one side whole. Invent plausible insides, and label the parts.

> Make a garment for it, knitted with real stitches, from plugin/wool.h.

> Put 500 of them in a warehouse at dawn, with one switched on. See "Thousands" in docs/recipes.md.

> Put a full glass of water beside it, with ice. See "Glass inside glass".

## 5. Finish

> Before the final render, go through every picture at full size and list the faults you find. Fix them, then render finals. Tell me how long each will take first.

## What to expect

- H5's first round took 2 hours 42 minutes from the brief to the last picture. That included two designs that were set aside. The second round took 4 hours 20 minutes.
- More than 340 pictures were rendered for the 23 finished ones. Most were small tests.
- On AWS, all of it cost $27.53 for machines and Arnold licences. Claude's own cost isn't in that.
- Claude is good at mechanism, repetition and materials. It needs your eye for character, proportion and when to stop.
