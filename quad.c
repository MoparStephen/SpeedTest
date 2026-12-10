//**************************************************************************************
// 4-MPE quadrants: every MPE fills its own quarter of a 720x480 screen as fast as it
// can, in its own colour, and MPE 3 shows how many passes per second each one manages.
//
//   top left:     MPE 0, red     (C thread via _MPERunThread, or the assembly kernel)
//   top right:    MPE 1, green   (assembly kernel, quad_mpe.s)
//   bottom left:  MPE 2, blue    (assembly kernel)
//   bottom right: MPE 3, yellow  (C, between reading the pad and drawing the labels)
//
// Only MPE 3 and MPE 0 can run C (BIOS manual, MPERunThread), and MPE 0 only after
// _MediaShutdownMPE().  MPE 1 and MPE 2 run quad_mpe.s from their local memory.
//
// Each pass fills a 320x160 box with direct-mode DMAs of the chosen block size, one
// shade per pass, so the box flickers through 8 shades while that MPE is working.
// Every worker waits for each DMA to finish before starting the next, as the BIOS
// _DMABiLinear does, so C and assembly do the same work.  Workers never call the BIOS
// except _DMABiLinear and _DCacheSync, the calls allowed on other MPEs.
//
// Controls: A = how many MPEs work (1: MPE 3, 2: + MPE 0, 3: + MPE 1, 4: + MPE 2),
// C-Up / C-Down = DMA block size, B = MPE 0 runs C or assembly, Start = menu.
// Any change stops all the workers and starts them again with the new settings.
//**************************************************************************************

#include "common.h"
#include <nuon/cache.h>

#define QW          720
#define QH          480
#define QDMAFLAGS   (((QW / 8) << 16) | DMA_PIXEL_WRITE | (4 << 4) | DMA_CLUSTER_BIT)
#define BOX_W       320
#define BOX_H       160
#define BOX_DX      20                  // Box position inside its 360x240 quadrant
#define BOX_DY      28
#define LABEL_DY    196                 // Two label lines under each box
#define CENTRE_Y    230                 // Two lines between the top and bottom rows
#define BYTES_PER_PASS  (BOX_W * BOX_H * 4)

// Quadrant of each MPE, and its colour (Cr Cb)
static const int  q_of_mpe[4] = { 0, 1, 2, 3 };
static const long chroma_of_mpe[4] = { 0x00f05b00, 0x00233700, 0x006ff000, 0x00921100 };
static const char *colour_name[4] = { "RED", "GREEN", "BLUE", "YELLOW" };

// DMA block sizes; 16x16 is 1 KB per transfer, over the BIOS manual's 256-byte guideline
static const int  block_w[4] = { 4, 8, 64, 16 };
static const int  block_h[4] = { 4, 8, 1, 16 };
static const char *block_name[4] = { "4X4", "8X8", "64X1", "16X16 OVER SPEC" };

// A C worker's job.  Shared between MPE 3 and MPE 0, which don't share a cache: MPE 3
// writes it and syncs before the thread starts, then only reads 'passes', by DMA.
typedef struct
{
    long dmaflags;
    void *base;
    int  x0, y0, x1, y1, bw, bh;
    long chroma;
    volatile long passes;
    long pad[6];                        // Fill a 64-byte line of its own
} Job;

static Job job0 __attribute__((aligned(64)));
static Job job3 __attribute__((aligned(64)));

#define STACK_SIZE  512
static long mpe0_stack[STACK_SIZE] __attribute__((aligned(16)));

// Assembly kernel (quad_mpe.s) and its parameter block (copied to $20100000)
extern long quad_kernel[];
extern long quad_kernel_size[];
#define PASSES_ADDR ((void *)0x20100030)
static long kparams[16] __attribute__((aligned(16)));
static long readback[4] __attribute__((aligned(16)));

static long *fb;                        // 720x480 frame buffer

// State
static int active = 4;                  // How many MPEs work
static int block = 1;                   // Index into block_w / block_h
static int mpe0_asm = 0;                // MPE 0 runs the assembly kernel instead of C
static int running[4];                  // 1 = C thread, 2 = assembly kernel
static int failed[4];
static long last_count[4];
static int pps[4];                      // Passes per second, last reading

//**************************************************************************************
static void qfill(int x, int y, int w, int h, long color)
{
    int xx, yy, bw, bh;

    for (yy = y; yy < y + h; yy += 8)
    {
        bh = y + h - yy;
        if (bh > 8)
            bh = 8;
        for (xx = x; xx < x + w; xx += 8)
        {
            bw = x + w - xx;
            if (bw > 8)
                bw = 8;
            _DMABiLinear(QDMAFLAGS | DMA_DIRECT_BIT, fb, (bw << 16) | xx, (bh << 16) | yy, (void *)color);
        }
    }
}

static void qtext(int x, int y, long color, const char *s)
{
    DebugWS(QDMAFLAGS, fb, x, y, color, s);
}

static int box_x(int mpe)   { return (q_of_mpe[mpe] & 1) * (QW / 2) + BOX_DX; }
static int box_y(int mpe)   { return (q_of_mpe[mpe] >> 1) * (QH / 2) + BOX_DY; }

//**************************************************************************************
// The C worker: one pass over the box
//**************************************************************************************
static void job_pass(Job *j, int pass)
{
    long color = ((48 + (pass & 7) * 24) << 24) | j->chroma;
    long flags = j->dmaflags | DMA_DIRECT_BIT;
    void *base = j->base;
    long xlen = j->bw << 16, ylen = j->bh << 16;
    int x, y;

    for (y = j->y0; y < j->y1; y += j->bh)
        for (x = j->x0; x < j->x1; x += j->bw)
            _DMABiLinear(flags, base, xlen | x, ylen | y, (void *)color);
}

// MPE 0's thread: passes forever, until MPE 3 stops the MPE
static void mpe0_thread(Job *j)
{
    long p = 0;

    for (;;)
    {
        job_pass(j, p);
        p++;
        j->passes = p;
        _DCacheSync();                  // Write the count out where MPE 3 can read it
    }
}

static void job_init(Job *j, int mpe)
{
    j->dmaflags = QDMAFLAGS;
    j->base = fb;
    j->x0 = box_x(mpe);
    j->y0 = box_y(mpe);
    j->x1 = j->x0 + BOX_W;
    j->y1 = j->y0 + BOX_H;
    j->bw = block_w[block];
    j->bh = block_h[block];
    j->chroma = chroma_of_mpe[mpe];
    j->passes = 0;
}

static void start_asm(int mpe)
{
    kparams[0] = QDMAFLAGS | DMA_DIRECT_BIT;
    kparams[1] = (long)fb;
    kparams[2] = kparams[3] = kparams[4] = 0;
    kparams[5] = box_x(mpe);
    kparams[6] = box_y(mpe);
    kparams[7] = box_x(mpe) + BOX_W;
    kparams[8] = box_y(mpe) + BOX_H;
    kparams[9] = block_w[block];
    kparams[10] = block_h[block];
    kparams[11] = chroma_of_mpe[mpe];
    kparams[12] = 0;
    StartMPE(mpe, quad_kernel, (long)quad_kernel_size, kparams, sizeof(kparams));
    running[mpe] = 2;
}

static void start_workers(void)
{
    int m;

    for (m = 0; m < 4; m++)
    {
        failed[m] = 0;
        last_count[m] = 0;
        pps[m] = 0;
    }
    job_init(&job3, 3);
    running[3] = 1;

    if (active >= 2)
    {
        if (_MPEAllocSpecific(0) < 0)
            failed[0] = 1;
        else if (mpe0_asm)
            start_asm(0);
        else
        {
            job_init(&job0, 0);
            _DCacheSync();              // MPE 0 reads the job from memory, not our cache
            if (_MPERunThread(0, mpe0_thread, &job0, mpe0_stack + STACK_SIZE))
                running[0] = 1;
            else
            {
                failed[0] = 1;
                _MPEFree(0);
            }
        }
    }
    for (m = 1; m <= 2; m++)
    {
        if (active >= m + 2)
        {
            if (_MPEAllocSpecific(m) < 0)
                failed[m] = 1;
            else
                start_asm(m);
        }
    }
    test_log("quad start active %d block %s mpe0 %s failed %d %d %d\n", active, block_name[block],
        mpe0_asm ? "asm" : "c", failed[0], failed[1], failed[2]);
}

static void stop_workers(void)
{
    int m;

    for (m = 0; m < 3; m++)
    {
        if (running[m])
        {
            _MPEStop(m);
            _MPEFree(m);
            running[m] = 0;
        }
    }
    running[3] = 0;
    for (m = 0; m < 4; m++)
        qfill(box_x(m), box_y(m), BOX_W, BOX_H, CLR_BLACK);
}

// Passes so far for one MPE
static long read_count(int m)
{
    int size;
    long *scratch;

    if (running[m] == 2)
    {
        CopyFromMPE(m, readback, PASSES_ADDR, 4);
        return readback[0];
    }
    if (m == 0 && running[0] == 1)
    {
        scratch = _MemLocalScratch(&size);
        _DMALinear(DMA_READ_BIT | (1 << 16), (void *)&job0.passes, scratch);   // Around our cache
        return scratch[0];
    }
    if (m == 3)
        return job3.passes;
    return 0;
}

// Format tenths as "123.4"
static void tenths(char *buf, int t)
{
    msprintf(buf, "%d.%d", t / 10, t % 10);
}

static void draw_labels(void)
{
    static const char *how[3] = { "OFF", "C", "ASM" };
    char buf[64], mbs[16];
    int m, x, y, total = 0;

    for (m = 0; m < 4; m++)
    {
        x = box_x(m);
        y = box_y(m) - BOX_DY + LABEL_DY;
        qfill(x, y, BOX_W, 32, CLR_BLACK);
        if (failed[m])
            msprintf(buf, "MPE%d  NOT AVAILABLE", m);
        else
            msprintf(buf, "MPE%d  %s  %s", m, how[running[m]], colour_name[m]);
        qtext(x, y + 1, CLR_WHITE, buf);
        if (running[m])
        {
            tenths(mbs, pps[m] * (BYTES_PER_PASS / 100) / 1000);
            msprintf(buf, "PASSES %4d  MBS %s", pps[m], mbs);
            qtext(x, y + 17, CLR_YELLOW, buf);
            total += pps[m];
        }
    }

    qfill(BOX_DX, CENTRE_Y, QW - 2 * BOX_DX, 36, CLR_BLACK);
    tenths(mbs, total * (BYTES_PER_PASS / 100) / 1000);
    msprintf(buf, "OBJ %d MPES   BLOCK %s   TOTAL MBS %s   %s", active, block_name[block], mbs, chip_tag());
    qtext(BOX_DX + 4, CENTRE_Y + 2, CLR_CYAN, buf);
    qtext(BOX_DX + 4, CENTRE_Y + 19, CLR_GREY, "A: MPES  C-UP:DOWN: BLOCK  B: MPE0 C:ASM  START: MENU");
}

//**************************************************************************************
#ifdef TEST_AUTOPLAY
// Scripted settings: active * 10 + block, + 100 for MPE 0 in assembly
#ifdef TEST_SCRIPT
static const int script[] = { TEST_SCRIPT };   // e.g. TEST_SCRIPT=10,11,12,13 (no spaces)
#else
static const int script[] = { 11, 21, 31, 41, 40, 42, 43, 141 };
#endif
#endif

void quad_run(void)
{
    int sample_field, cur, d, m, change;
    long c;
#ifdef TEST_AUTOPLAY
    int code, last_code = -1;
    const char *dump;
#endif

    if (!fb)
        fb = SDRAMAlloc(QW * QH * 4);
    qfill(0, 0, QW, QH, CLR_BLACK);
    _VidSetup(fb, QDMAFLAGS, QW, QH, 0);

    _MediaShutdownMPE();                // Frees MPE 0 (no disc access from here on)
    start_workers();
    draw_labels();
    sample_field = _VidSync(-1);

    for (;;)
    {
        job_pass(&job3, job3.passes);   // MPE 3's own share
        job3.passes++;

        pad_read();
        if (pad.edge & PAD_START)
            break;
        change = 0;
        if (pad.edge & PAD_A)
        {
            active = active % 4 + 1;
            change = 1;
        }
        if (pad.edge & PAD_CUP)
        {
            block = (block + 1) % 4;
            change = 1;
        }
        if (pad.edge & PAD_CDOWN)
        {
            block = (block + 3) % 4;
            change = 1;
        }
        if (pad.edge & PAD_B)
        {
            mpe0_asm = !mpe0_asm;
            change = 1;
        }
#ifdef TEST_AUTOPLAY
        code = test_script("quad", script, sizeof(script) / sizeof(script[0]), 0, active);
        if (code < 0)
            break;
        if (code != last_code)
        {
            last_code = code;
            active = (code % 100) / 10;
            block = code % 10;
            mpe0_asm = code >= 100;
            change = 1;
        }
        dump = test_dump_due();
        if (dump)
            test_dump(dump, fb, QW, QH);
#endif
        if (change)
        {
            stop_workers();
            start_workers();
            draw_labels();
            sample_field = _VidSync(-1);
        }

        // Once a second: passes per second for each MPE
        cur = _VidSync(-1);
        d = cur - sample_field;
        if (d >= FIELDS_PER_SEC)
        {
            for (m = 0; m < 4; m++)
            {
                c = read_count(m);
                pps[m] = running[m] ? ((c - last_count[m]) * FIELDS_PER_SEC + d / 2) / d : 0;
                last_count[m] = c;
            }
            sample_field = cur;
            draw_labels();
            test_log("quad active %d block %d mpe0 %s pps %d %d %d %d\n", active, block,
                mpe0_asm ? "asm" : "c", pps[0], pps[1], pps[2], pps[3]);
        }
    }

    stop_workers();
    _MediaInitMPE();                    // Give MPE 0 back to the BIOS
    screens_show();
}
