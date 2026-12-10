# N501 test sheet: figures for the next hardware run

This uses the same SpeedTest build as last time (NUON.CD of 2026-12-09, 938,036 bytes). The panel and controls haven't changed.

How to read the numbers:
- **Starfield and VMBalls:** after each change, wait about 5 seconds. Then write down FPS and LOW. LOW only appears from 2 s after a change.
- **4-MPE test:** write down the PASSES figure under each box once it has settled.

## 1. 4-MPE Quadrants: the missing rows (most important)

The test starts with 4 MPEs, 8×8, MPE0 in C.
- **A** cycles the MPE count: 4 → 1 → 2 → 3 → 4.
- **C-Up / C-Down** change the block size.
- **B** switches MPE0 between C and asm.

Box colours: red = MPE0, green = MPE1, blue = MPE2, yellow = MPE3.

### 2 MPEs, MPE0 in C (the 4×4 row is from last time)

| Block | Red | Yellow |
|---|---|---|
| 4×4 | 296 | 268 |
| 8×8 | 332 | 272 |
| 64×1 | 369 | 301 |
| 16×16 | 345 | 275 |

### 3 MPEs, MPE0 in C

| Block | Red | Green | Yellow |
|---|---|---|---|
| 4×4 | 227 | 250 | 197 |
| 8×8 | 211 | 215 | 178 |
| 64×1 | 235 | 238 | 198 |
| 16×16 | 219 | 223 | 177 |

### 3 MPEs, MPE0 in asm

| Block | Red | Green | Yellow |
|---|---|---|---|
| 4×4 | 242 | 242 | 196 |
| 8×8 | 215 | 213 | 178 |
| 64×1 | 236 | 236 | 197 |
| 16×16 | 221 | 222 | 177 |

### 4 MPEs, MPE0 in C (the 4×4 row is from last time)

| Block | Red | Green | Blue | Yellow |
|---|---|---|---|---|
| 4×4 | 171 | 179 | 179 | 149 |
| 8×8 | 142 | 144 | 143 | 177 |
| 64×1 | 157 | 158 | 158 | 196 |
| 16×16 | 147 | 148 | 148 | 175 |

### 4 MPEs, MPE0 in asm (the 4×4 row is from last time)

| Block | Red | Green | Blue | Yellow |
|---|---|---|---|---|
| 4×4 | 177 | 177 | 177 | 149 |
| 8×8 | 142 | 142 | 143 | 177 |
| 64×1 | 158 | 158 | 158 | 196 |
| 16×16 | 148 | 148 | 148 | 176 |

## 2. Starfield at fixed counts, no turning

Don't touch the stick or A/B, so the speed stays at 48 (the panel shows SPEED). The test starts at 1000 stars; **R** adds 1000 and **C-Up** adds 50. Nuance has an exact match for every reading here.

| Stars | FPS | LOW | DRAWN (2nd line) |
|---|---|---|---|
| 1000 | 60 | 60 | 130 |
| 2000 | 60 | 60 | 220 |
| 3000 | 60 | 60 | 350 |
| 4000 | 43 | 40 | 450 |
| 5000 | 30 | 30 | 590 |
| 6000 | 30 | 30 | 690 |
| 8000 | 30 | 30 | 900 |
| 10000 | 21 | 20 | 1150 |

## 3. VMBalls: the test card against the picture

This is to pin down why the card is slower. The test starts at 10 balls on the picture.
- **B** cycles picture → card → black.
- **C-Up / C-Down** change the count by 1.
- **R / L** change it by 10.

| Balls | Picture FPS / LOW | Card FPS / LOW | Black FPS / LOW |
|---|---|---|---|
| 1 |  60 / 60 | 30 / 30 | 60 / 60 |
| 10 | 60 / 60 | 30 / 30 | 60 / 60 |
| 20 | 37 / 32 | 30 / 30 | 60 / 60 |
| 50 | 30 / 30 | 20 / 20 | 60 / 60 |

One more check on the card at 1 ball: does the panel show **FLD 2** all the time, or does it flick between 1 and 2?

FLD on card at 1 ball: __2____

## 4. Notes

Write down anything odd here: flicker, a quadrant that stops changing, the screen jumping, and so on.

The MPE test had some flicker, but you can tell the MPEs were running flat out and not attempting to synch to the 60Hz display so this is to be expected.