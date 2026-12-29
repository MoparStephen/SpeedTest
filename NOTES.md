# SpeedTest: working notes

SpeedTest is a NUON disc with three tests that push the machine past one video frame on purpose. The point is to compare the real N501 (Aries 2) with the Nuance emulator at the same settings. Every test shows a debug panel, which is described below.

Started 2026-12-09. The plan behind it was copied from the planning session, and these notes replace it.

## Build and run

| What | How |
|---|---|
| Release build | `build.bat`. It runs `gmake clean` first, because CreateNuonCD hangs on an overwrite prompt if NUON.CD already exists. It makes `speedtest.cof`, `cd_app.cof` and `NUON.CD` |
| Building from Git Bash | `gmake clean` deletes nothing there, because the SDK's RM is cmd's `erase`. Delete NUON.CD yourself (`rm -f NUON.CD cd_app.cof`) before running `gmake` |
| Play in Nuance | `launch.bat`. It uses `nuance-all\Aries 2 threads.bat`, the fair setup for comparing with the N501 |
| Burn for the N501 | The same procedure as Breakout (`..\Breakout\burnme10.txt`): NUON.CD in the root, padding files that sort before it, CD-R (not RW), one session, ISO9660 level 1, finalized, 8x or slower. The padding files here are `a.pad` and `a1.pad` (2.2 MB each, not in git): any large files with names that sort before NUON.CD will do |
| Headless test | `tools/run_test.sh <scratch dir> "<TEST defines>" [seconds] [stop pattern]`. It builds a test variant in the scratch copy and runs it on a hidden desktop |
| All tests, all Nuance setups | `tools/run_matrix.sh <scratch dir> [a2single a2threads a3threads a2nodma]` |
| The N501's settings in Nuance | `tools/run_n501.sh <scratch dir> [setups]`. It reruns every test at the counts Stephen measured on the N501, and prints one line per step |
| Look at a frame dump | `python tools/ycc2png.py <dump.raw> <w> <h>`. Add `--card art/testcard.json` to measure the test card |

Test defines (see testhooks.c):
- `TEST_LOG`: writes speedtest_log.txt.
- `TEST_AUTOPLAY` with `TEST_DEMO=0/1/2/3` (stars, balls, quad, cpu): runs the test's script, 4 s per step, logs one line per step, then logs `done`. It then logs `menu ok` once the menu has drawn 30 frames.
- `TEST_DUMP`: dumps a frame in each step.
- `TEST_BG=0..6`: picks the VMBalls background: 0 picture, 1 test card, 2 black, 3/4 picture/card copy in the system RAM buffer, 5/6 picture/card copy in SDRAM.
- `TEST_SYSOFF=bytes`: where in its 512 KB range the system RAM copy starts. `TEST_CODE=0..7` picks the copy routine (drawcopy.c).
- The CPU test (`TEST_DEMO=3`) logs `cpu <row> <per second>` after each round of rows, and stops after two rounds.
- `TEST_MENUDUMP`: dumps the menu.
- `TEST_SCRIPT=a,b,...`: replaces a test's script, as a comma list with no spaces (braces would be brace-expanded by gmake's shell). For the quad test each value is MPEs × 10 + block (0 4×4, 1 8×8, 2 64×1, 3 16×16), plus 100 for MPE0 in assembly.
- `TEST_SPEED=n`: the starfield's starting speed (default 48).
- `TEST_TURN=n`: the stick value a scripted starfield turns at (default 40; 0 = no turning).

## Debug panel

`OBJ n  FPS n  LOW n  FLD n  CHIP`

| Field | Meaning |
|---|---|
| OBJ | Objects: stars, balls, or the number of MPEs working |
| FPS | Frames finished in the last second (60 fields) |
| LOW | The lowest FPS since the last change of setting. It only counts readings that start 2 s after the change. `--` means there is no reading yet |
| FLD | Fields the last frame took |
| CHIP | **A2** is a real Aries 2 (`_CompatibilityMode(0)` returned −1). **A3C** is an Aries 3 running in Aries 2 mode. **A3** is Aries 3 speed switched on from the menu |

Objects move a fixed step per frame, not per field, so every machine does the same work in a frame. Each test seeds its own random numbers, so every machine starts from the same positions.

## Controls

Start goes back to the menu from every test. In the menu, the d-pad chooses and A starts.

| Test | Controls |
|---|---|
| 3-D Starfield | Stick turns. C-Left/C-Right roll. A/B thrust forward/back. C-Up/C-Down: ±50 stars. R/L: ±1000 stars. Maximum 20000 stars |
| VMBalls | C-Up/C-Down: ±1 ball. R/L: ±10 balls. Maximum 1000. B cycles the background: picture, test card, black, picture SYS, card SYS, picture SDRAM, card SDRAM. D-pad Left/Right: the SYS copy ±32 KB. C-Left/C-Right: copy routine 0–7 |
| CPU and cache | None (Start only) |
| 4-MPE Quadrants | A: how many MPEs work (1 = MPE3, 2 = +MPE0, 3 = +MPE1, 4 = +MPE2). C-Up/C-Down: DMA block size. B: MPE0 runs C or assembly |

Held buttons repeat after 1/3 s.

## What each test does

### 3-D Starfield (stars.c)
- **Origin:** Breakout's config-screen starfield, with fly mode always on.
- **Work per frame:** an 8×8 DMA clear, an update of every star, and one direct DMA for each star on screen.
- **Stars on screen:** only about 12% of the stars are in front of the viewer and inside the 90° view. The panel's second line shows how many were drawn.

### VMBalls (balls.c)
- **Origin:** the SDK sample VMBalls3 ("Aries3 Test"), with the `_CompatibilityMode(1)` call removed. The menu's Aries 3 switch replaces it.
- **Sprites:** 8 of them, each 16×16, made by `tools/mksprites.py`. Ball *i* uses sprite *i* % 8.
- **Drawing:** each sprite line is read into local memory, then each run of drawn pixels is written with one DMA. The background picture is copied 32 pixels at a time.
- **The picture** (remade 2026-12-10): `tools/mkbg.py` makes `bg_picture.raw` from `art/BGNEON.bmp`, the 800×600 source: `python tools/mkbg.py art/BGNEON.bmp bg_picture.raw art/bg_preview.png`. The picture fills the screen with its colours unchanged, and the caption is drawn at the final size.
  - **The old art:** `art/vmlogo_orig.raw` (2001) was the cause of the wrong colours, not `rgb2ycrcb`, which is within 2 levels of BT.601. Its colours were far too strong, its blacks were grey, the picture used only about 227×203 pixels, and the caption was already garbled. It also had a pink surround, which the first `mkbg.py` made black.
  - **Speed readings still compare:** the image has the same size, address and copy routine as before.
- **Memory experiments** (added 2026-12-09 for the second CD-RW run):
  - **Image order:** sprite.s now puts the card first. The card is at $80033660, almost all below $80080000, and the picture at $80087C60, above it.
  - **SYS backgrounds:** copy the image with DMA into `sys_area`, a static buffer in system RAM. The buffer starts 2 KB aligned at $80130000, and D-pad Left/Right slides the copy over 512 KB.
  - **SDRAM backgrounds:** copy the image once into main-bus SDRAM (`_MemAlloc(..., kMemSDRAM)`).
  - **Code copies:** `drawcopy.c` holds 8 identical copies of the background-copy routine, 512 bytes apart (`$80014800`–`$80015600`), so together they cover every position in MPE3's 4 KB instruction cache. drawcopy.o is built with `-fno-inline-functions`. At -O3, gcc 2.95 defers every function to the end of the file, which would put all the top-level `.align` statements before the code.
  - **The panel's third line:** shows SRC (the source address) and CODE n with its address.
- **Test card:** `tools/mktestcard.py` makes it: 75% bars, R/G/B/grey ramps and full colours. Its expected values are in `art/testcard.json`, and `art/testcard_preview.png` is the reference to compare the TV against.

### 4-MPE Quadrants (quad.c, quad_mpe.s)
**Which MPEs can run C:** only MPE3 and MPE0, and MPE0 only after `_MediaShutdownMPE()` (BIOS manual, MPERunThread).

| MPE | Quadrant | Colour | Runs |
|---|---|---|---|
| MPE0 | Top left | Red | C thread (`_MPERunThread`), or the assembly kernel if B is pressed |
| MPE1 | Top right | Green | Assembly kernel (`quad_mpe.s`, loaded with `StartMPE` as in the SDK `startmpe` sample) |
| MPE2 | Bottom left | Blue | Assembly kernel |
| MPE3 | Bottom right | Yellow | C, between reading the pad and drawing the labels |

**What each worker does:**
- **The box:** each worker fills a 320×160 box inside its 360×240 quadrant, over and over, with direct pixel DMAs. Each pass uses the next of 8 shades, so a working box flickers and you can see the fill sweep down it.
- **One DMA at a time:** every worker waits for each DMA to finish before it starts the next one, as the BIOS `_DMABiLinear` does.
- **Labels:** the label under each box shows passes per second and MB/s. A pass is 204,800 bytes.

**Restarting:** any change of setting stops every worker and starts them again. Leaving the test calls `_MediaInitMPE()` to give MPE0 back to the BIOS.

**Block sizes:** 4×4, 8×8, 64×1 and 16×16. 16×16 is 1 KB per transfer, which is over the BIOS manual's 256-byte guideline. If it misbehaves on the N501, that is worth knowing too.

### CPU and Cache (cpu.c)
- **Why:** on Aries 2, MPE3 runs C through a 4 KB instruction cache and a 3 KB data cache. That is all its local memory (BIOS manual §1.1.5; architecture manual p.14). Each miss is a DMA over the system bus. Nuance doesn't time the caches.
- **How it measures:** each row runs one small job for 30 fields and shows how many times per second it got done. The rows run in turn.

| Row | Job |
|---|---|
| REG LOOP | Register arithmetic only, no memory |
| DATA 1K–64K | One read per 32-byte line, cycling through 1, 2, 4, 8 or 64 KB |
| CODE NEAR | Calls to 8 tiny functions packed together |
| CODE FAR | Calls to 8 tiny functions 1 KB apart (8 KB in all, twice the cache) |
| DMA LOW / HIGH | 32-scalar `_DMALinear` reads from the lower / higher VMBalls image |
| DMA SDRAM | The same from a screen buffer in main-bus SDRAM |

- **Nuance (A2, single or threads, nuance-vidsync-test):**
  - REG LOOP 10.81 M/s.
  - Every DATA row 6.76 M/s.
  - CODE NEAR and FAR 8.59 M/s each.
  - Every DMA row 621 K/s (79.5 MB/s).
  - So Nuance has no cache effect and no difference between buses.
- **On the N501:** see "Test sheet 2" under Results.

## Results

There are two sets of results:
- **N501:** Stephen's readings on his real N501 (2026-12-09). The raw notes are in `DND-N501 vs Nuance.txt`. He looked for the counts where fps drops, rather than reading fps at fixed counts.
- **Nuance:** nuance-all (branch all-local), 2026-12-09.
  - `tools/run_n501.sh` reruns Nuance at the N501's counts and settings. These are the comparison tables.
  - `tools/run_matrix.sh` gives the older fixed-count tables at the end of this section.

The Nuance setups:
- **A2 single:** NUANCE_CHIP=2, one host thread.
- **A2 threads:** NUANCE_CHIP=2, NUANCE_THREADS=1 (`Aries 2 threads.bat`).
- **A3 threads:** NUANCE_CHIP=3. The program stays in Aries 2 mode unless the menu switch is used.
- **A2 no DMA time:** A2 threads with NUANCE_DMATIME=0 (fixed-count tables only).

### Summary
- **Nuance is about 2–3× too fast for the CPU-and-DMA work of the starfield and VMBalls.** All three Nuance setups agree to within 1 fps there, so neither threads nor the chip setting is the cause.
- **Nuance's `_VidSync(0)` never waits.** The BIOS manual says it waits for the next vblank unless one has happened since the last `_VidConfig` / `_VidChangeBase` / `_VidChangeScroll`. SpeedTest calls it straight after showing a new frame, so the N501 always waits. A frame slightly over one field therefore takes 2 fields on the N501 (a steady 30 fps), but only about 1.3 in Nuance (44–50 fps). The cause is in `src/video.cpp` `VidSync()`, which only waits when n > 0. That holds on all-local too.
- **The test card is much slower than the picture on the N501, but not in Nuance.** It is the same copy routine and the same size. Copying the card alone takes more than one field. Only the data and its address differ: the picture sits almost entirely below $80080000 in system-bus RAM, and the card entirely above.
- **The N501's DMA tops out at about 124–139 MB/s across all MPEs**, depending on the block shape. It is full from 2 MPEs on, and then C and asm are equal. Nuance has no ceiling: about 2 GB/s single-threaded, and 54–440 MB/s with threads, unevenly split.
- **The assembly kernel runs at about the C/BIOS path's speed on the N501.** Single-threaded, Nuance runs it 3–47× too fast. With threads it is 2–4× too slow at 4×4 and 8×8, and about right at 64×1 and 16×16.
- **The C/BIOS path with one MPE at 8×8 is close:** 540 passes/s on the N501 against 654 in Nuance.

### N501 readings (Stephen, 2026-12-09)

#### 3-D Starfield, speed 72

| Point | Not turning | Turning |
|---|---|---|
| Steady 60 fps up to | 3550 stars (about 400 drawn) | 2500 stars |
| Steady 30 fps from | 4800 stars (about 530 drawn) | 3250 stars |
| Steady 20 fps from | 10750 stars (about 1230 drawn) | 7550 stars (the notes say 30; almost certainly 20) |

#### VMBalls

| Background | 60 fps holds up to | First dips | Steady 30 fps at | Starts dipping to 3 fields (low 27) at |
|---|---|---|---|---|
| Black | 77 | 78 (low 58), 79 (low 55) | 100 | 194 |
| Picture | 11 | 12 (low 55) | 31 | 126 |
| Test card | never: 30 fps even with 1 ball | – | 27 | 28 |

#### 4-MPE Quadrants: passes/s (MB/s)

A pass is 204,800 bytes.

| Setting | 4×4 | 8×8 | 64×1 | 16×16 |
|---|---|---|---|---|
| 1 MPE (MPE3, yellow) | 272 (54.8–55.7) | 540 (109.5–110.3) | 603 (122.2–123.4; the notes say 12.2, a typo) | 553 (112.4–113.6) |
| 2 MPEs, MPE0 asm: red / yellow | 363 / 260 (74.5 / 53.2) | 340 / 267 (69.4 / 54.6) | 376 / 296 (77.0 / 60.6) | 350 / 270 (71.2 / 55.2) |
| 2 MPEs, MPE0 C: red / yellow | 296 / 268 (60.6 / 54.8) | not recorded | not recorded | not recorded |
| 3 or 4 MPEs, highest total MB/s | 139.2 | 124.1 | 137.4 | 126.7 |
| 4 MPEs, MPE0 asm (MPE0 / 1 / 2 / 3) | 177 / 177 / 177 / 149 | not recorded | not recorded | not recorded |
| 4 MPEs, MPE0 C (MPE0 / 1 / 2 / 3) | 171 / 179 / 179 / 149 | not recorded | not recorded | not recorded |

The rows marked "not recorded" were filled in on the second run (`N501_TEST_SHEET.md`), below.

### Second N501 run (Stephen, test sheet, 2026-12-09)

The same NUON.CD as the first run. The filled-in sheet is `N501_TEST_SHEET.md`. The Nuance figures here come from the same settings in nuance-all, A2 threads. With the `_VidSync(0)` fix the starfield and VMBalls fps are the same, except where noted.

#### 4-MPE Quadrants: passes/s per MPE on the N501

| Setting | 4×4 | 8×8 | 64×1 | 16×16 |
|---|---|---|---|---|
| 2 MPEs C: red / yellow | 296 / 268 | 332 / 272 | 369 / 301 | 345 / 275 |
| 3 MPEs C: red / green / yellow | 227 / 250 / 197 | 211 / 215 / 178 | 235 / 238 / 198 | 219 / 223 / 177 |
| 3 MPEs asm: red / green / yellow | 242 / 242 / 196 | 215 / 213 / 178 | 236 / 236 / 197 | 221 / 222 / 177 |
| 4 MPEs C: red / green / blue / yellow | 171 / 179 / 179 / 149 | 142 / 144 / 143 / 177 | 157 / 158 / 158 / 196 | 147 / 148 / 148 / 175 |
| 4 MPEs asm: red / green / blue / yellow | 177 / 177 / 177 / 149 | 142 / 142 / 143 / 177 | 158 / 158 / 158 / 196 | 148 / 148 / 148 / 176 |

#### Total MB/s: N501 / Nuance

| Setting | 4×4 | 8×8 | 64×1 | 16×16 |
|---|---|---|---|---|
| 1 MPE (first run) | 55.7 / 63 | 110.6 / 134 | 123.5 / 131 | 113.3 / 186 |
| 2 MPEs, MPE0 C | 115.5 / 84 | 123.7 / 267 | 137.2 / 261 | 127.0 / 372 |
| 3 MPEs, MPE0 C | 138.0 / 74 | 123.7 / 216 | 137.4 / 265 | 126.8 / 440 |
| 3 MPEs, MPE0 asm | 139.3 / 54 | 124.1 / 139 | 137.0 / 188 | 127.0 / 245 |
| 4 MPEs, MPE0 C | 138.9 / 69 | 124.1 / 207 | 137.0 / 252 | 126.6 / 424 |
| 4 MPEs, MPE0 asm | 139.3 / 56 | 123.7 / 137 | 137.2 / 203 | 127.0 / 241 |

What the N501 shows:
- **The bus is full from 2 MPEs on** (from 3 at 4×4). After that, adding MPEs only splits the same total between them. The total depends on the block shape, not on the MPE count or whether MPE0 runs C or asm:
  - 4×4: about 139 MB/s;
  - 8×8: about 124 MB/s;
  - 64×1: about 137 MB/s;
  - 16×16: about 127 MB/s.
- **Block shape:** 64×1 (one line per DMA) moves the most, and 8×8 the least. 4×4 needs 4× the DMAs of 8×8 but still gets more through once enough MPEs share the work. So the cost is in how the block lands in the memory, not in the number of DMAs.
- **C and asm are equal** once the bus is full. With 2 MPEs, the bus isn't full at 4×4 yet, so asm on MPE0 gets 363 against C's 296.
- **The split:** at 8×8 and up with 4 MPEs, MPE3 (yellow) gets more than the others: 177 against 142. At 4×4 it gets less: 149 against 177.
- **One MPE alone** gets about 90% of the full bus at 8×8 and up.
- **Nuance** isn't close in either direction. With threads, its totals vary from 54 to 440 MB/s depending on the block size and on C or asm, and they don't level off. Its per-MPE split is very uneven: with 4 MPEs at 8×8 C, it gives 432 / 90 / 58 / 433 where the N501 gives 142 / 144 / 143 / 177.

#### 3-D Starfield, not turning, speed 48: fps (LOW)

| Stars | Drawn | N501 | Nuance | Nuance with the `_VidSync(0)` fix |
|---|---|---|---|---|
| 1000 | 130 | 60 | 60 | 60 |
| 2000 | 220 | 60 | 60 | 60 |
| 3000 | 350 | 60 | 60 | 60 |
| 4000 | 450 | 43 (40) | 60 | 60 |
| 5000 | 590 | 30 | 60 | 60 |
| 6000 | 690 | 30 | 60 | 60 |
| 8000 | 900 | 30 | 60 | 60 |
| 10000 | 1150 | 21 (20) | 53 | 30 |

The N501 loses 60 fps between 3000 and 4000 stars; Nuance loses it between 8000 and 10000. That is about 2.5× too fast, the same as the first run's estimate.

#### VMBalls: fps (LOW)

| Balls | N501 picture | N501 card | N501 black | Nuance, all three |
|---|---|---|---|---|
| 1 | 60 | 30 | 60 | 60 |
| 10 | 60 | 30 | 60 | 60 |
| 20 | 37 (32) | 30 | 60 | 60 |
| 50 | 30 | 20 | 60 | 60 |

The card shows FLD 2 all the time with 1 ball. So **copying the card alone takes more than one field (16.7 ms) on the N501**, while the picture copy plus 11 balls fits in one. It is the same routine and the same 2880 pairs of DMAs. The only differences are the data and where it sits:
- The picture (`_bg_picture`) spans $8002F9A0–$80083FA0, almost all below $80080000 (512 KB into system-bus RAM).
- The card (`_bg_card`) spans $80083FA0–$800D85A0, all above it.
- Both start 32 bytes into a 128-byte boundary, so the alignment is the same.

### Test sheet 2: memory and cache (Stephen, 2026-12-10)

The filled-in form is `N501_TEST_SHEET_2.md`. Cycles below are at 54 MHz (N501) or packets (Nuance, which counts one cycle per packet).

#### CPU and cache, per job

| Row | N501 per second | N501 cycles | Nuance cycles | N501 / Nuance time |
|---|---|---|---|---|
| REG LOOP (per iteration) | 9,576,000 | 5.6 | 5.0 | 1.13 |
| DATA 1K / 2K (per read) | 5.2 / 5.1 M | 10.3 / 10.7 | 8.0 | 1.3 |
| DATA 4K / 8K / 64K | 0.91 / 0.85 / 0.85 M | 60 / 64 / 64 | 8.0 | 7.5–8 |
| CODE NEAR (per call) | 4,465,664 | 12.1 | 6.3 | 1.9 |
| CODE FAR | 670,720 | 80.5 | 6.3 | 12.8 |
| DMA LOW / HIGH (32-long `_DMALinear`) | 345,800 | 156 | 87 | 1.8 |
| DMA SDRAM | 446,760 | 121 | 87 | 1.4 |

What it shows:
- **Plain instructions are nearly right in Nuance:** about 13% more cycles on the N501, from pipeline stalls Nuance doesn't model.
- **A data-cache miss costs about 53 cycles (1 µs).** From 4 KB up every read misses; 1 and 2 KB fit.
- **An instruction-cache miss costs about 65 cycles.** CODE FAR misses on every call.
- **A BIOS DMA from system RAM takes 1.8× Nuance's fixed charge (40 + 1 per long); one from SDRAM 1.4×.** Nuance's BIOS DMA calls are not in its bus-time model at all.
- **Nuance models none of the caches,** so C code on MPE3 runs 2–3× too fast wherever it misses: the starfield and VMBalls.

#### VMBalls
- **Address doesn't matter within system RAM.** Card and picture swapped places and both hold 9 balls. Sliding the SYS copy over 512 KB changed nothing.
- **SDRAM backgrounds hold twice the balls** (18 against 9). That matches the DMA rows: system RAM is the slow bus.
- **The old card slowness is gone in this build.** The card (now low) and the picture (now high) are equal. Since the address is ruled out, the most likely cause was code placement, as with copy 7 below: this build moved the code (cpu.c and drawcopy.c were added). The picture also dropped from 11 to 9 balls.
- **Code placement is confirmed.** Copies 0–6 of the copy routine hold 18 balls. Copy 7 ($80015600) drops to 30 fps even at 1 ball: it shares instruction-cache lines with something else hot (probably a BIOS routine it calls, or the sprite loop), and they keep evicting each other. That's the effect Stephen saw in Breakout.

#### Why Nuance differs, and what can be fixed

The fixes below were committed to all-local on 2026-12-11. They aren't in upstream Nuance.

| Cause | Effect | Fixable? |
|---|---|---|
| Threads mode: every BIOS call stops all the other MPE threads | `_MPEWait` loops (WarpTest 4.5× slow); C `_DMABiLinear` calls freeze the asm MPEs (quad test, asm slow with threads) | **Fixed** 2026-12-10: `MPEReadRegister`, `_DMALinear` and `_DMABiLinear` no longer stop the world. WarpTest within 10% |
| `_VidSync(0)` never waited | 44–50 fps where the N501 locks to 30 | **Fixed** 2026-12-09 |
| No caches modelled for MPE3 | C code 2–3× too fast; no code-placement effects | **Instruction cache: done** 2026-12-10 (CODE FAR 676K/s, N501 671K). **Data cache: only for measuring** (`NUANCE_CACHE=3` interprets MPE3's code, too slow for games). Doing it properly needs hooks in the JIT's emitted loads and stores |
| BIOS is high-level: its code takes no cache lines | Conflicts like copy 7 can't happen | **Done for the two DMA calls** 2026-12-10: `_DMALinear` and `_DMABiLinear` now take the cache lines they use on the N501, and copy 7 drops to 30 fps as it does there. Exact matches with a real disc's BIOS layout aren't guaranteed |
| BIOS DMA calls charge a fixed guess and skip the bus model | No bus ceiling for C code; system RAM vs SDRAM equal | **Fixed** 2026-12-10: fitted bus costs and a fair-share model of the bus ceiling |
| One cycle per packet, no stalls | 3–18% fast everywhere (WarpTest, REG LOOP) | **Roughly.** Load-use and multiply latencies could be added; it's a small gain |

#### With the timing model (all-local test build, 2026-12-10, A2 threads)

`run_n501.sh a2threads`, all 7 tests OK. Where each test loses 60 fps:

| Test | N501 | nuance-all | Timing model |
|---|---|---|---|
| Starfield, turning | 2500–3250 stars | about 7300 | 3550–4800 (49 fps at 4800) |
| Starfield, not turning | 3550–4800 | about 9000 | 4800–7550 (53 fps at 7550) |
| VMBalls, picture | 12–31 balls | about 100 | 28–31 (30 fps from 77) |
| VMBalls, black | 79–100 | about 150 | 100–126 |
| 4 MPEs asm, 4×4 | 177 / 177 / 177 / 149 | 17 / 53 / 53 / 292 | 171 / 171 / 171 / 135 |
| 4 MPEs C, 4×4 | 171 / 179 / 179 / 149 | 195 / 54 / 21 / 198 | 141 / 184 / 184 / 141 |

- **The quad test now matches,** both the per-MPE shares and the bus ceiling.
- **The starfield and VMBalls are 1.3–1.5× fast,** against 2–3× before. What's left is mostly the data cache (not timed in the default mode) and pipeline stalls.
- **Copy 7's collapse didn't happen in this build,** because Nuance's BIOS took no cache lines.

**Later the same day** the BIOS DMA calls were given their cache lines, and the instruction cache was set up as on the N501 (64-byte blocks). Copy 7 then dropped to 30 fps from 1 ball, as on the N501. In Stephen's test of that build, SpeedTest and WarpTest ran within a few percent of the N501, still slightly fast. The table above wasn't rerun.

### N501 against Nuance

#### 3-D Starfield, speed 72: fps

| Stars | N501 | A2 single | A2 threads | A3 threads |
|---|---|---|---|---|
| Turning, 2500 | 60 | 60 | 60 | 60 |
| Turning, 3250 | 30 | 60 | 60 | 60 |
| Turning, 4800 | 30 | 60 | 60 | 60 |
| Turning, 7550 | 20 | 58 | 59 | 58 |
| Turning, 10750 | 20 or less | 44 | 44 | 43 |
| Not turning, 3550 | 60 | 60 | 60 | 60 |
| Not turning, 4800 | 30 | 60 | 60 | 60 |
| Not turning, 7550 | 30 | 60 | 60 | 60 |
| Not turning, 10750 | 20 | 50 | 50 | 50 |

- **Where 60 fps is lost:** turning, at about 2500–3250 stars on the N501 against about 7300 in Nuance, so Nuance is about 2.5× too fast. Not turning, 3550–4800 against about 9000.
- **Scripted turning:** the Nuance runs turn steadily (stick x = 40, `TEST_TURN`). Stephen's turning on the N501 was by hand.

#### VMBalls: fps

All three Nuance setups gave the same fps to within 1, so they share one column.

| Balls | N501 black | Nuance black | N501 picture | Nuance picture | N501 card | Nuance card |
|---|---|---|---|---|---|---|
| 1 | 60 | 60 | 60 | 60 | 30 | 60 |
| 11 | 60 | 60 | 60 | 60 | 30 | 60 |
| 12 | 60 | 60 | 55–60 | 60 | 30 | 60 |
| 27 | 60 | 60 | 30–60 | 60 | 30 | 60 |
| 28 | 60 | 60 | 30–60 | 60 | 27–30 | 60 |
| 31 | 60 | 60 | 30 | 60 | under 30 | 60 |
| 77 | 60 | 60 | 30 | 60 | under 30 | 60 |
| 79 | 55–60 | 60 | 30 | 60 | under 30 | 60 |
| 100 | 30 | 60 | 30 | 57 | under 30 | 56 |
| 126 | 30 | 60 | 27–30 | 50 | under 30 | 50 |
| 194 | 27–30 | 47 | under 30 | 37 | under 30 | 38 |

The frame's budget, counted in balls:
- **Black:** 77 balls on the N501. Nuance manages about 150 (194 × 47/60), so it is about 2× too fast for sprites.
- **The picture copy:** it costs about 66 balls on the N501 (77 − 11) and about 57 in Nuance (150 − 95). Counted in time, it is about 2.3× slower on the N501. That is a little more than the sprites, so reading the picture from system-bus RAM may cost the N501 a little extra. It is not the main gap.
- **The card copy:** more than 76 balls on the N501, so at least about 10 balls more than the picture. In Nuance the two cost the same.

#### 4-MPE Quadrants: passes/s

Nuance figures are the last once-a-second reading of each 4 s step.

| Setting | N501 | A2 single | A2 threads | A3 threads |
|---|---|---|---|---|
| 1 MPE, 4×4 | 272 | 310 | 310 | 310 |
| 1 MPE, 8×8 | 540 | 655 | 654 | 654 |
| 1 MPE, 64×1 | 603 | 640 | 640 | 639 |
| 1 MPE, 16×16 | 553 | 908 | 907 | 908 |
| 2 MPEs C, 4×4 (MPE0 / MPE3) | 296 / 268 | 305 / 310 | 231 / 234 | 262 / 265 |
| 2 MPEs C, 8×8 | – | 652 / 655 | 651 / 654 | 652 / 655 |
| 2 MPEs C, 64×1 | – | 638 / 639 | 638 / 639 | 638 / 639 |
| 2 MPEs C, 16×16 | – | 909 / 907 | 910 / 908 | 909 / 907 |
| 2 MPEs asm, 4×4 (MPE0 / MPE3) | 363 / 260 | 1051 / 310 | 105 / 293 | 84 / 235 |
| 2 MPEs asm, 8×8 | 340 / 267 | 4177 / 654 | 187 / 564 | 179 / 543 |
| 2 MPEs asm, 64×1 | 376 / 296 | 3961 / 639 | 514 / 604 | 459 / 540 |
| 2 MPEs asm, 16×16 | 350 / 270 | 16517 / 908 | 359 / 889 | 366 / 907 |
| 4 MPEs C, 4×4 (MPE0 / 1 / 2 / 3) | 171 / 179 / 179 / 149 | 305 / 1048 / 1048 / 309 | 195 / 54 / 21 / 198 | 157 / 39 / 21 / 158 |
| 4 MPEs asm, 4×4 | 177 / 177 / 177 / 149 | 984 / 984 / 984 / 310 | 17 / 53 / 53 / 292 | 18 / 40 / 40 / 235 |
| 4 MPEs C, 8×8 | – | 652 / 4182 / 4183 / 655 | 531 / 121 / 62 / 533 | 475 / 100 / 63 / 476 |
| 4 MPEs C, 64×1 | – | 638 / 3959 / 3959 / 639 | 579 / 417 / 111 / 580 | 502 / 325 / 124 / 502 |
| 4 MPEs C, 16×16 | – | 911 / 14245 / 14245 / 908 | 908 / 203 / 171 / 906 | 909 / 191 / 185 / 907 |

Total MB/s with 3 or 4 MPEs (the highest the N501 showed, against 4 MPEs C in Nuance):

| Block | N501 | A2 single | A2 threads | A3 threads |
|---|---|---|---|---|
| 4×4 | 139.2 | 555 | 96 | 77 |
| 8×8 | 124.1 | 1981 | 255 | 228 |
| 64×1 | 137.4 | 1883 | 346 | 298 |
| 16×16 | 126.7 | 6207 | 448 | 449 |

What this shows:
- **One MPE, C/BIOS path:** Nuance is 5–20% fast at 4×4, 8×8 and 64×1, but 64% fast at 16×16. On the N501, 16×16 (1 KB per DMA) is no faster than 8×8, because one MPE already reaches about 110–123 MB/s, close to the bus ceiling.
- **The bus ceiling:** the N501 shares about 125–139 MB/s between all the MPEs. With 4 MPEs at 4×4, each gets about 177 passes/s (MPE3 149, as it also draws the labels and reads the pad). Nuance single-threaded lets every MPE run at full speed at once.
- **The assembly kernel:** on the N501 it is about 1.3× the C path (340 vs 267 at 8×8), which makes sense, as it skips the BIOS call. In Nuance it is 3–18× the C path single-threaded, but 0.3–0.9× with threads. Polling `mdmactl` is mistimed both ways.

#### Nuance at fixed counts (tools/run_matrix.sh)

#### 3-D Starfield (speed 48, turning): fps

| Stars | A2 single | A2 threads | A3 threads | A2 no DMA time |
|---|---|---|---|---|
| 1000–6000 | 60 | 60 | 60 | 60 
| 8000 | 56 | 56 | 56 | 56 
| 10000 | 47 | 47 | 47 | 47 
| 12000 | 40 | 40 | 40 | 40 
| 16000 | 31 | 31 | 30 | 31 
| 20000 | 25 | 26 | 25 | 26 

#### VMBalls: fps, picture background / black background

| Balls | A2 single | A2 threads | A3 threads | A2 no DMA time |
|---|---|---|---|---|
| 0 | 60 / 60 | 60 / 60 | 60 / 60 | 60 / 60 
| 25–70 | 60 / 60 | 60 / 60 | 60 / 60 | 60 / 60 
| 100 | 57 / 60 | 57 / 60 | 57 / 60 | 56 / 60 
| 155 | 43 / 57 | 43 / 56 | 43 / 56 | 43 / 56 
| 200 | 37 / 46 | 37 / 45 | 37 / 46 | 37 / 45 
| 300 | 28 / 32 | 28 / 32 | 28 / 32 | 27 / 32 
| 500 | 18 / 20 | 18 / 20 | 18 / 20 | 18 / 20 

The test card background gives the same fps as the picture, because it is the same copy. Measured from a 0-ball frame dump in Nuance, every one of the 79 patches came out within 3/255 of the expected RGB. So the conversion chain (rgb2ycrcb, the frame buffer, ycc2png) is right, and any colour difference on the TV comes from the display side.

#### 4-MPE Quadrants: passes per second, MPE0 / MPE1 / MPE2 / MPE3

One reading from the middle of each 4 s step. A pass is 204,800 bytes, so 100 passes/s is 20.5 MB/s.

| Setting | A2 single | A2 threads | A3 threads | A2 no DMA time |
|---|---|---|---|---|
| 1 MPE, 8×8 | – / – / – / 654 | – / – / – / 654 | – / – / – / 656 | – / – / – / 656 
| 2 MPEs, 8×8 | 651 / – / – / 655 | 651 / – / – / 654 | 652 / – / – / 656 | 652 / – / – / 656 
| 3 MPEs, 8×8 | 651 / 4178 / – / 655 | 538 / 178 / – / 540 | 487 / 162 / – / 489 | 619 / 3974 / – / 623 
| 4 MPEs, 8×8 | 653 / 4081 / 4081 / 656 | 468 / 99 / 62 / 469 | 439 / 93 / 57 / 440 | 487 / 3123 / 3123 / 489 
| 4 MPEs, 4×4 | 306 / 1046 / 1046 / 310 | 155 / 37 / 22 / 157 | 158 / 35 / 24 / 160 | 162 / 557 / 557 / 164 
| 4 MPEs, 64×1 | 639 / 3859 / 3859 / 641 | 521 / 350 / 117 / 522 | 476 / 244 / 181 / 477 | 568 / 3527 / 3526 / 569 
| 4 MPEs, 16×16 | 910 / 12841 / 12840 / 909 | 892 / 213 / 155 / 889 | 897 / 195 / 174 / 896 | 589 / 10684 / 10685 / 587 
| 4 MPEs, 8×8, MPE0 asm | 2939 / 2939 / 2939 / 650 | 53 / 79 / 76 / 581 | 42 / 71 / 67 / 504 | 3269 / 3269 / 3269 / 512

What these older runs showed:
- **The C/BIOS path** (`_DMABiLinear`, used by MPE0 in C and by MPE3) gives about 650 passes/s at 8×8 in every setup. With threads it drops a little as more MPEs work.
- **The assembly kernel's speed depends on the setup:** about 4000 passes/s single-threaded, 60–180 with threads, and 3000–4000 with threads and no DMA timing.
- **Equal counts** for MPE0/1/2 in single-thread mode (2939 / 2939 / 2939) come from the round-robin scheduler, not from the hardware.
- **Scripted runs ignore the pad**, because Nuance reads the PC's controller even on the hidden desktop. The A2-threads column is from the clean re-run.

## Clearing the screen: what the readings mean (2026-12-29)

The SDK samples clear the screen with 8×8 direct DMA fills, and so does `clear_screen()` in common.c. The quad test uses the same fills, so its one-MPE N501 readings (603 passes/s at 64×1, and so on, 204,800 bytes a pass) scale to a full 360×240, 32-bit clear (345,600 bytes). These times are calculated, not measured:

| Block | Passes/s | MB/s | Full clear | Bytes per DMA |
|---|---|---|---|---|
| 8×8 | 540 | 110.6 | 3.12 ms | 256 |
| 16×16 | 553 | 113.3 | 3.05 ms | 1024 (over the limit) |
| 64×1 | 603 | 123.5 | 2.80 ms | 256 |

- **Limit:** the BIOS manual (4.2) allows at most 256 bytes per `_DMABiLinear`. Longer transfers can hurt interrupt latency and I/O. A single DMA for the whole screen works, but locks out audio and everyone else on the bus.
- **Cost of a block:** an 8×8 call takes about 125 cycles at 54 MHz, and its data 64 cycles at the 216 MB/s peak. The rest is the BIOS call, arbitration, the command fetch and waiting for the DMA to end.
- **64×1 strips** are the best shape within the limit. 360 pixels take five 64s and a 40 per line, so 1440 calls against 1350; the gain comes from the shape, not from fewer calls. The 40-wide strips weren't measured, so the real clear may be slightly slower than the table.
- **More MPEs** don't clear much faster, because the bus tops out at about 125–139 MB/s. Clearing on another MPE does free MPE3 for about 3 ms a frame.
- **At 16 bits per pixel** an 8×8 block is only 128 bytes, so 16×8 fits the limit and halves the calls (not measured).
- **Not tried yet:** a 64×1 `clear_screen()` hasn't been built or timed on the N501. SpeedTest keeps 8×8, so that its results stay comparable.

```c
for (y = 0; y < high; y++)
    for (x = 0; x < wide; x += w)
    {
        w = wide - x;
        if (w > 64)
            w = 64;             // 64 pixels * 4 bytes = the 256 byte limit
        _DMABiLinear(flags | DMA_DIRECT_BIT, base, (w << 16) | x, (1 << 16) | y, (void *)color);
    }
```

## Open questions

The causes found so far, and whether each can be fixed, are in the table "Why Nuance differs, and what can be fixed" under Test sheet 2.

These were for the Nuance timing work on all-local. The timing model of 2026-12-10 has since dealt with the overall speed, the bus ceiling and `mdmactl` polling; the notes below describe Nuance before it.
- **`_VidSync(0)`:** fixed in a test build, 2026-12-09.
  - **The change:** all-local `src/video.cpp` `VidSync()`, committed 2026-12-11. It now waits one field when no vblank has happened since the last config call. Nuance already recorded that field, in `LAST_VIDEO_CONFIG_FIELD_COUNTER_ADDRESS`.
  - **Results:** with `run_n501.sh` (A2 single and threads), Nuance now locks to steady rates like the N501. It gives 30 fps at 10750 stars, at 126 balls on the picture and card, and at 194 on black. Before, it gave 44–50.
  - **VLM-2:** unchanged with audio out on (the shim polls `_VidSync(0)`). In 45 s, the frames shown, the audio pushes and the frame dumps were the same as nuance-all.
  - **Games:** Breakout also calls `_VidSync(0)`, so its pacing in Nuance changes to match hardware. Stephen played the retail games through on 2026-12-11 with no slowdown.
- **Overall MPE speed:** the starfield and VMBalls run 2–3× too fast in every setup. One possible cause is that cache misses or main-bus reads and writes cost too little. To find out which, the next step is to time a pure-CPU loop (no DMA) on the N501.
- **The DMA bus ceiling:** about 125–139 MB/s shared on the N501. Nuance has none.
- **Assembly kernel polling `mdmactl`:** far too fast single-threaded, and too slow with threads at the small block sizes.
- **The test card is slower than the picture on the N501:** answered by test sheet 2. Not the address; most likely code placement (see "Test sheet 2").
- **Code placement (Stephen's Breakout observation):** on the N501, reordering C code and recompiling sometimes cost a lot of frame rate. The 4 KB instruction cache would explain it. A hot loop and the BIOS routines it calls (BIOS RAM code is at $80760000+) can map to the same cache lines and keep evicting each other. VMBalls' 8 code copies and the CPU test's CODE NEAR/FAR rows test this.
- **VMBalls 70 vs 155:** answered for SpeedTest. On the N501 the picture background holds 60 fps with only 11 balls, and black holds it with 77. Both nuance-all (70+) and the old nuance-aries2 (155) were too fast. The stock VMBalls3 sample itself hasn't been timed on the N501.
