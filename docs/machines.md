# Building a machine that looks real

Lessons from RYS, a robot cat made before H5 with the same tools: C++ distance functions, Arnold and Claude. He is a heavier machine than H5. He has 98 moving bodies, 140 joints, 3,409 screws and rivets and 40.7 million triangles, and he had to climb rocks without looking weightless.

RYS's own code isn't in this repository. His numbers were measured on Arnold 7.5.4, mostly on a 32-core Windows PC. Nothing on this page has been tested again with H5's code.

## What makes it read as a real object

Most important first:

1. **Crisp edges.** A radius of 0.5 to 2 mm. Fat, soft edges look like a toy.
2. **Several sizes of screw.** They tell the eye how big the thing is. Use at least three, at random angles, and only where something has to be held.
3. **Different materials side by side.** Paint, dark anodised metal, bare steel, rubber, glass.
4. **Visible assembly.** Panels that could come off, hatches, connectors, clamps.
5. **Small errors.** One panel slightly out of line, one hatch in a slightly different paint.
6. **Wear with a cause.** Bare metal where parts rub, dust on top, grime round the screws.
7. **Weight.** Pads squash under load. Keep the blur low, because shallow focus makes things look like miniatures.

H5 is new and domestic, so he takes some of this and leaves out the wear.

## Design it as engineering

- **Start with a tree of systems.** List each system, its parts, what holds every part and what moves it. Name parts by it: `locomotion/fl/foot/toe_2`.
- **Print the counts** of parts, screws and triangles after every build. Mistakes show up as numbers.
- **Work in plain grey** until the shape is right, from fixed cameras, so each version can be compared with the last one and with the references.
- **Joints:** cut both sides on circles round the joint's axis, with a constant gap of a few millimetres. Then nothing collides as it bends. Check the clearance in numbers through the whole range.
- **Limbs:** put heavy drives high up. Make each segment one casting, deepest where it bends most, and run tendons to the lower joints. That gives a muscular shape for a mechanical reason.
- **Cables:** run each between two named ports. Leave both ports straight, with some slack. If a port is missing, skip the cable and print a warning, so that none ends in mid-air.
- **Faces:** two lenses side by side read as eyes, and a visor reads as a face. That suits H5. For a machine that shouldn't look like a person, use an uneven cluster of lenses of different sizes.

## Wear, from the shape itself

Store the curvature at every vertex as you mesh. It then drives the materials:

| Where | What goes there |
|---|---|
| Sharp outside edges, broken up by noise | Paint, then primer, then bare metal as the value rises |
| Hollows | Grime |
| Surfaces that face up | Dust, made with OpenPBR's fuzz |
| Near joints | Oil: a clear coat over darkened paint |

The mesher in this repository doesn't store curvature. The distance function can give it: sample the function a small step away on each side of the vertex, along each axis, and add up how far the values differ from the middle one.

## Pose it with physics

H5's poses are tables of numbers, which is enough for standing, sitting and handing over a glass. RYS had to grip a boulder, so his came from a simulation in [MuJoCo](https://mujoco.org) (`pip install mujoco`).

1. **Use the renderer's axes,** with gravity along −y. MuJoCo expects z up unless told otherwise. RYS was built in metres; H5 is in centimetres, so convert.
2. **Give each body the mass of its real parts.** Make every joint a position servo with a torque limit.
3. **Size the motors from the result.** Take the 99th percentile of the torque each joint needs. A motor's radius grows with the cube root of it.
4. **Close hands and feet by contact.** Curl each finger until it meets the surface, then let the forces settle.
5. **Use the same ground and the same feet in both.** If the simulation has a simpler rock or a simpler foot than the render, feet hover or sink.
6. **Save one matrix per body,** and place the parts from that file.
7. **Check in numbers.** RYS weighed 544 kg and held a 48-degree slope, with his hardest-worked motor at 32% of its limit. Over a 317-frame leap, no hard part went more than 3.6 mm into the rock.

Simulate early. Real weight changes the design as well as the pose.

## Go faster

- **Keep finished meshes on disk,** named by a hash of everything that made them. RYS went from 40 seconds a frame to 11. H5 makes his again each time.
- **Save film frame by frame.** Skip frames that exist, and look for a stop file between them. Change `AA_seed` on every frame so the noise doesn't sit still.
- **Scale is rarely the limit.** 30 million separately placed stones rendered in 14 seconds, in 12.5 GB. With instances inside instances, 100 billion took about 6 seconds and under 1 GB.

## On your own PC

Heavy renders made the PC hard to use, and it crashed more than once. These rules fixed it, and they are worth giving Claude at the start:

> Use 8 threads, low priority and the CPU only, one render at a time. Ask before anything longer than ten minutes. Stop a render yourself if free memory falls below 3 GB.

On Windows, build to a new file name while a render is running, because a program in use is locked.

## Match a photograph

Match the camera first. Then render each lamp into its own light group and solve for their strengths against the photo. Tell the solver which surface is neutral, or it will tint the lamps to hide a wrong colour. If a surface seems to need more than 100% reflectance, a lamp is missing.
