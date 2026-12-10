//**************************************************************************************
// CPU and cache: raw speed of MPE 3 (the C processor), with no video work in the way.
// Each row runs one small job over and over for half a second and shows how many times
// per second it got done. The rows run in turn, so each figure refreshes every few
// seconds.
//
// On Aries 2, MPE 3 runs C through a 4 KB instruction cache and a 3 KB data cache, and
// each miss is a DMA over the system bus. Nuance doesn't time the caches, so the
// N501 / Nuance ratio should differ from row to row.
//
//   REG LOOP       loop iterations in registers only (no memory)
//   DATA nK        data reads, one per 32-byte cache line, cycling through n KB
//   CODE NEAR      calls to 8 tiny functions packed together
//   CODE FAR       calls to 8 tiny functions spread 1 KB apart (8 KB in all)
//   DMA LOW/HIGH   32-scalar DMA reads from the lower / higher of the two VMBalls images
//   DMA SDRAM      the same from main-bus SDRAM (a screen buffer)
//
// Controls: Start = menu.
//**************************************************************************************

#include "common.h"

#define MEASURE_FIELDS  30
#define ROW_COUNT       11
#define DATA_BYTES      (64 * 1024)

enum { R_REG, R_D1, R_D2, R_D4, R_D8, R_D64, R_NEAR, R_FAR, R_DMALO, R_DMAHI, R_DMASD };

static long data_buf[DATA_BYTES / 4];
static long *dma_base;
volatile int cpu_sink;              // Keeps the results of each job alive

static int job_reg(int arg)         // 1000 iterations
{
    int i, a = arg, b = 3;

    for (i = 0; i < 1000; i++)
    {
        a = a * 5 + b;
        b ^= a >> 3;
    }
    return a + b;
}

static int job_data(int bytes)      // 1024 reads
{
    static int pos;
    int i, p = pos, mask = bytes / 4 - 1;
    long sum = 0;

    for (i = 0; i < 1024; i++)
    {
        sum += data_buf[p];
        p = (p + 8) & mask;         // Next 32-byte line
    }
    pos = p;
    return sum;
}

static int job_code(int far)        // 512 calls
{
    int (*const *f)(int) = far ? far_funcs : near_funcs;
    int i, x = 1;

    for (i = 0; i < 64; i++)
    {
        x = f[0](x); x = f[1](x); x = f[2](x); x = f[3](x);
        x = f[4](x); x = f[5](x); x = f[6](x); x = f[7](x);
    }
    return x;
}

static int job_dma(int unused)      // 90 DMA reads of 32 scalars, walking through an image
{
    static int pos;
    int i, scratchsize;
    long *buf = _MemLocalScratch(&scratchsize);

    (void)unused;
    for (i = 0; i < 90; i++)
    {
        _DMALinear(DMA_READ_BIT | (32 << 16), dma_base + pos, buf);
        pos += 32;
        if (pos >= IMAGE_SCALARS)
            pos = 0;
    }
    return pos;
}

// Run a job for MEASURE_FIELDS fields, starting on a field boundary; jobs per second
static int measure(int (*job)(int), int arg)
{
    int start, end, n = 0;

    start = _VidSync(-1);
    while (_VidSync(-1) == start)
        ;
    start++;
    end = start + MEASURE_FIELDS;
    while (_VidSync(-1) < end)
    {
        cpu_sink = job(arg);
        n++;
    }
    return n * FIELDS_PER_SEC / MEASURE_FIELDS;
}

static int run_row(int row)         // Units per second
{
    long *lo = bg_picture < bg_card ? bg_picture : bg_card;
    long *hi = bg_picture < bg_card ? bg_card : bg_picture;

    switch (row)
    {
    case R_REG:   return measure(job_reg, 1) * 1000;
    case R_D1:    return measure(job_data, 1024) * 1024;
    case R_D2:    return measure(job_data, 2048) * 1024;
    case R_D4:    return measure(job_data, 4096) * 1024;
    case R_D8:    return measure(job_data, 8192) * 1024;
    case R_D64:   return measure(job_data, DATA_BYTES) * 1024;
    case R_NEAR:  return measure(job_code, 0) * 512;
    case R_FAR:   return measure(job_code, 1) * 512;
    case R_DMALO: dma_base = lo; return measure(job_dma, 0) * 90;
    case R_DMAHI: dma_base = hi; return measure(job_dma, 0) * 90;
    case R_DMASD: dma_base = (long *)gl_screen[0].memP; return measure(job_dma, 0) * 90;
    }
    return 0;
}

void cpu_run(void)
{
    static const char *names[ROW_COUNT] =
        { "REG LOOP", "DATA 1K", "DATA 2K", "DATA 4K", "DATA 8K", "DATA 64K",
          "CODE NEAR", "CODE FAR", "DMA LOW", "DMA HIGH", "DMA SDRAM" };
    static const char *units[ROW_COUNT] =
        { "LOOPS", "READS", "READS", "READS", "READS", "READS",
          "CALLS", "CALLS", "DMAS", "DMAS", "DMAS" };
    static const char *tags[ROW_COUNT] =
        { "reg", "data1k", "data2k", "data4k", "data8k", "data64k",
          "codenear", "codefar", "dmalow", "dmahigh", "dmasdram" };
    static int result[ROW_COUNT];
    mmlDisplayPixmap *scr;
    char buf[48], a[12];
    int row = 0, i, y, cycles = 0;
    unsigned long addr;

    memset(result, 0, sizeof(result));
    fps_reset();
    for (;;)
    {
        scr = draw_screen();
        clear_screen(scr, CLR_BLACK);
        text(scr, 20, 14, CLR_YELLOW, "CPU AND CACHE  (MPE 3, C)");
        msprintf(buf, "PER SECOND        CHIP %s", chip_tag());
        text(scr, 20, 30, CLR_GREY, buf);
        y = 50;
        for (i = 0; i < ROW_COUNT; i++, y += 14)
        {
            if (result[i])
                msprintf(buf, "%10s %9d %s", names[i], result[i], units[i]);
            else
                msprintf(buf, "%10s         - %s", names[i], units[i]);
            text(scr, 20, y, i == row ? CLR_WHITE : CLR_GREY, buf);
        }
        addr = (unsigned long)(bg_picture < bg_card ? bg_picture : bg_card);
        hex8(a, addr);
        msprintf(buf, "LOW %s", a);
        addr = (unsigned long)(bg_picture < bg_card ? bg_card : bg_picture);
        hex8(a, addr);
        strcat(buf, "  HIGH ");
        strcat(buf, a);
        text(scr, 20, y + 6, CLR_CYAN, buf);
        text(scr, 20, y + 22, CLR_GREY, "START: MENU");
        frame_end();
#ifdef TEST_AUTOPLAY
        if (cycles == 1 && row == 0)
            test_dump("cpu.raw", scr->memP, scr->wide, scr->high);
#endif

        pad_read();
        if (pad.edge & PAD_START)
            break;

        result[row] = run_row(row);
        if (++row == ROW_COUNT)
        {
            row = 0;
            cycles++;
#ifdef TEST_AUTOPLAY
            for (i = 0; i < ROW_COUNT; i++)
                test_log("cpu %s %d\n", tags[i], result[i]);
            if (cycles == 2)
                break;
#endif
        }
    }
    (void)tags;
    (void)cycles;
}
