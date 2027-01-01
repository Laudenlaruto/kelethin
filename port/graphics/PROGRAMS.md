# The VU1 programs of the game

What the programs of the PS2's vector unit 1 read, calculate and send, exact enough to write shaders from. Addresses of instructions count in units of 8 bytes, places in VU memory in quadwords
(16 bytes; 1024 of them, addresses wrap). To see the code: `python3 -I port/graphics/vudis.py [FROM TO] vu1` (or `floor`, `map`, `swoosh`). Names are those of `config/symbol_addrs.txt`.

**How sure.** *Run*: the program was carried out by a throwaway interpreter of the VU (written for this, with the delays of Q and of the flags) and every vertex compared with the formula given here:
equal but for the cut-off of the last bit. *Read*: only read in the listing. *Taken*: a guess, with its reason.

| Program | How sure | Compared with |
|---|---|---|
| meshes of models, 0x42 and 0x44, also as halo | run | 15 `.vif` files (up to 157 pieces each), made-up matrices, bones and lights, with and without clipping |
| meshes of the world, 0x46 and 0x48 | run | 70 polysets of one level, no light to four lights, both kinds, negative colours |
| particles, lines, both trails, floor, shadow, water, map | run | made-up data in the layout that the source gives |
| bones: load, transform, mix, attachment | run | made-up data |
| `initialize`, 0x34, 0x3C, the entries without a caller | read | |

The interpreter is not the hardware: where both it and the formula rest on the same idea of the VU, a mistake would not show. Nothing here was compared with a picture of a real PS2 yet.

## 1. Loading and starting

- `loadVU1Program` (0x31B790, sent by `initVIF`, vblankhandler.cpp:250): eight MPG blocks, instructions 0 to 0x74B, then BASE 0x100, OFFSET 0x17B, MSCAL 0 (`initialize`).
- Double buffer: TOPS is 0x100 or 0x27B and changes with every MSCAL. **T** below is what XTOP gives: the half that was filled before the MSCAL. The *other half* is the one filled next.
- Three programs are loaded over the end of the micro memory when they are needed, by `loadProgram`: floor and map to 0x79A, swoosh to 0x79E. They replace each other, never the main program.
- Only MSCAL (0x14) starts programs. There is no MSCALF (0x15) and no MSCNT (0x17) in the source, in any of the 1,649 extracted `.vif` files or in the 25 `.world` files.

### Memory that stays

| Quadword | Set by | What |
|---|---|---|
| 0 to 0xFF | bones, 0x1E, 0x1A | 64 matrices of four quadwords; other programs use the same place: particle types (0 to 0x7F), water and trail constants (0 to 5), map constants (0 to 0xE) |
| 0x3CE to 0x3E8 | floordraw.cpp:132 | floor: matrix, GIF tag, table of texture places |
| 0x3EC to 0x3F3 | map program | the eight ways to turn a tile |
| 0x3F6 | **EE, directly**, vblankhandler.cpp (0x1100FF60) | {0x8000, 0, 0, 0}: an empty GIF packet, kicked only to wait for the one before it |
| 0x3F7 | 0x04, 0x2A | world: the four lights' lower bounds W. Models: the halo's colour, four integers |
| 0x3F8 | 0x34; 0x42/0x44 with a halo | .x is read by no program; .y = 1 while a halo of a four-quadword mesh is drawn |
| 0x3FA | **EE, directly**, lightvu0.cpp | .w = camera height / 4, read by no program; .z stays 0 and is read as "no halo" |
| 0x3FB | 0x2A; .y and .z by the EE | .w: draw halos instead of the mesh, .x: their size (float) |
| 0x3FC | **EE, directly**, lightvu0.cpp, every frame | world: ambient light {n, n, n, 128} + 8388608, n = `scene.pad34` |
| 0x3FD | **EE, directly**, lightvu0.cpp, every frame | 8388608 four times: the start of every model's colour |
| 0x3FE | 0x02 | {256/len x, 256/len y, 256/len z, clip}: see `loadMatrix` |
| 0x3FF | `initialize`, bones | {0, 1/255, number of bones (integer), 8388863} |

The words written by the EE go through its window on VU1 memory (0x1100C000), not through any list. Without them all colours are wrong. (The comment in lightvu0.cpp speaks of the first vector unit; it is VU1.)

### Registers that stay from one program to the next

| Registers | Set by | Used by |
|---|---|---|
| vf1 to vf4: the view matrix, by rows | 0x02 (models), 0x16 (world), 0x14 and 0x4A (particles) | 0x0C, 0x1E, 0x46, 0x48, 0x18, **and the trails, which load none** |
| vf6, vf7 (, vf8): light directions; for particles scale, offset (, tag) | 0x10, 0x04; 0x14 | meshes; particles, lines **and the trails** |
| vf9 to vf12: light colours | 0x0E, 0x24 | meshes |
| vf5: ambient (models), r squared (world), {0, min, max, time} (particles) | 0x24; 0x04; 0x14 | the same |
| vf14, vf17: the environment map's matrix | 0x16 | 0x48 |
| vf15, vf18, vi13: the world lights' strength, lower bound, which are of the first kind | 0x04 | 0x46, 0x48 |
| vi11: clip | 0x16 | 0x46, 0x48 |
| vi5: lines instead of sprites; vi8 = -1 | 0x14, 0x4A, 0x22 | 0x18 |
| vi4 (half in use), vi9 = 0x8000, vf14 (tag), vf20.x (size) | 0x2C, 0x2E | 0x30 |

The trails are queued before the particles in the same list, and the list is last in, first out (`drawAddToList`), so they are drawn after them, with the particles' last matrix (0x4A, particledef.cpp:1966).

## 2. The entries

| Code | Name, start | Called from | What for |
|---|---|---|---|
| 0x00 | initialize 0x4C | the end of the program's own list | clears the memory, sets 0x3FF |
| 0x02 | loadMatrix 0x1F8 | model.cpp:445, 854, 910; worldobject.cpp:161 | view matrix of a model |
| 0x04 | loadLightPositions 0x23C | light.cpp:401, lightsetupforworld.cpp:60 | lights of a polyset |
| 0x06, 0x12, 0x20, 0x32 | end at once | nobody | |
| 0x08 | loadBones 0x265 | nobody | bones times a factor in front of them |
| 0x0A | mergeBones 0x269 | nobody | the same, added to the bones that are there |
| 0x0C | transformBones 0x28C | model.cpp:382, 875, 918, 988; worldobject.cpp:183 | bones times view matrix |
| 0x0E | loadLightColors 0x217 | light.cpp:399, lightsetupforworld.cpp:58 | world |
| 0x10 | loadLightDirections 0x233 | light.cpp:433, 482, 515; lightcharacter.cpp:94; model.cpp:858 | models |
| 0x14 | startParticles 0x5C | particledef.cpp:1940 | constants and 32 types |
| 0x16 | worldLoadMatrix 0x20B | worldobject.cpp:369, model.cpp:406 | view matrix of a polyset |
| 0x17, 0x18 | particleList 0x84 | particledef.cpp:1136 (0x17), 348 (0x18) | up to 30 particles. 0x17 is the empty instruction before 0x18: the same |
| 0x1A | singleMatrixAttachment 0x2B5 | model.cpp:508 | what a character holds |
| 0x1C | wait 0x2AE | nobody | an empty loop, 200 times |
| 0x1E | loadIdentityBones 0x25B | model.cpp:379, 610, 871, 915, 984; worldobject.cpp:180; animationstate.cpp:639 | model without a pose |
| 0x22 | switchToLineParticles 0x7C | particledef.cpp:1097 | |
| 0x24 | charLoadLightColors 0x21F | light.cpp:443, 492, 525; lightcharacter.cpp:102; model.cpp:866 | models |
| 0x26 | trailList 0x1A2 | particledef.cpp:1411 | trail with a width |
| 0x28 | trailStart 0x197 | particledef.cpp:1394 | constants of either trail |
| 0x2A | setSpecialSkinProcessing 0x247 | model.cpp:811, 820 | halo on, off |
| 0x2C, 0x2E | makeShadowBones 0xE4, makeIdentityShadowBones 0x10E | model.cpp:658 (44 with a pose, 46 without) | |
| 0x30 | shadowList 0x120 | the models' files, shadow part | |
| 0x34 | setSpecialWorldProcessing 0x254 | worldobject.cpp:385, model.cpp:408 | sets 0x3F8.x, which nothing reads: no effect |
| 0x36, 0x38 | startWater 0x149, drawWater 0x151 | worldinitworld.cpp:1677, 1420 | |
| 0x3A | newloadBones 0x267 | animationstate.cpp:447 | the pose |
| 0x3C | flipWorldMatrix 0x5A | worldobject.cpp:395 | row z times -1, then the polyset is sent again (levels with flag 1) |
| 0x3E, 0x40 | nothing, runs on into 0x42 | nobody | |
| 0x42 | meshSkin 0x2CE | `.vif` files (45,298 pieces) | model |
| 0x44 | refmeshSkin 0x37C | `.vif` files (12,692 pieces) | model with a reflection |
| 0x46 | worldMesh 0x514 | `.world` files (772,608 pieces), one `.vif` (dome, 59) | world |
| 0x48 | refworldMesh 0x620 | `.world` files (61,857 pieces) | world with a reflection |
| 0x4A | newParticleSystem 0x7E | particledef.cpp:1955, 1966 | another matrix |
| 0x79A, 0x79C | floor | floordraw.cpp:142; the cells' own packets, floor.cpp:36 | constants; up to 31 stains |
| 0x79A, 0x79C | map | mapdraw.cpp:325; 332 | constants; one row of tiles |
| 0x79E | swoosh | particledef.cpp:1409 | trail of pairs of points |

`loadLightColorsAndTransform` (0x22A) and `setDataPointers` (0x1EF) are in the program, but no entry leads there.

## 3. What all of them share

**Numbers for the GS are made by adding a large constant**, so that the wanted bits stand at the bottom of the float. What is sent is the float word as it is; the GS takes some of its bits:

| Added | Valid for | Bits taken | Means |
|---|---|---|---|
| 526336 (0x49008000) | result from 524288 up to 1048576 | 0 to 15 | X, Y = 16 * (v + 2048), cut off. 2048 is the middle of the drawing space |
| 524288 + n | the same | 0 to 13 | U, V = 16 * (v + n), in 1/16 texels |
| 8388608 (0x4B000000) | v from 0 to 255 | 0 to 7 | R, G, B, A = v, cut off. A v below 0 gives a wrong low byte, not 0: see the lights of 0x48 |
| 2^65 (0x60000000) | v from 0 up to 2^65 | 4 to 27 (XYZF2) | Z = v / 2^46 |

The view matrices of models and world have 2^50 in their depth column (`matMakeCharViewMatrix`: "16 * 2^46"), so Z = 16 * d with d = 1 to 4095.94 from the far plane (1800) to the near one (18): larger is nearer.
Rows are multiplied from the left: p' = x * row0 + y * row1 + z * row2 + row3; p'.w is the depth. X is in half pixels: the frame is 1280 wide.

**The perspective**: Q = 1 / p'.w (rounded to nearest), X = p'.x * Q + 526336 and so on. All other operations are cut off. Texture coordinates are sent as UV, not ST: *the textures of these programs are not
corrected for perspective*. A shader has to interpolate UV (and colours) linearly on the screen (`noperspective`, in Metal `center_no_perspective`).

**The drawing kick (ADC)**: bit 15 of the fourth word of XYZF2. With it set the vertex moves the strip on, but draws no triangle. The other bits of that word are leftovers; F would be bits 4 to 11, but no
tag here switches fog on: **there is no fog in any of the programs**.

**Clipping**: no triangle is ever cut. With the clip flag (ITOP at 0x02 or 0x16) a second pass sets ADC on every vertex for which *it or one of the two before it in the strip* has |x| > 1000, |y| > 1000
(after the division, before the offset) or z < -1000 (2^50 scale: behind zero). So a triangle with a corner outside disappears whole. Without the flag nothing is tested.

**Back faces**: no program looks for them. Both sides of everything are drawn.

## 4. Setting up models

**0x02 loadMatrix.** V4-32 x 4 at T: rows of the view matrix; ITOP: clip (0 or 1). For each column c = x, y, z: 0x3FE.c = 256 / sqrt(row0.c^2 + row1.c^2 + row2.c^2).

**0x10 loadLightDirections.** V4-32 x 3 at T: the x, the y, the z of four directions *towards* the light in camera space (the source turns z round). Each is multiplied by its 0x3FE.c.

**0x24 charLoadLightColors.** V4-16 signed x 5 at T: four colours {r, g, b, a}, then the ambient one. 128 is "full". ambient = 0x3FD + V.

**0x3A bones.** UNPACK 0x6DC18000, V4-16 signed x 193 at T: {number of bones (32 bits), -}, then three rows for each bone: x, y, z / 4096, w / 64. Row k gives coordinate k:
p'[k] = row_k.x * x + row_k.y * y + row_k.z * z + row_k.w. Stored at 4 * bone + k, the number in 0x3FF.z. A piece names a bone by its address, 4 * bone.
(0x08 and 0x0A have a V4-32 in front; its x is a factor f: 0x08 gives f * new, 0x0A gives old + f * new.)

**0x0C transformBones.** Turns every bone into a matrix by rows for (x, y, z, 1) and multiplies the view matrix into it: M(bone) = bone, then view. **0x1E**: M = view for all 64.
The loops 0x25E and 0x117 end at their address + 0xFB, compared directly behind the store that counts it. For the 64 matrices the branch must see the count from before the last four stores (*taken*: files use bone 63).

**0x1A attachment.** S-32 at T: 4 * bone. V4-32 x 3 at T + 1: rows x, y, z of the place on that bone, with the translation in w. M(0) = place, then M(bone) as it stands *in VU memory from the character drawn before*.

**0x2A halo.** S-32 x 2 at T: 1, size (float). V4-8 unsigned at T + 2: colour. Or a 0 to end it.

## 5. The meshes

### A piece, as the files have it

N vertices (3 to 41), n places in the strip (up to 83; 62 with two tags). All at T:

| Code | Place | What |
|---|---|---|
| ITOP N | | |
| STMOD 1 (world) | | every number of the next UNPACK is added to ROW (STROW {x4, y4, z4, 0}, worldobject.cpp:386) |
| V3-16 signed x N | 0 | position * 16. In the world the unit is four units of the game; its view matrix has the factor 4 |
| STMOD 0 (world), V3-8 signed x N | N | normal * 128 |
| V3-16 unsigned x (N + 2) | 2N | places {to, from, copy}, see below |
| V4-8 unsigned, models only | 3N + 2 | bones and weights |
| V4-16 unsigned x (1 + k) | behind | {k, 0, 0, 0}, then k rows {from, to, from, to} |
| V4-8 signed x N, only models with flag 0x20 | behind | normals for the halo |
| V4-32 x 1, or 2 for 0x44 and 0x48 | directly behind the rows of k | GIF tags |
| MSCAL | | |
| STCYCL 0x103 (0x104 for 0x44 and 0x48), V2-16 unsigned x n | **0x81** | UV, 10.4 |
| STCYCL 0x101 | | |

**The UV come after the MSCAL of their own piece.** The MSCAL has changed TOPS, so they go to the other half + 0x81: the very place where the program that is just running builds its packet, between its colours and positions.
On the PS2 both run at once and the UNPACK wins easily. Who runs a program to its end at the MSCAL sends the texture coordinates of an older piece. Right: take TOP and ITOP at the MSCAL, and run the program
only when the next MSCAL, FLUSH, FLUSHE, FLUSHA, DIRECT or MPG comes, or the list ends.

**The packet**: tag at P - 1, P = 0x2FC when T = 0x100, 0x181 when T = 0x27B. Vertex i of the strip:

| | 0x42, 0x46 | 0x44, 0x48 |
|---|---|---|
| quadwords | P + 3i: UV, RGBAQ, XYZF2 | P + 4i: UV, UV of the reflection, RGBAQ, XYZF2 |
| tags | {0x8000 + n, 0x30AE4000, 0x413}; 0x308E4000 = the same without blending | {0x8000 + n, 0x40AE4000, 0x41F3} and {0x8000 + n, 0x41AE4000, 0x413F} |
| PRIM | 0x15C (0x11C): triangle strip, Gouraud, texture, (blending,) UV, context 1 | 0x15C, and 0x35C: context 2 |

With two tags the packet is sent twice. **First the second tag** (reflection, context 2: TEX0_2, ALPHA_2, FRAME_2...), then 0x3F6 to wait, then the first tag (the texture itself, context 1) over it.

**Places.** The loop is a pipeline of three: row j + 2 of the places belongs to vertex j; rows 0 and 1 are fillers. `to` = 3i (0x44, 0x48: 4i + 1), bit 15 = ADC. The vertex' colour, position and reflection go to `to`;
then what stands at `from` (written before) is copied to `copy`, with the ADC bit of `copy`. The k rows at the end are two more such copies each. UV are not copied, every place has its own.
For a renderer: go through the rows once per piece and make an index list {vertex, UV, ADC} for each i; that is static data.

**Bones and weights** {a, wa, b, wb}. b = 255: the next wb vertices all have M = M(a). Else one vertex with M = (wa * M(a) + wb * M(b)) / 255; when wa + wb is not 255 the next row {c, wc, d, wd}
belongs to it, too, and adds wc / 255 * M(c) and, unless d = 255, wd / 255 * M(d). a to d are 4 * bone.

### 0x42 and 0x44: models

v = position / 16, n = normal / 128, V = view matrix.

    p  = v.x * M0 + v.y * M1 + v.z * M2 + M3
    m  = (n.x * M0 + n.y * M1 + n.z * M2).xyz            then m.c = m.c / sqrt(V0.c^2 + V1.c^2 + V2.c^2) for c = x, y, z
    Li = max(0, dot(m, direction i))                     i = 0 to 3; m is not made unit length, L is not limited at 1
    colour (r, g, b, a) = min(255, ambient + sum of colour i * Li)
    reflection (0x44):  u = 192 + 64 * m.x,  v = 192 + 64 * m.y      in texels

There is no lower limit for the colour. In the program n is normal / 32768 and the factor 256 is in the directions. The reflection uses 64 * 0x3FE.xy for the same reason.

**As a halo** (0x3FB.w set; both programs go to `squeezemeshSkin`, 0x43F): p = M applied to v + h * size, h = halo normal / 32768 (all four parts of the matrix, so w moves, too); colour = the halo's, for all vertices; one
packet, with the first tag. The place of the halo normals is `from` of the first place row, counted from T. **It is 0 in every model without flag 0x20: such a model would be pushed along its positions.** `modelDrawHalo` asks for the
flag first. The state packet around it switches texture off (PRMODECONT 0, PRMODE 0x48).

### 0x46 and 0x48: the world

**0x16 worldLoadMatrix.** V4-32 at T: four rows of the view matrix, turned by the polyset's flags or angle; with flag 0x10 two more, E and F: {ax, bx, ay, by}, {az, bz, u0, v0}
(camera's x and y axis * 6, then 192, 192; moving water adds 0.25 a frame to u0). ITOP: clip.
**0x0E.** V4-16 signed x 4 at T: colours of the lights. **0x04.** V4-32 x 6 at T, one light per column: W, x, y, z, R2, K.
In the vertices' unit (a quarter): R2 = radius^2 / 16, K = -16 * strength. The source puts lights with W < 1 first, those with W >= 1 last, unused ones between them (all 0, W = 1).

v = (position + ROW) / 16, n = normal / 128, for each light i with D = light - v:

    t  = max(0, (dot(D, D) - R2) * K)                    0 outside the radius, as K < 0
    if W < 1 and t > 0:   t = t * min(1, max(W, 255/256 * dot(n, D) / |D|))
    t  = min(1, t)                                       last, so a strong light stays at 1 on a slope
    colour (r, g, b, a) = min(255, A + sum of colour i * t)          A = {n, n, n, 128} from 0x3FC
    reflection (0x48):  u = n.x * 8 * E.x + n.y * 8 * E.z + n.z * 8 * F.x + F.z + 0.07 * p.x / p.w
                        v = n.x * 8 * E.y + n.y * 8 * E.w + n.z * 8 * F.y + F.w + 0.07 * p.y / p.w        in texels, 16 * u cut to an integer

- Normals are not turned: the lights are brought into the polyset's own space instead. The position is p = v * view, as in section 3.
- When all four R2 are 0 a shorter loop runs (0x5CA, 0x6E4): colour = A for all.
- *Negative light colours.* A sum below 0 is made 0 only in 0x46, and only (a) for all vertices when the four lights' alphas add up to less than -128 or (b) for a vertex whose successor in the piece lies within the radius of a light
  with W < 1. (b) is an accident of the pipeline. Otherwise, and always in 0x48, the byte is the low one of a float just below 8388608: very bright instead of black. A shader should limit at 0.

## 6. Particles

**0x14 startParticles** (V4-32 x 138 at T, particledef.cpp:1913 on): view matrix (4); {32, 0, 0, time}; scale S = {800, 400, 2^61, 1}; offset O = {526336, 526336, 2^65 + 2^61, 0}; two GIF tags; one unused; 32 types of 4 quadwords.
Here the matrix is one with x, y and z from -w to w on the screen: screen = p.xyz / p.w * S + O. **0x4A**: V4-32 x 4 at T, another matrix.

A type (`ParticleDesc`): {u0, v0 (integers, 1/16 texel), g, ds}, {u1, v1, -, s}, colour at birth + 8388608, change of colour per tick. For lines the first word is g again, as a float, and ds is a time.

A particle (V4-16 signed x 2, at 0x80 or 0x240, 30 of them): {x, y, z, time of birth}, {vx, vy, vz, 4 * type}. age = time - time of birth:

    c = position + velocity / 4096 * age;   c.z += g * age^2
    colour = colour at birth + change * age, limited to 0 .. 255
    p = c * matrix;   half = (s + ds * age) / p.w
    corners: screen.xy - {2 * half, half}   and   screen.xy + {2 * half, half}          (2: pixels are half as wide)

Tag {0x801E, 0x50AB4000, 0x43431}: 30 loops of RGBAQ, UV, XYZF2, UV, XYZF2; PRIM 0x156: sprite, texture, blending, UV. ADC on the second corner when the middle is outside (|x|, |y| or |z| > w). The first corner's z is a leftover;
a sprite takes the second one's. Filled up slots are all zero (type 0, the invisible one). The tag is at ITOP + 0x89.

**Lines** (after 0x22): from the place at `age` to the place at `age - ds`, both with the formula above. Colour as above, alpha 0 at the second end. Tag {0x801E, 0x4024C000, 0x4141}: RGBAQ, XYZF2, twice; PRIM 0x49: line, Gouraud, blending.
ADC on the second end when the *first* one is outside. The tag is at ITOP + 0x7F.

## 7. Trails

**0x28 trailStart** (V4-32 x 6 at 0): GIF tag; {1, 0x20000000, 0xE1, dv} = a tag for RGBAQ and one register; colour {r, g, b, a}; ALPHA_1; {524288, v0 + 524288.5, 128 / life, width}; {0, 0, -, age}.
Points: V4-16 signed, {x, y, z (all * 2), time}, up to 32, ending at 0x80 or 0x280; ITOP = the first one. Matrix, scale and offset are the particles'.

**0x26 trailList**, each point k, q = p.xyz / p.w and q' that of the point before ({0, 0} for the very first; it goes on from piece to piece):

    d = (q - q').xy;   side = width / (p.w * |d|) * {2 * d.y, -d.x}
    vertices: screen + side, screen - side
    u = 128 * (age - time) / life;   v = v0 + 0.5, then v0 + 0.5 + dv

ADC on both vertices when the point is outside or is the first.
Tag {0x8000 + points, 0x40AA4000, 0x4343}: UV, XYZF2, UV, XYZF2; PRIM 0x154: strip, texture, blending, UV, flat. The first piece sends colour and ALPHA_1 before it; each later one begins with the last two vertices of the one before.

**Swoosh** (0x79E): points in pairs A, B, both ends given, no width. u from A's time as above, v = v0 + 0.5 at A and v0 + 0.5 + dv at B; colour r, g, b as sent, **alpha = B's time word**. Tag {0x8000 + pairs, 0x50AE4000, 0x43431}: RGBAQ, UV, XYZF2,
UV, XYZF2; PRIM 0x15C. ADC on both when one of the last four points (within the piece) is outside, or for the first pair.

## 8. Shadow

**0x2C, 0x2E** (V4-32 x 5 at 0x300, model.cpp:637 on): matrix by rows, GIF tag; S-32 at 0x305: k. The bones are those of 0x3A, *before* 0x0C. Result at 0x100: bone, then matrix (0x2E: the matrix for all 64).
**0x30**: in the model's file, V4-16 signed at 0x200 and 0x300 in turn: {number, 0, 0, 0}, then up to 45 balls {x, y, z (* 16), size}; the size's low byte is also 4 * bone.

    c = {x, y, z} / 16 * M;   h = size / 16 * k;   sprite from c.xy + h to c.xy - h, z = 0

The matrix already holds the 526336. Tag {0x8000 + number, 0x41AB4000, 0x5353}: UV, XYZ2, UV, XYZ2; UV (4, 4) and (26, 26) texels; PRIM 0x356: sprite, texture, blending, UV, context 2.

## 9. Water

**0x36 startWater** (V4-32 x 5 at 0): view matrix; {0x803E, 0x20AE4000, 0x43, cell (float)}. ITOP: clip.
**0x38 drawWater**, once per row: S-16 signed x 32 at 0, 0x12C, 0x258 in turn: heights h[row][column]. Rows 0 and 1 draw nothing, so 30 strips.

    point(r, c) = {h[r][c] / 16, (c - 1) * cell, r * cell, 1} * matrix            {height, y, x}: the matrix (worldinitworld.cpp:1660) puts them in place
    u = 32 + 0.04992 / 16 * (h[r-1][c] - h[r][c]),   v = 32 + 0.04992 / 16 * (h[r][c-1] - h[r][c])          texels: the slope bends a picture of the surroundings
    strip r: for c = 1 to 31: point(r, c), point(r - 1, c)

62 vertices of UV, XYZF2; PRIM 0x15C. The colour is the one that the packet has set before (RGBAQ). Clipping as in section 3. Across, the grid begins at 0, along the rows at one cell (r = 1): so it is in the program (run).
The factor is 0.0499200001. The MSCAL of a row stands in front of the next row (tile), the last one in the 33rd tile.

## 10. Floor

**0x79A** (floordraw.cpp:132): V4-32 x 5 at 0x3CE: matrix of the world, GIF tag. V2-16 x 22 at 0x3D3: two corners in the texture for each kind (1/16 texel).
**0x79C**: V4-16 signed x 93 at 0 and 0x200 in turn, ITOP = number of stains. A stain: {r, g, b, a}, {x, y, z (world * 4), -}, {cs, sn (size * 4), place of its texture, -}.

    c = {x, y, z} / 16,   a = cs / 16,   b = sn / 16        a quarter of the game's units, as the matrix wants it
    strip: c + {a, b}  (u0, v0);   c + {-b, a}  (u1, v0);   c + {b, -a}  (u0, v1);   c + {-a, -b}  (u1, v1)

Tag {0x8000 + number, 0x90AA4000, 0x34343431, 4}: RGBAQ, then UV, XYZF2 four times; PRIM 0x154. The first two always have ADC; the last two when any of the four corners is outside the limits of section 3 (always tested).

## 11. Map

**0x79A** (mapdraw.cpp:272, V4-32 x 15 at 0): start O of the first row, across A, down B (all in GS pixels, 2048 added by the source), {9.9, 0}, {0, 9.9}, GIF tag, {width, 0, 0, 0}, eight ways to turn a tile.
**0x79C**, once per row: V2-8 unsigned x width at 0x200 and 0 in turn: tiles {kind, seen}. The first row draws nothing, and neither does the first tile of a row.

    corner (i, j) of tile (r, c), i down and j across:  position O + (c + j) * A + (r + i) * B;   colour {255, 255, 255, seen byte of tile (r - 1 + i, c - 1 + j)}
    texture: 10 * (kind & 31), 10 * (seen & 15) texels, plus 0 or 9.9 in each direction
    way = kind >> 5:  entry x of the way's row names the corner that gets (+0, +0), y (+0, +9.9), z (+9.9, +0), w (+9.9, +9.9);  0, 3, 6, 9 = corners (0,0), (1,0), (0,1), (1,1)

The alpha is the whole byte: 16 * seen + the texture's row. Tag {0x8000 + width - 1, 0xC0AE4000, 0x31531531, 0x5315}: RGBAQ, UV, XYZ2 for the corners (0,0), (1,0), (0,1), (1,1); PRIM 0x15C: strip. One strip runs along the row.

## 12. Not known

- Nothing was compared with output of a PS2 or of the game's real lists; matrices, lights and poses in the runs were made up.
- The timing between VIF and VU is taken from what must work (the UV behind the MSCAL), not measured.
- What a branch sees directly behind an integer instruction: see 0x1E. FCAND, then a branch (0xC7, 0x1BD, swoosh 0x7D4) is taken to see the new value: otherwise the clip test would be one vertex late.
- What `scene.pad34` and the third word of trailStart's last quadword ((tail & 1) + 1) were meant for. No program reads the latter.
- The last bit: formulas here are written for reading. For the same last bit, keep the order of the additions in the listing.
