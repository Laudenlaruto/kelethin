# How the game draws one frame

Read from the source (`src/main`, file:line) and from the VU1 programs in the executable. Three marks say how sure something is:

- nothing: it stands in the source or in the program.
- **(seen)**: also checked in real lists: the original in `port/ee`, 40 frames of goblin1, all 163 records walked tag by tag.
- **(inferred)**: concluded, not checked.

Addresses in the graphics memory: a *block* is 256 bytes (TBP, CBP, DBP), a *page* 8192 bytes (FBP, ZBP). `T+n` is a VU1 address in quadwords relative to TOPS. "Quadword" = 16 bytes.
VU1 addresses are those of the instruction pair, as in `MSCAL`; the names of the programs come from `config/symbol_addrs.txt`.

## 1. The shape of a frame

The game is always one frame ahead of the graphics chip: while it builds the lists of frame N, the chip draws the lists of frame N-1. In the main loop (`gameloop.cpp:335-391`):

| Step | What it does |
|---|---|
| `engineFrameStart(color, false)` (vblankhandler.cpp:865) | sends what the *previous* frame's lists need, starts drawing them, then opens this frame's lists |
| `coreGameStep(steps, 0)` (startnewworld.cpp:172) | the game's step: `engineRunTasks(1, -1)`, every task that does not draw. The camera (priority 11) and the scene's light (12) are among them |
| `engineRunTasks(0, 1)` (gameloop.cpp:348) | all tasks with flag 1, by priority: these build the lists |
| `animFrame`, `cdProcess`, `texProcessLoad(-1)`, `item::picProcess`, `texProcessDecompress` (:369-373) | loading of texture pages and unpacking for later frames |
| `engineFrameEnd(false)` (vblankhandler.cpp:912) | waits until the chip is done with frame N-1, copies its picture to a display buffer, counts `drawFrameNm` |

`engineFrameStart`, in this order (the order matters):

1. `lightVU0StoppedProcessing` (lightvu0.cpp:7) writes three things straight into **VU1's** memory (section 6). They belong to the lists that are about to be drawn, built with the same camera.
2. `frameStartPacket(color, noSlide, draw.field)` (vblankhandler.cpp:437) resets the drawing registers and clears the picture; sent to the GIF directly (channel 2) and waited for.
3. `drawStart` (drawaddtolist.cpp:503): `writeBuffer ^= 1`, eight empty lists, then `reloadDMA(-1)`, which flips `readBuffer` and draws the lists that were just completed.
4. `gstart = glistp = packetBuffer + (drawFrameNm & 1) * 0x445C0` (:880): the packets of this frame. `GLISTSIZE` = 0x88B8 = 35,000 doublewords = the same 0x445C0 bytes.
   Everybody who builds packets checks `GLISTSIZE - (glistp - gstart)` for 3000 (some 6000 or 12000) doublewords and otherwise leaves its picture out.
5. `draw.field` = the field of the last blank (0 in full frame mode), `draw.full` = the mode.

Tasks that draw during play (priority: function): 21 `drawObjectsTask`, 28 `floorDraw`, 30 `gameDrawWorld`, 50/51 HUD, inventory, shop, 65 `drawParticlesTask`, 110 dialogs, 125 `textMessageDraw`,
300 `cutDrawFrame`.

`gameDrawWorld` (drawcharactercallback.cpp:353): `worldSetViewCenter` (the point the texture pages are loaded around), the automap, `worldDrawWorld`, `drawDome`.

## 2. Records and lists

`drawAddToList(packet, list, texture, after, flags)` (drawaddtolist.cpp:23) takes a record: the packet's address, flags, the texture, the next record. Two buffers of 2048 records; the first eight of a
buffer are the heads of the lists. A full buffer returns 0 and the packet is not drawn. A texture of `textureMaxBlockSize` (2671) blocks or more becomes "no texture".

Where the record goes:

1. `after` given: right behind that record; the two stay together (flag 2 on the first means "the next one belongs to me"). `modelDrawShadow` -> `modelDraw` -> attachments use this, because the
   later ones need what the first left in VU1's memory (the bones).
2. else, unless flag 1 is set: behind the newest record *of this list with the same texture* (and behind what hangs on that one).
3. else: **at the head**.

So records with the same texture are drawn in the order they were added, but textures come in the opposite order, and records with flag 1 (everything 2D) are drawn last added first: the text of a
window is added before its frame. A port has to keep exactly this order.

| Flag | Meaning |
|---|---|
| 1 | always at the head (all 2D) |
| 2 | another record follows that belongs to this one (set by `drawAddToList` itself) |
| 4 | the texture is only room: its block goes to DBP of the BITBLTBUF at packet+0x40, and TEX0 gets no palette (distortion; given as 68, bit 0x40 is not read) |
| 0x10 | the texture is only room that is drawn to: its page goes to FBP of the FRAME_2 at packet+0x40 (shadows) |

The lists are drawn 0 to 7, with a FINISH between them (section 4).

| List | What |
|---|---|
| 0 | the world, tile entities without model flag 8, the dome, floor stains, a few props and enemies' weapons, backgrounds of the interface |
| 1 | characters, their attachments and shadows, most props |
| 2 | distortion (it copies the picture as it is so far) |
| 3 | water, lines, `modelDrawEffect` and most effect models, sprites whose `spriteFlags` have no 4 |
| 4 | world pieces with flag 0x200, tile entities with model flag 8, the particle packet, trails, sprites with 4, `resetScissor`, the models of the inventory |
| 5 | automap, messages, part of the HUD |
| 6 | HUD, windows |
| 7 | menus, questions, the black bars, the fade |

The dome is added after the world and therefore comes first in list 0 (it writes no depth); `floorDraw` runs before the world and comes last, on top of it (inferred from the order above; this is what its
task's name "must be before drawworld" means). **`modelDrawAttachment` passes list 0 for many weapons, but with `after` set the list number only decides where the texture remembers the record**; it is
drawn in the list of its body. (A later record of list 0 with the same texture is then linked behind it, too, and lands in the body's list.)

## 3. What a packet looks like

A packet is a DMA source chain with VIF codes in the upper half of every tag (TTE on: CHCR 0x145, drawaddtolist.cpp:356). `Packet` (light.h:60) builds it: CNT tags with the data behind them, REF tags to
data that lies elsewhere, and a RET (id 6) at the end, because `reloadDMA` CALLs it.

**The upper halves of the tags are part of the VIF stream, also in the middle of an UNPACK.** The particle packet depends on it: UNPACK V4-32 of 138 quadwords starts in one CNT block, is short by half
a quadword, gets the zeros in the upper half of the REF tag to `descList`, and goes on in its data (particledef.cpp:1911-1938) **(seen)**.

**Every packet with a texture starts the same way (seen, 155 of 155), and `reloadDMA` writes there:**

| Offset | Content |
|---|---|
| 0x00 | DMA tag; FLUSH (0x11000000) in its third word, DIRECT in its fourth |
| 0x10 | GIF tag, PACKED, one register (A+D) |
| 0x20 | TEXFLUSH |
| 0x30 | TEX0_1 = 0: **filled in when the record is drawn** |
| 0x40 | only with record flag 4: BITBLTBUF; with flag 0x10: FRAME_2 (the packet has it there) |

A list that was built but not yet drawn therefore has 0 in TEX0. When lists are compared, compare the record's texture instead.

### Registers that a packet takes for granted

Packets set only what differs. A list drawn on its own needs this state first:

| From | Registers |
|---|---|
| `initSupersample` (vblankhandler.cpp:403), once | FRAME_2 0x02140000, ZBUF_2 0x0200008C, SCISSOR_2, XYOFFSET_2 (0x5800, 0x7200), ALPHA_2 0x2A, TEST_2 0x50013, TEX0_2 = the environment map (128 x 128, PSMCT32, TBW 2, block 13440), TEX1_2 0x61, CLAMP_2 0; and the variables `zwritesOn`, `zwritesOff` |
| `makeSamplePacket` (:317), sent at every frame's end | TEX1_1 0x61, DIMX 0x3131757531317575, DTHE 1 (also FRAME_1, XYOFFSET_1, ALPHA_1, TEST_1, which the next packet or a record sets again) |
| `frameStartPacket` (:437), every frame | FRAME_1 0x02140000, ZBUF_1 0x0200008C, SCISSOR 1 and 2 (0,0)-(1279,447), XYOFFSET 1 and 2 (0x5800, `engineYOffset`), DTHE 1, PABE 0, COLCLAMP 1, PRMODECONT 1 |

Then `color`, when not 0, clears the picture with 20 sprites, 64 pixels wide: RGBAQ, TEST 0x387F4 (depth always passes), z = 0. Depth 0 is the farthest; the tests are GEQUAL. Without a `noSlide`
flag the scissor is set to the lines `engineScissory1`..`engineScissory2` (0..447; smaller for cutscenes' slide).

`engineYOffset` is 0x7200 for field 0 and 0x7208 for field 1 (half a line), plus `engineScreenSlide` * 16. The packet uses the value that the call *before* computed, which is the one the lists now being
drawn were built with. A port that draws whole frames can use 0x7200.

## 4. How a record's texture reaches the chip

### What a texture is

A `_texture` header (texture.h:16) and GIF packets. `size6` is in quadwords (the header's comment says 128-byte units; it is 128 *bits*, which `reloadDMA` passes as QWC, drawaddtolist.cpp:295). `blockSize` is the
room it takes in graphics memory, in blocks, the palette's 4 included. `bufferWidth` (0x0C) holds TEX0 from bit 14 on: TBW, PSM, TW, TH, TCC, TFX. `flag18` is the block where it lies now, 0 = not there.

| `flags` | Kind | Palette | Pixels |
|---|---|---|---|
| 0x100 and 1 | world texture, packed (`vqDecompress`) | 16 x 16 PSMCT32 | PSMT8, sent as PSMCT32 rectangles of half the width and height |
| 0x100 without 1 | world texture, packed (`texDecompressThread` itself) | same | same |
| 4 | 256 colours, ready | same | same |
| 0x2000 | 16 colours, ready | 8 x 2 PSMCT32 | PSMT4 |
| 0x80 without those | only room (`blank.tex`, `bigblank.tex`: PSMCT16) | none | none |

**(seen)** for all but the second. The two ways of packing have no meaning for the chip: both give the same kind of GIF packets.

`textureInitTexture` makes `tableAt` a pointer (cacheclear.cpp:266), for a page of the level through the map of its segments (:225).

### Ready textures

`tableAt` points at GIF packets, sent whole by one REF tag of `size6` quadwords **(seen)**:

| Offset | 256 colours | 16 colours |
|---|---|---|
| 0x00 | GIF tag, 4 registers | same |
| 0x10 | BITBLTBUF (DBW 1, PSMCT32); **DBP at 0x14 := `flag18`** | same |
| 0x20.. | TRXPOS 0, TRXREG 16 x 16, TRXDIR 0 | TRXREG 8 x 2 |
| 0x50 | IMAGE tag, 64 quadwords, and the palette | 4 quadwords |
| 0x460 / 0xA0 | GIF tag, BITBLTBUF (DBW = TBW/2, PSMCT32); **DBP at 0x474 := `flag18` + 4** | BITBLTBUF (PSMT4); **DBP at 0xB4 := `flag18` + 4** |
| then | one or more: TRXREG, TRXPOS, TRXDIR, IMAGE tag, data. Only the used part of the picture is sent | same |

### Packed textures (the world)

`data` points at a chain of 4 KB pages in the ring `uncompCache` (5 MB, 1280 pages; `uncompCache` = a 128-byte boundary + 0x70). Each page: a DMA tag (NEXT with the next page's address; RET in the last one),
then up to 0xFF0 bytes of the GIF stream. `reloadDMA` CALLs it with the tags *not* sent along (CHCR 0x105). The stream is the same as above for 256 colours; the page's own tag moves the two places by 16
bytes: **DBP at `data`+0x24 and `data`+0x484**, both in the first page **(seen)**.

`vqDecompress` (:1254) builds it: palette (put into the order CSM1 wants, :1312), BITBLTBUF with DBW = (width + 127) >> 7 (:1342), then for each rectangle of 16 x 16 blocks TRXREG, TRXPOS, TRXDIR and an IMAGE.
`unscrambleTable` (:203) turns the 256 texels of a block into the order in which 8 x 8 pixels of PSMCT32 have to be written so that they read as PSMT8. A port that wants plain texels can stop before that
step (:1425-1434): `block[y * 16 + x]` is the palette number.

Pictures of items (`item::picProcess`, itempicprocess.cpp:8) are such chains, too, of up to 79 quadwords per piece, read from the disc.

### Where it goes: `textureCacheIn` (cacheclear.cpp:487)

A ring of 16 textures in the memory behind the shadow texture: blocks 13712 to 16383 (section 5). A new one goes behind the newest, or to the start when it does not fit; those in its way are forgotten
unless a record still needs them (`refs`, counted by `textureLock`/`textureUnlock`); then the caller has to wait. `texturePackDown` empties the ring at every frame's end (stubs10.cpp:154), so **every texture is sent
again in every frame**, at least once.

### TEX0, when the record is drawn (drawaddtolist.cpp:330-347)

| Record | TEX0_1 (written to packet+0x30) |
|---|---|
| normal | TBP0 = `flag18` + 4; bits 14.. = `bufferWidth`; CBP = `flag18`; CPSM 0 (PSMCT32), CSM 0 (CSM1), CSA 0; CLD = 2 (load the palette, remember CBP in CBP0) |
| flag 4 | TBP0 = `flag18`, `bufferWidth`, no palette; and packet+0x40 \|= `flag18` << 32 (DBP) |
| flag 0x10 | page = (`flag18` + 31) >> 5; TBP0 = page * 32, `bufferWidth`, no palette; the page goes into the low 16 bits at packet+0x40 (FRAME_2) |

The palette is always the texture's own. Alpha in most textures is upside down (0 = opaque), which is why models and the world blend with ALPHA 1 = (Cd - Cs) * As + Cs or 2 = (0 - Cs) * As + Cs.

TFX is 0 (MODULATE) for the world and 2D, 3 (HIGHLIGHT2: Ct * Cf + Af, alpha from the texture) for models **(seen)**: the alpha of a model's vertex colour is its highlight.
World textures say TW = TH = 10 (1024 x 1024) whatever their size **(seen)**: u and v are texels (FST), so nothing wraps. TEXA is never written by any packet; the PSMCT16 textures (shadow,
distortion) have TCC 0, so it does not matter.

Open: a true-colour texture (one transfer, no palette) would be sent to `flag18` but read from `flag18` + 4. None was in the lists looked at; the environment map and the shadow blob are sent on their own.

### The order of it all: `reloadDMA` (drawaddtolist.cpp:145)

It is called with -1 (begin), as handler of channel 1 (VIF1, records) and 2 (GIF, textures), and with -2 by the FINISH interrupt. It keeps both channels busy: textures of the coming records are sent
over path 3 while earlier records are drawn; a record starts only when its texture's transfer is over. Up to 6 records per VIF chain, up to 1000 blocks per texture chain (`drawSizeOverEnable`).
When a list is done, `endTagVU1` (FLUSH, FINISH) goes to the VIF; the next list begins when the FINISH has arrived. After list 7 it signals `endDrawSemaphore`.

One after the other gives the same picture, which is all a reference or a port needs:

```
for list 0..7: for each record r:
    if r.texture: place it anywhere free; patch the DBPs; send its GIF packets; patch TEX0 (and packet+0x40)
    run the packet at r.tag through the VIF up to the RET
```

Placing every texture at block 13712 works, also for flag 0x10: 13728 + 128 blocks stay within the 160 of `bigblank.tex`.

## 5. The graphics memory

`engineInit` (vblankhandler.cpp:741-752) and the registers above:

| Bytes | Page / block | What |
|---|---|---|
| 0x000000 | page 0 | the picture: 1280 x 448, PSMCT16 (FBW 20) |
| 0x118000 | page 140 | depth: 1280 x 448, PSMZ16 (ZBUF PSM field 2) |
| 0x230000 | page 280 | display buffer 1: 640 x 224, PSMCT32 (FBW 10) |
| 0x2BC000 | page 350 | display buffer 2: the same; in full frame mode both are one picture of 640 x 448 at page 280 |
| 0x348000 | block 13440 | environment map, 64 KB: 128 x 128 PSMCT32; from the level's `env.lmp` (gameloop.cpp:322) by `engineLoadEnvTex` |
| 0x358000 | block 13696 | shadow blob, 4 KB: 32 x 32 PSMCT32 (`shadowblob.tex`) |
| 0x359000 | block 13712 | textures, up to 4 MB: 2672 blocks |

Coordinates: x and y are 12.4 and the middle of the picture is (2048, 2048). XYOFFSET (0x5800, 0x7200) = (1408, 1824) = 2048 - 640, 2048 - 224. 2D coordinates of the game are 640 x 448; x is doubled (`supersampleMode`,
always 1 in play).

### To the screen: `doSuperSample` (vblankhandler.cpp:484)

Runs in `engineFrameEnd`, over the GIF. The picture is halved with bilinear filtering: it is a texture of 1280 texels, which TEX0 cannot name (1024 at most), so in two halves (TBP 0 and 320), in tiles of 64 x 64 texels, UV one texel on (16, 16)
and TEX1 0x61, so that each pixel is the mean of neighbours. Width always 1280 -> 640; height 448 -> 224 in field mode, 448 in full frame mode. XYOFFSET (0x6C00, 0x7900), TEST 0x31001 (writes colour only), dithering off.

- Colour: RGBAQ = `compositeR/G/B` * `engineBrightnessCorrection` (0.5) * 2, 128 = unchanged, as MODULATE.
- Blur: ALPHA 0x64 = (Cs - Cd) * FIX + Cd with FIX = min(`compositeAlpha`, 128); below 128 in field mode the other display buffer is copied into this one first (:495). `compositeAlpha` rises by 3 a frame, the colour returns to 128 by 4.
- Which buffer: in full frame mode always the first; else the one that is not shown (:935-942).

`vblankHandler` (:83) shows the oldest finished frame newer than the shown one: DISPFB2 = page | 0x1400 (FBW 10, PSMCT32), DISPLAY 0x1BE9FF0183227C (640 wide, 447 lines), SMODE2 3 in field mode; in full
frame mode SMODE2 1 and circuit 1 one line lower (DBY 1).

`engineSetVideoMode` (stubs10.cpp:84) switches between field mode (60 pictures of half height; `trippleBufferMode`) and full frame mode (30) by the time frames take. A port: full height always, one picture per frame, no
fields. But `engineFullFrameMode` also changes how 2D is built (section 8), so pick one mode for comparisons: at the start it is field mode.

## 6. VU1

`initVIF` (vblankhandler.cpp:246) sends `loadVU1Program` (0x31B790): 1868 instructions to 0..0x74B, BASE 0x100, OFFSET 0x17B, MSCAL 0. So the double buffer is 0x100 and 0x27B, 0x17B quadwords each.
Three more programs share the end of the micro memory and are sent (MPG) by each packet that uses them: floor at 0x79A, map at 0x79A, swoosh at 0x79E.

### Memory that stays

| Address | Content | Written by |
|---|---|---|
| 0x000..0x0FB | the bones, 4 quadwords each, up to 63 (also: particle descriptors, constants of water, trails and map: they overwrite the bones) | programs, packets |
| 0x100..0x3F5 | the double buffer | |
| 0x3F6 | {0x8000, 0, 0, 0}: an empty GIF tag with EOP. Kicked between two kicks of the same data, so that the first has been read | EE, vblankhandler.cpp:263 |
| 0x3F7 (1015) | the halo's colour, or the first row (kinds) of `loadLightPositions` | programs |
| 0x3F8 (1016) | y: the squeezed skin was entered by the second mesh program. x: `setSpecialWorldProcessing`; no reader found | programs |
| 0x3FA (1018) | w = camera z / 4 | EE, lightvu0.cpp:24 |
| 0x3FB (1019) | x, w: size and switch of special skin (halo); y, z: words of GIF tags 0x30AE4000, 0x30BE4000 (the second with fog) | programs; EE :261 |
| 0x3FC (1020) | what the world's colours start from: 3 x (`scene` level + 2^23), 2^23 + 128 | EE, lightvu0.cpp:13 |
| 0x3FD (1021) | 4 x 2^23: the same for characters | EE, lightvu0.cpp:18 |
| 0x3FE (1022) | 256 / length of the matrix' axes; w = clip flag | `loadMatrix` |
| 0x3FF (1023) | y = 1/255, w = 2^23 + 255 (colour limit); x: which buffer; z: number of bones | `initialize`, programs |

**The words the EE writes are not in any list.** A reference that draws a captured list has to set 0x3F6, 0x3FA.w, 0x3FB.yz, 0x3FC and 0x3FD itself, with `worldCameraPos.z` and `scene` as they are after the list was built.

### The entries

"in" = where the program reads. TOP and ITOP are what the last UNPACK and ITOP before the MSCAL set. vf registers stay loaded between programs, so the order of the small ones is free, but all have to run before the mesh.

| MSCAL | Name | In, and what it does |
|---|---|---|
| 0x00 | initialize | clears VU memory, sets 0x3FF |
| 0x02 | loadMatrix | T+0..3 V4-32: view matrix; ITOP = 1: clip. For characters |
| 0x04 | loadLightPositions | T+0..5 V4-32, one column per light: kind (1 = has a direction only), x, y, z, radius^2, direction z |
| 0x08, 0x0A | loadBones, mergeBones | T+0.. blend factor and bones; no caller found |
| 0x0C | transformBones | multiplies all bones by the matrix, in place |
| 0x0E | loadLightColors | T+0..3 V4-16: r g b a of four lights |
| 0x10 | loadLightDirections | T+0..2 V4-32: x, y, z of four directions (one column each) |
| 0x14 | startParticles | T+0..137: matrix (4), {number of descriptors, -, -, frame}, scale, offset, GIF tag of sprites, GIF tag of lines, an empty one, then 32 x 4 descriptors, which go to 0..0x7F |
| 0x16 | worldLoadMatrix | T+0..3 matrix, T+4..5 the two rows for the environment map; ITOP = 1: clip |
| 0x17, 0x18 | particleList | ITOP = 0x240 or 0x80: 30 particles (0x17 begins one empty instruction earlier) |
| 0x1A | singleMatrixAttachment | T+0 {bone * 4}, T+1..3 the attachment's matrix, by rows; result in bone 0 |
| 0x1C | wait | a delay loop |
| 0x1E | loadIdentityBones | the matrix into all 63 bones |
| 0x22 | switchToLineParticles | particleList draws lines from now on |
| 0x24 | charLoadLightColors | T+0..4 V4-16: four lights and the ambient one |
| 0x26, 0x28 | trailList, trailStart | ITOP: the points; 0..5 the trail's constants |
| 0x2A | setSpecialSkinProcessing | T+0.x = 0: normal; 1: T+1.x size, T+2 colour (halo: the skin is blown up along its normals) |
| 0x2C, 0x2E | makeShadowBones, makeIdentityShadowBones | ITOP (0x300): matrix, GIF tag, size; bones for the shadow to 0x100.. |
| 0x30 | shadowList | points at 0x200 or 0x300: {count}, count x V4-16 (x, y, z, size and bone * 4) -> sprites |
| 0x34 | setSpecialWorldProcessing | ITOP; without effect as far as seen |
| 0x36, 0x38 | startWater, drawWater | 0..4: matrix, GIF tag; ITOP: a row of 32 heights |
| 0x3A | newloadBones | T+0 {bones}, then 3 x V4-16 per bone: rows, rotation 4.12, position 10.6 |
| 0x3C | flipWorldMatrix | negates the matrix' third row |
| 0x42 | meshSkin | a piece of a model |
| 0x44 | refmeshSkin | the same, drawn a second time with context 2 (environment map, glow) |
| 0x46 | worldMesh | a piece of the world |
| 0x48 | refworldMesh | the same with the environment map |
| 0x4A | newParticleSystem | T+0..3 another matrix for the particles |

0x06, 0x12, 0x20 and 0x32 end at once. **0x79A + 0 / + 2** floor: constants / a cell. **Map**: constants / a row. **Swoosh 0x79E**: a trail made of pairs of points.

### A piece of a mesh, and the trap in it

The data comes by REF from the model or world file **(seen, all 716 pieces)**. n vertices:

| Code | Place | What |
|---|---|---|
| ITOP n | | |
| STMOD 1 (world only) | | the position is added to ROW |
| V3-16 signed x n | T+0 | position, 12.4 |
| STMOD 0 (world only), V3-8 signed x n | T+n | normal |
| V3-16 unsigned x (n + 2) | T+2n | per row: x = the vertex' place in the strip (3 x its number, + 0x8000 = no drawing kick), z = a second place, which gets a copy of the vertex at y. Two rows more than vertices, because the loop is a pipeline |
| V4-8 (models only) | | the bones. z = 255: one bone, x = bone * 4, for the next w vertices. Else two for one vertex: x, z = bone * 4 and y, w = their weights; when y + w is less than 255, the next row brings one or two more |
| V4-16 unsigned | | {number of rows}, then rows {from, to, from, to}: vertices used more often |
| V4-32 x 1, or 2 for 0x44 and 0x48 | | GIF tags: 0x8000 + number, 0x30AE4000, 0x413: PACKED, triangle strip, textured, blended, FST; UV, RGBAQ, XYZF2 |
| **MSCAL** | | |
| STCYCL 0x103 (0x104 with 2 tags) | | write one, skip two (three) |
| V2-16 x number | **T+0x81** | u, v of every vertex of the strip |
| STCYCL 0x101 | | |

**The texture coordinates come after the MSCAL of their own piece.** MSCAL swaps the buffers, so T+0x81 is then in the *other* half (0x181 or 0x2FC), exactly where the running program writes colour and place between them; it
kicks from there (the GIF tag to 0x180 or 0x2FB). On the hardware the UNPACK overtakes the program. An emulation that runs the program to its end at the MSCAL kicks old texture coordinates. It has to
take TOP and ITOP at the MSCAL, but run the program only at the next MSCAL, MSCNT, MPG, DIRECT, FLUSH, FLUSHE, FLUSHA or the end of the chain.

With two tags the vertex is four quadwords (UV, second UV, RGBAQ, XYZF2; regs 0x41F3, then 0x413F): the program kicks with the first tag, kicks 0x3F6, and kicks again with the second tag, PRIM with CTXT 1 (0x41AE4000), which uses FRAME_2, TEX0_2, ALPHA_2...

Vertices outside the view are not cut, only their drawing kick is taken away (when the clip flag is set).

## 7. Who builds what

GIF registers are written with A+D; "head" = section 3's start (TEXFLUSH, TEX0). Numbers of MSCAL in hex, in order.

### World

`drawWorldPolyset` (worldobject.cpp:208), list 0, or 4 with flag 0x200; one record per entry of the world. Entries with flag 0x80 are water, 0x800 tile entities, 0x4000 emitters (no packet: they start particles),
0x8000 lights (no packet). An entry without its texture is **not drawn**, the texture is asked for and `worldLastDrawSucceded` becomes 0 (:227-246).

1. Head, ALPHA (9 with environment, 72 with 0x10000, 1 with 0x600, else 2), TEST 0x587F4 (GEQUAL) or 0x582F5 (0x400: also alpha < 0x2F); with 0x10 also ALPHA_2 42.
2. ITOP = clip, UNPACK 4 (6 with flag 0x10) x V4-32: `worldWorldViewMatrix` turned by the entry (mirrored and swapped with flag 1, else by its angle), the environment rows (camera x 6, + 192). **16**
3. Lights: `lightSetupForWorld` (lightsetupforworld.cpp:21) or `lightSetupAmbientWorld` (light.cpp:395): V4-16 x 4 **E**, V4-32 x 6 **4**. ITOP 0 or 1, **34**.
4. STROW = the entry's place (x4, y4, z4), added to every position by the data's STMOD.
5. REF to the entry's VIF data (`dynLight` quadwords): pieces with **46** or **48**. It may set ALPHA and TEST itself (DIRECT) **(seen)**. In levels with flag 1 the REF comes twice, with **3C** between.

`worldDrawWorld` (worldinitworld.cpp:1814) walks the tree against the view. With `worldDrawEnable` 0 it only asks for textures.

`drawWorldObject` (worldobject.cpp:46), list 0 or 4: like a model (below), matrix built in place, lights by the object's flags, bones, **1E** or **3A C**, then the model.

`drawWaterPatch` (worldinitworld.cpp:1598), list 3, `waterTexture`: head, TEST (depth GREATER; the alpha test always fails with AFAIL = colour only, so no depth is written), ALPHA 0x64/0x68 with a fixed factor, TEX1 0x61, colour; matrix and GIF tag to 0..4 (absolute), **36**; REF to
the patch + 0x40, 0xA1 quadwords: 32 rows of heights to 0, 0x12C, 0x258 in turn, **38** each. The patch is part of the game's state: the tags in it are made by `waterInit` (:1399).

`drawDome` (drawcharactercallback.cpp:1390), list 0: `modelDraw` of every model of the dome's lump at the camera, without depth writes.

`floorDraw` (floordraw.cpp:80), list 0, `floorsprite.tex`: head, TEX1 0x61, ZBUF without writing, TEST 0x5001D, ALPHA 0x44; MPG floor; matrix, GIF tag, 22 texture places to 0x3CE.., **79A**; REF per cell of the 30 x 30 grid: 47 quadwords = ITOP
count, V4-16 x 93 (31 stains x 3) to 0 / 0x200 in turn, and the MSCAL **79C**, which is stored in the cell itself (floor.cpp:36). At the end ZBUF back.

### Models (model.cpp)

A model file holds, for each level of detail, `nmParts + 1` addresses (`tables`). `modelDrawCharacter` (:135) writes REF tags to the parts not hidden (a set bit in `hide` = shown), neighbours in one tag. Their data is
pieces with **42** or **44**.

| Function | List | Packet |
|---|---|---|
| `modelDraw` :943 | the caller's | `modelSetupCharacter`: head, ALPHA from the file (or a fade), ALPHA_2 (glow), TEST 0x507F5; matrix `mat` x `worldCharViewMatrix`, ITOP = `modelClippingOn`, **2**; lights: **10**, **24**. Options (`modelOption`): ZBUF, TEST, DIMX, SCISSOR, PRMODE, put back at the end. Bones: **1E**, or REF to the pose and **3A**, then **C**. Halos. The model |
| `modelDrawAttachment` :352 | behind `rec` | head, ALPHA; {bone}, 3 rows, **1A** (none when the model has no attachment point: then the bones of the body serve). The model |
| `modelDrawMatrix` :836, `modelDrawEffect` :887 | the caller's | like `modelDraw` with a matrix or light of their own; effects without dithering |
| `modelDrawNoCamera` :371 | the caller's | a view matrix of its own |
| `modelDrawHalo` :782 | inside | per halo {1, size}, colour, **2A** and the whole model again with PRMODE 0x48 and ALPHA 0x48; at the end {0}, **2A** |
| `modelDrawShadow` :553 | the caller's, flag 0x10, `bigblank.tex` | below |

With a record given (`rec`), `modelDraw` sends no pose: the bones of the shadow in front of it are still in 0..0xFB, untransformed. `animLoadBoneMatricies` (animationstate.cpp:426) sends REF to the pose: its second
word is the UNPACK, then {bones} and 3 rows of four halfwords per bone.

Shadow: context 2 draws into a texture of 128 x 128 PSMCT16 in the texture memory (FRAME_2, XYOFFSET_2 0x7C00, SCISSOR_2 127). Per light (up to 4): FLUSHA, matrix to 0x300, **2C** (**2E** without bones), a black square to clear,
REF to the shadow points with **30**, then the texture on a square on the floor, computed by the CPU (4 vertices, ST/Q, PRIM 0x54; 0x50 = untextured when off screen). At the end context 2 is put back. It leaves TEST_1 0x51001 and ALPHA_1 0xA1 behind.

### Lights for characters

`lightSetupForCharacter` (lightcharacter.cpp:61) and its three relatives in light.cpp: V4-32 x 3 (directions of 4 lights by columns) **10**, V4-16 x 5 (4 colours, ambient) **24**.

### Particles (particledef.cpp), task `drawParticlesTask`

| Function | List | Packet |
|---|---|---|
| `drawTrails` :1305 | 4, `trailTexture` | head, TEX1, CLAMP, TEST 0x71001, DTHE 0; MPG swoosh; per trail 6 constants to 0, **28**, points by REF, up to 32 at a time, ending at 0x80 / 0x280, **26** or **79E**. Always there, also without trails |
| `drawSingleParticles` :1595 | 3; 4 for sprites with flag 4 | no VU1: one packet per texture and kind, sprites or strips with UV, computed by the CPU |
| `P_DrawParticles` :1867 | 4, `particletex` | head, TEX1, TEST 0x71001, DIMX; FLUSHA, 138 quadwords, **14**; `drawPS` for the global system; per open system a matrix, **4A**, `drawPS`; at the end DIMX and TEX1 back |
| `drawPS` :1071 | inside | kinds 0 (ALPHA 0x44), 1 (0x48), 2 (lines, **22**); REF to the blocks of particles, each 32 entries: tag quadword (ITOP + UNPACK V4-16 x 60 to 0x240 or 0x80, made by `P_Init` :338), 30 particles x 2, **18**. A half-filled last one is filled with zeros and started with **17** |
| `drawLines` :1526 | 3, no texture | no VU1: PRIM lines (0xC9 & 7 = 1) |
| `drawDistortionParticles` :1721 | 2, flag 68, `blank.tex` | no VU1: per particle a copy inside the graphics memory (BITBLTBUF from page 0, 20, PSMCT16 to the texture's room, 2, PSMCT16; TRXDIR 2), TEXFLUSH, a fan of 4 triangles |

A particle: x, y, z, start frame; vx, vy, vz, descriptor * 4 (the VU address of its descriptor).

### 2D

All in the caller's list with flag 1; no VU1. x is doubled, z = 0xA000 << 20 in XYZ2 (z = 0xA00).

| Function | Packet |
|---|---|
| `_textureDrawColor` cacheclear.cpp:534 | head, TEX1 1, RGBAQ, ALPHA 0x44, PRIM 0x156 (sprite, UV, blended), TEST 0x3001D, `drawTexture` with y + 1 |
| `textureDrawColorND` :596, `_textureDrawFloat` :629 | the same with 0x3001C and TEX1 0x61; UV of whole texels |
| `textureDrawSuperColor` :714 | with SCISSOR, put back afterwards; may be mirrored |
| `textureDrawColorSpecialHalo` :670, `...Subtractive` :1451 | FOGCOL and alpha test; ALPHA 0x80000000A1 |
| `textureSmoothBorder` :771 | many of the above |
| `rectangleDraw` :1572, `boxDraw` | no texture, record flag 0 (at the head all the same: without a texture there is no earlier record); PRIM 0x46 |
| `drawTexture` :1517 | the picture's lines are stored field by field (v is halved, the second field in the lower half): field mode draws the current field over the full height; full frame mode draws both with SCANMSK 2 and 3 |
| fonts: `fontStart` .. `fontEnd` fontstringsize.cpp:175, :581 | head, TEX1 1, colour, ALPHA 0x44, PRIM 0x156, TEST 0x3001D, then REGLIST tags {UV, XYZ2} (regs 0x53), two pairs per character; a new colour or scissor closes the REGLIST and opens another. Not queued while the loading screen runs |
| `map::draw` mapdraw.cpp:104 | list 5, record flag 0: characters (triangles), icons, then the tiles in strips of 29 columns: DIMX, SCISSOR, MPG map, 15 quadwords to 0, **79A**, per row V2-8 to 0x200 / 0 in turn, **79C** |
| `resetScissor` findcutdialog.cpp:743 | list 4, no texture |

Note `drawTexture` (field mode) asks `engineGetField()`: 2D lists of field 0 and field 1 differ. Compare frames of the same `draw.field`.

## 8. Direct access to the hardware

"Now" = what the Mac build does today.

| Place | What | Without it |
|---|---|---|
| lightvu0.cpp:12, :17, :24 | writes VU1 memory 0x1100FFC0, 0x1100FFD0, 0x1100FFAC; called by `engineFrameStart` | **crashes now.** Put the nine numbers into a struct that the renderer reads with the lists |
| vblankhandler.cpp:257-266 (`initVIF`) | VIF0/VIF1 ERR (0x10003820, 0x10003C20); VU1 memory 0x1100FF60.., 0x1100FFB4, B8 | constants of the renderer; skip |
| vblankhandler.cpp:70, :86-122 (`vblankHandler`) | GS PMODE, SMODE2, DISPFB1/2, DISPLAY1/2, CSR | showing a finished frame; never runs on the Mac |
| vblankhandler.cpp:715, :757, :761, :767-772 (`engineInit`) | the same | skip |
| vblankhandler.cpp:598-600, :815-817 | timers 0 and 1 (0x10000000, 0x10000010, 0x10000810) | skip |
| vblankhandler.cpp:923, :961, :962 (`engineFrameEnd`) | timer 0: time since the last frame | **crashes now** (:961 always). A clock, or a constant for tests (below) |
| cacheclear.cpp:72, :76 (`texProcessDecompress`) | timer 0 | **crashes now**; a clock or 0 |
| cacheclear.cpp:922, :954 | timer 0: is there time left to unpack | 0 = always |
| gameloop.cpp:160 (used :273, :337, :347) | timer 0 | a clock or 0 |
| mapdraw.cpp:111, :349 | timer 0, for a statistic | **crashes now** as soon as the map is drawn; 0 |
| cacheclear.cpp:864, :882-884, :978, :1003, :1146, :1158, :1260, :1436, :1441 | scratchpad 0x70000000 as the place where the GIF stream is built (up to 0x1000 + one row of blocks) | 16 KB of the game's memory instead, one definition for all places |
| cacheclear.cpp:943 | scratchpad 0x70003800: table for short codes (1 KB) | the same buffer |
| cacheclear.cpp:870-879 (`putBlock`; not compiled on the Mac) | DMA channel 8, scratchpad to memory: D_STAT, D8_MADR, D8_SADR, D8_QWC, D8_CHCR | `memcpy(page + 0x10, buffer, (size + 15) & ~15)`. **The Mac branch (:865) leaves the copy out: the pages stay empty** |
| drawaddtolist.cpp:106-112 (`reloadDMA`; Mac: returns 1) | D1/D2 CHCR, TADR, ASR0; GS CSR | the loop in section 4 |
| drawaddtolist.cpp:459, :460, :485, :486 | GS IMR, GIF MODE (path 3 in slices) | **crashes** if `drawInit` is called; skip |
| through the library | `sceDmaSend(N)`, `sceDmaSync`, `sceGsSyncPath`: vblankhandler.cpp:425, :471, :506, :545, :569, :609, :700, :845, :250-253 | `silent.cpp` ignores them; the renderer needs `frameStartPacket`'s colour, the composite's values, and the pictures of `engineLoadEnvTex` and the shadow blob |

`src/engine` (the online part's own renderer, `VIRaster`) uses the scratchpad and the GS as well; it takes no part in this frame.

Timer 0 runs at 576 kHz (mode 0x82: bus clock / 256; get_time.cpp:22 divides by 576 for milliseconds, too), a field is about 9,610 of it; the comments in cacheclear.cpp that call it
an H-blank counter are wrong. With a timer that always reads 0, `engineFrameEnd` never leaves field mode through its first condition (it needs `fullFrameMode`), and `lastFrameVBlankCount` is 0, which `engineGetAIStepCount` does not use in field mode
(it takes `nextFrameDrop` + 1).

## 9. Addresses cut to 32 bits

On the Mac the game's memory is one block of less than 4 GB from `gameMemory`; `FILE_POINTER` holds the distance from there. The simplest rule: **a DMA tag and a record hold that distance**, and whoever follows them adds
`gameMemory` (`Chain::memory` in ps2draw.h is made for this).

| Place | What is lost |
|---|---|
| drawaddtolist.cpp:32 | `rec->tag`: the packet's address, 28 bits left. Without a fix no record finds its packet |
| light.h:97 (`Packet::ref`) | all REF tags of models, bones, world, water, particles: `(ptrint)data << 32`, the lower 32 bits stay. The upper half is lost |
| floordraw.cpp:44, mapdraw.cpp:72, particledef.cpp:1284 | their own REF tags; also of the VU programs (`vu1floorstart`...: PS2 code that the Mac program does not have as such; a renderer only needs to know *which*) |
| particledef.cpp:1938 | not an address: `descList` has a pointer in every entry, so an entry is longer than 64 bytes on the Mac and 128 quadwords end too early |
| drawaddtolist.cpp:119, :120, :127, :216-230, :274, :283-295, :308, :319, :335-354 | inside `reloadDMA`, not compiled on the Mac |
| cacheclear.cpp:861, :871, :893 | inside `putBlock`, not compiled on the Mac |

Already right: the chain of unpacked pages (cacheclear.cpp:888, :1162, :1443) and of item pictures (itempicprocess.cpp:46) use `FILE_POINTER`, so their tags hold distances already. `tex->drawn` and `cache_006E5D80` need `drawRecords` and
the textures in the game's memory.

The lower 32 bits that `Packet::ref` keeps are enough to rebuild an address (`gameMemory` + (value - low half of `gameMemory`)), since the block is smaller than 4 GB; the 28 bits of :32 are not (inferred).

REF data on the Mac is not always on a 16-byte boundary: `FloorSprite` (floorsprite.h:14) has a pointer behind the 47 quadwords that are sent, which makes its size 0x308 instead of 0x300. The DMA would ignore the lower
bits; a chain reader must not (inferred).

## 10. What waits

| Who | For what | On the Mac |
|---|---|---|
| `engineFrameEnd` :918 `drawWaitFinished` (drawaddtolist.cpp:528) | `endDrawSemaphore`, signalled by `reloadDMA` after list 7 (from an interrupt; directly when all lists are empty) | `WaitSema` returns at once; draw the lists before this |
| `engineFrameEnd` :919, `frameStartPacket` :472, `doSuperSample` :507, :546 `sceGsSyncPath` | the end of a transfer | nothing |
| `engineFrameEnd` :930-933, :953 | `vblankSemaphore`: only when the buffer to be drawn into is still shown, or in full frame mode | the pace of the frames; `PollSema` has no stand-in yet and **ends the program** |
| `engineSyncVBlank` :270 | `vblankSemaphore2` until `vblankCount` changes | `WaitSema` counts it up (platform/system.cpp) |
| `reloadDMA` | interrupts: DMA channels 1 and 2, GS FINISH. Runs with interrupts off when called by `drawStart` | none |
| `texDecompressThread` (priority 6; cacheclear.cpp:968) | `SleepThread` while its ring is empty, the buffer is locked or the frame's time is up; woken by `texProcessDecompress` once per frame | `StartThread` does nothing: **no world texture is ever unpacked, so no piece of the world is drawn.** `SleepThread` has no stand-in |
| `texProcessLoad` (texprocessload.cpp:55) | nothing: a state machine, one step per call; `loadCompleteFlag` is set by `cdProcess` | works |
| `textureLockCacheBuffer` (:102) | three frames (`texturePackDown` counts) until the chip has finished with the ring | works |
| the loading screen's thread (startnewworld.cpp:433) | draws frames of its own; `coreEndLoadingScreen` waits for its end | keep `coreLoadingScreenRunning` 1 while loading, so that nobody starts it, as playtest does |

## 11. The smallest way to one complete frame, without interrupts

Tried with the original's code in `port/ee` (nothing drives the chip there; `reloadDMA` does nothing, the unpacking thread runs when it is woken until it sleeps, all timers read 0).

**Once:** what `startGame()` in `port/reference/start_game.cpp` does, but

- `textureInit(0x359000, 0x400000 - 0x359000)`, and the four address variables of section 5 set (`engineDrawBufferStartAddress` = 0, `engineEnvTexAddress`, `engineShadowTexAddress`, `displayBuffer1/2StartAddress`); they are written into packets;
- the eight lists: `drawInit`, or on the Mac only its part that does not touch the chip (`writeBuffer` = 1, then `drawListClear`);
- `zwritesOn` = 0x0200008C, `zwritesOff` = 0x10200008C, which `initSupersample` computes. **Without that, floor, map and dome put 0 into ZBUF, and depth is written over the picture** (page 0).

**Load the level:** `newGame()` of playtest (`startNewWorld`, `scriptRun`, `enumerateAlivePlayers`, `P_Clear`), then `coreLoadingScreenRunning` = 0, `worldDrawEnable` = 0.

**Load the textures**, again and again until it is quiet:

```
drawFrameNm++                                  // engineFrameEnd does it; the ring of unpacked pages frees what is 3 frames old
engineFrameStart(coreClearColor, false)        // or: lightResetOptionalParams, drawListClear, gstart = glistp = packetBuffer
gameCameraTask()                               // gameCam->Update -> worldSetViewMatricies: all view matrices and the frustum
transformSceneLightTask()                      // the light's direction as the camera sees it
gameDrawWorld()                                // worldSetViewCenter, and worldDrawWorld puts missing textures into decodeQ
cdProcess()                                    // reads from the disc
texProcessLoad(-1)                             // the 3 x 3 pages round worldViewCenter, one step
texProcessDecompress()                         // wakes the thread: decodeQ -> uncompCache, tex->data
until !texturesAreLoading && !texturesAreDecompressing && worldLastDrawSucceded, three times in a row
```

goblin1 took 47 rounds, kelethin 52. The queue has 63 places; what does not fit is asked for again in the next round. `gameLoop` does the same (:264-287) with ten quiet rounds.

**The frame:** `worldDrawEnable` = 1, `drawFrameNm++`, `engineFrameStart(...)`, `engineRunTasks(0, 1)`. Then the lists of `writeBuffer` are complete, and nothing else has to run before they are drawn. Records per list:

| Level | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 | Bytes |
|---|---|---|---|---|---|---|---|---|---|
| goblin1 | 53 | 9 | 0 | 2 | 2 | 1 | 6 | 33 | 41,648 |
| kelethin | 206 | 26 | 0 | 2 | 2 | 1 | 6 | 33 | 106,896 |

`gameDrawWorld` alone gives list 0. Calling it twice gives the same number of records.

**Draw them:** set VU1's memory as `lightVU0StoppedProcessing` would now (section 6), the state of section 3, then the loop of section 4. In the original this is the next `engineFrameStart`.

On the Mac, before this works: the timers and VU1 writes of section 8 marked "crashes"; 16 KB for the scratchpad and the copy in `putBlock`; and somebody who empties `decodeQ`. For that no thread is needed: with the timer at 0,
`vqDecompress(tex, page)` never sleeps, so `texProcessDecompress` can take each entry from `decodeQTail`, skip it when `tex->data` is set, and call it (flag 1; it returns 0 when the ring has no free page: leave the entry and
go on next frame). Textures without flag 1 need the loop in `texDecompressThread`; none was seen in goblin1 (the 53 world textures have flags 0x10D).
