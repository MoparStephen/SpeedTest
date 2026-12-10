# N501 test sheet 2: memory and cache experiments

This uses the new build: NUON.CD of 2026-12-09, **954,228 bytes**. Check the size before you burn it.

What's new in it:
- **CPU AND CACHE**, a new menu item (4th).
- **More VMBalls backgrounds.**
- **VMBalls picks one of 8 identical copies of the background-copy routine.**
- **The test card and picture have swapped places in memory.** The card is now at $80033660, below $80080000, and the picture at $80087C60, above it.

How to read the numbers: after each change, wait about 5 seconds. Then write down FPS and LOW (LOW appears 2 s after a change).

## 1. CPU AND CACHE (most important)

Start the test and leave it running. It measures one row every half second, in turn. The white row is the one being measured. After about 15 seconds, write down every row. If a row's figure changes from cycle to cycle, write down roughly where it settles.

The Nuance column is from Nuance (Aries 2, threads), so you can see what to expect. In Nuance the data and code rows all come out the same, because Nuance doesn't model the caches. On the N501 they shouldn't.

| Row | N501 | Nuance |
|---|---|---|
| REG LOOP | 9,576,000 | 10,810,000 |
| DATA 1K | 5,232,500 | 6,760,000 |
| DATA 2K | 5,064,704 | 6,760,000 |
| DATA 4K | 907,264 | 6,760,000 |
| DATA 8K | 847,872 | 6,760,000 |
| DATA 64K | 845,824 | 6,760,000 |
| CODE NEAR | 4,465,664 | 8,590,000 |
| CODE FAR | 670,720 | 8,590,000 |
| DMA LOW | 345,780 | 621,000 |
| DMA HIGH | 345,960 | 621,000 |
| DMA SDRAM | 446,760 | 621,000 |

Addresses on the cyan line at the bottom: LOW __80033660______ HIGH __80087C60______

## 2. VMBalls: each background's limit

- **B** cycles the backgrounds: PICTURE → TEST CARD → BLACK → PICTURE SYS → CARD SYS → PICTURE SDRAM → CARD SDRAM.
- **C-Up / C-Down** change the ball count by 1; **R / L** change it by 10.
- Leave the D-pad and C-Left / C-Right alone in this section. The panel's 3rd line should read **CODE 0**, and SRC should be 80130000 for the SYS backgrounds.

For each background:
1. Write down FPS / LOW at 1 ball.
2. Find the highest ball count that still holds a steady 60 (LOW 60). If it isn't 60 even at 1 ball, write 0.

| Background | SRC (panel) | FPS / LOW at 1 ball | Highest count at 60 |
|---|---|---|---|
| PICTURE (now high) | 80087C60 | 60 / 60 | 9 |
| TEST CARD (now low) | 80033660 | 60 / 60 | 9 |
| BLACK | -------- | 60 / 60 | 63 |
| PICTURE SYS | 80130000 | 60 / 60 | 9 |
| CARD SYS | 80130000 | 60 / 60 | 9 |
| PICTURE SDRAM | 400A9000 | 60 / 60 | 18 |
| CARD SDRAM | 400FD800 | 60 / 60 | 18 |

How to read it:
- **NO The card is fast now and the picture slow:** the address is the cause.
- **NO The card is still slow everywhere:** it's something about the card image itself. That would be very surprising.
- **YES The SDRAM rows are much faster:** big images belong in main-bus RAM.

## 3. VMBalls: sliding the system RAM copy

Select **CARD SYS** with B. Set the ball count to the "highest count at 60" you found for CARD SYS in section 2. If that was 0, use 1 ball.

**D-pad Right** moves the copy 32 KB further on (SRC goes up by 8000). After each press, write down FPS / LOW.

| SRC | FPS / LOW | | SRC | FPS / LOW |
|---|---|---|---|---|
| 80130000 | 60 / 60 | | 80170000 | 60 / 60 |
| 80138000 | 60 / 60 | | 80178000 | 60 / 60 |
| 80140000 | 60 / 60 | | 80180000 | 60 / 60 |
| 80148000 | 60 / 60 | | 80188000 | 60 / 60 |
| 80150000 | 60 / 60 | | 80190000 | 60 / 60 |
| 80158000 | 60 / 60 | | 80198000 | 60 / 60 |
| 80160000 | 60 / 60 | | 801A0000 | 60 / 60 |
| 80168000 | 60 / 60 | | 801A8000 | 60 / 60 |
| | | | 801B0000 | 60 / 60 |

## 4. VMBalls: code placement (your Breakout question)

Select **PICTURE SDRAM** with B, or PICTURE if that turned out faster in section 2. Set the ball count to that background's "highest count at 60" plus 2, so it's just over the limit.

**C-Right** steps through the 8 identical copies of the copy routine. The panel shows CODE n and its address. For each copy, write down FPS / LOW. Then find the highest count at 60 for that copy, if you have the patience.

| Copy | Address | FPS / LOW | Highest count at 60 (optional) |
|---|---|---|---|
| 0 | 80014800 | 60 / 50 | 18 |
| 1 | 80014A00 | 60 / 50 | 18 |
| 2 | 80014C00 | 60 / 50 | 18 |
| 3 | 80014E00 | 60 / 50 | 18 |
| 4 | 80015000 | 60 / 50 | 18 |
| 5 | 80015200 | 60 / 50 | 18 |
| 6 | 80015400 | 60 / 50 | 18 |
| 7 | 80015600 | 30 / 30 | 0 |

The copies are the same code, 512 bytes apart. Together they cover every position in a 4 KB cache. If their speeds differ, code placement alone changes the frame rate. **That would explain what you saw with Breakout 25 years ago.**

## 5. Notes

Write down anything odd here.
