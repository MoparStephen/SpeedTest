# SpeedTest

A NUON disc of timing tests, for comparing a real NUON (a Samsung DVD-N501, Aries 2) with the Nuance emulator at the same settings. Each test pushes the machine past one video frame on purpose, and a panel shows the frame rate and the work done.

It is a comparison tool, not a NUON benchmark: a test is only added when it shows a difference between the hardware and the emulator.

## The tests

| Test | What it does |
|---|---|
| 3-D Starfield | Up to 20,000 stars you can fly around in, drawn by MPE 3 |
| VMBalls | 16x16 sprites over a full-screen picture, a colour test card or black, with memory and code-placement experiments |
| 4-MPE Quadrants | Every MPE fills its own quarter of the screen as fast as it can, in C or assembly, with several block shapes |
| CPU and Cache | MPE 3's raw speed and cache behaviour, with no video work |

## Results

The readings are in the Markdown files:

- **[NOTES.md](NOTES.md):** controls, what each test does, the N501 readings, and the N501-against-Nuance comparison (the "Results" section), plus open questions.
- **[N501_TEST_SHEET.md](N501_TEST_SHEET.md):** the second hardware run (quadrants, starfield at fixed counts, test card against picture).
- **[N501_TEST_SHEET_2.md](N501_TEST_SHEET_2.md):** the third hardware run (memory and cache experiments).
- **[DND-N501 vs Nuance.txt](DND-N501%20vs%20Nuance.txt):** the first N501 readings, as written down at the TV.

In short: Nuance runs the starfield and VMBalls 2–3x faster than the N501, its `_VidSync(0)` never waits for a vblank, and it has no limit on total DMA bandwidth, where the N501 shares about 125–139 MB/s between all MPEs.

The Nuance readings were taken with a local Nuance build that limits the MPEs to the chip's clock and models DMA time. Upstream Nuance runs the MPEs as fast as the host allows, so its numbers will be higher still.

[WarpTest](https://github.com/MoparStephen/WarpTest) is a companion disc that times Jeff Minter's LLAMA warp tutorial the same way.

## Building

You need the NUON SDK (`VMLABS` set, `%VMLABS%\bin` on the path) and Python 3 with Pillow (for the art tools).

```
build.bat
```

This makes `speedtest.cof`, `cd_app.cof` and `NUON.CD`. Burning a CD-R and the headless Nuance tests are covered in NOTES.md, "Build and run".

## Credits and AI disclosure

- **The code:** written by Claude, Anthropic's AI assistant, under Stephen Anderson's direction. That covers every test, the menu and panel, the test hooks, the Makefile and everything in `tools/`. The 3-D starfield was ported from one Claude wrote earlier for Stephen's NUON Breakout.
- **VMBalls:** based on the VM Labs SDK sample VMBalls3 by Mike Fulton. The smiley sprite (`art/vball_orig.raw`), the `bgfun03` ball and the original logo picture (`art/vmlogo_orig.raw`) come from that sample.
- **Background picture** (`art/BGNEON.bmp`): by Stephen Anderson.
- **The N501 readings:** taken by Stephen on his own hardware. He chose what to test and how.
