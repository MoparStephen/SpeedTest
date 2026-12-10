//**************************************************************************************
// VMBalls: 16x16 sprites bouncing over a background, all drawn by MPE 3 with DMA.
// Based on the SDK sample VMBalls3 ("Aries3 Test" version) by Mike Fulton, VM Labs.
//
// Changes from the sample:
//   - 8 different sprites (ball i uses sprite i % 8) instead of one
//   - the background is the picture with a black surround (tools/mkbg.py), the colour
//     test card (tools/mktestcard.py) or plain black; B cycles them
//   - memory experiments (the N501 copies the card much more slowly than the picture):
//     B also offers copies of each image in a system RAM buffer (D-pad Left / Right
//     slides it in 32 KB steps over 512 KB) and in main-bus SDRAM; C-Left / C-Right
//     pick one of 8 identical copies of the copy routine, 512 bytes apart (drawcopy.c)
//   - no _CompatibilityMode(1): the menu has an Aries 3 switch instead
//   - balls move a fixed step per frame (not per field), so every machine does the same
//     work per frame; the bottom limit keeps sprites inside the screen
//
// Controls: C-Up / C-Down = balls +/- 1, R / L = balls +/- 10, B = background,
// D-pad Left / Right = buffer position, C-Left / C-Right = code copy, Start = menu.
//**************************************************************************************

#include "common.h"

#define MAX_NUMBALLS        1000
#define BOUNDARY            24
#define SPRITE_WIDTH        16
#define SPRITE_HEIGHT       16
#define NUM_SPRITES         8
#define MAX_OBJECT_SPEED    3
#define BALL_MIN_X          BOUNDARY
#define BALL_MAX_X          (SCREENWIDTH - BOUNDARY - SPRITE_WIDTH)
#define BALL_MIN_Y          BOUNDARY
#define BALL_MAX_Y          (SCREENHEIGHT - BOUNDARY - SPRITE_HEIGHT)

#define BG_PICTURE      0       // The images where sprite.s puts them
#define BG_CARD         1
#define BG_BLACK        2
#define BG_PIC_SYS      3       // Copies in the system RAM buffer, at sys_off
#define BG_CARD_SYS     4
#define BG_PIC_SDRAM    5       // Copies in main-bus SDRAM
#define BG_CARD_SDRAM   6
#define BG_COUNT        7

#define IMAGE_BYTES     (IMAGE_SCALARS * 4)
#define SYS_SLIDE       (512 * 1024)    // The buffer copy can start anywhere in 512 KB
#define SYS_STEP        (32 * 1024)

typedef struct
{
    int x, y;           // Top left
    int dx, dy;         // Movement per frame
    long *sprite;       // 16x16 32-bit pixels, low byte 0 = drawn
} Ball;

static Ball balls[MAX_NUMBALLS];

static long sys_area[(IMAGE_BYTES + SYS_SLIDE + 2048) / 4];
static long *sdram_pic, *sdram_card;
static int sys_img = -1, sys_loaded_off = -1;   // What the system RAM buffer holds

static void create_balls(void)
{
    int i;
    Ball *b = balls;

    rnd_seed(2);
    for (i = 0; i < MAX_NUMBALLS; i++, b++)
    {
        b->x = BALL_MIN_X + (rnd() % (BALL_MAX_X - BALL_MIN_X));
        b->y = BALL_MIN_Y + (rnd() % (BALL_MAX_Y - BALL_MIN_Y));
        b->dx = (rnd() % MAX_OBJECT_SPEED) + 1;
        if (rnd() & 1)
            b->dx = -b->dx;
        b->dy = (rnd() % MAX_OBJECT_SPEED) + 1;
        if (rnd() & 1)
            b->dy = -b->dy;
        b->sprite = &sprites[(i % NUM_SPRITES) * SPRITE_WIDTH * SPRITE_HEIGHT];
    }
}

//**************************************************************************************
// Memory experiments: copies of the images in other places
//**************************************************************************************
static long *sys_base(void)                     // 2 KB aligned start of the buffer
{
    return (long *)(((unsigned long)sys_area + 2047) & ~2047UL);
}

// Copy an image with DMA (no cache involved), 32 scalars at a time
static void image_copy(long *dst, long *src)
{
    int scratchsize, i;
    long *buf = _MemLocalScratch(&scratchsize);

    for (i = 0; i < IMAGE_SCALARS; i += 32)
    {
        _DMALinear(DMA_READ_BIT | (32 << 16), &src[i], buf);
        _DMALinear(32 << 16, &dst[i], buf);
    }
}

// Where the background of 'bg' is now (NULL for black), copying it there if needed
static long *bg_source(int bg, int sys_off)
{
    long *img;

    switch (bg)
    {
    case BG_PICTURE:    return bg_picture;
    case BG_CARD:       return bg_card;
    case BG_PIC_SDRAM:  return sdram_pic;
    case BG_CARD_SDRAM: return sdram_card;
    case BG_PIC_SYS:
    case BG_CARD_SYS:
        img = bg == BG_PIC_SYS ? bg_picture : bg_card;
        if (sys_img != bg || sys_loaded_off != sys_off)
        {
            image_copy(sys_base() + sys_off / 4, img);
            sys_img = bg;
            sys_loaded_off = sys_off;
        }
        return sys_base() + sys_off / 4;
    }
    return NULL;
}

//**************************************************************************************
// Draw one sprite: read each scanline into local memory, then write each run of
// drawn pixels with one DMA (as in the sample)
//**************************************************************************************
static void plot_object(mmlDisplayPixmap *scr, Ball *b)
{
    int xx, yy, run_start, run_len, yinfo, scratchsize;
    long *src = b->sprite;
    long *buf = _MemLocalScratch(&scratchsize);
    long flags = scr->dmaFlags;
    void *base = scr->memP;

    for (yy = 0; yy < SPRITE_HEIGHT; yy++, src += SPRITE_WIDTH)
    {
        _DMALinear(DMA_READ_BIT | (SPRITE_WIDTH << 16), src, buf);
        yinfo = (b->y + yy) | (1 << 16);
        run_len = 0;
        run_start = 0;
        for (xx = 0; xx < SPRITE_WIDTH; xx++)
        {
            if (!(buf[xx] & 0xff))              // Low byte 0: drawn
            {
                if (run_len == 0)
                    run_start = xx;
                run_len++;
            }
            else if (run_len)
            {
                _DMABiLinear(flags, base, (b->x + run_start) | (run_len << 16), yinfo, &buf[run_start]);
                run_len = 0;
            }
        }
        if (run_len)
            _DMABiLinear(flags, base, (b->x + run_start) | (run_len << 16), yinfo, &buf[run_start]);
    }
}

static void move_and_draw(mmlDisplayPixmap *scr, int count)
{
    int i;
    Ball *b = balls;

    for (i = 0; i < count; i++, b++)
    {
        b->x += b->dx;
        b->y += b->dy;
        if (b->x > BALL_MAX_X || b->x < BALL_MIN_X)
        {
            b->dx = -b->dx;
            b->x += 2 * b->dx;
        }
        if (b->y > BALL_MAX_Y || b->y < BALL_MIN_Y)
        {
            b->dy = -b->dy;
            b->y += 2 * b->dy;
        }
        plot_object(scr, b);
    }
}

// TEST_SCRIPT=a,b,... replaces the counts (no spaces), e.g. to match N501 readings
#ifdef TEST_SCRIPT
static const int script[] = { TEST_SCRIPT };
#else
static const int script[] = { 0, 25, 50, 70, 100, 155, 200, 300, 500 };
#endif

void balls_run(void)
{
    static const char *bg_names[BG_COUNT] =
        { "PICTURE", "TEST CARD", "BLACK", "PICTURE SYS", "CARD SYS", "PICTURE SDRAM", "CARD SDRAM" };
#ifdef TEST_AUTOPLAY
    static const char *test_names[BG_COUNT] =
        { "balls_pic", "balls_card", "balls_black", "balls_picsys", "balls_cardsys", "balls_picsdram", "balls_cardsdram" };
#endif
    mmlDisplayPixmap *scr;
    int count = 10, bg = BG_PICTURE, n, sys_off = 0, code = 0;
    long *src;
    char line2[48], line3[48], a1[12], a2[12];

#ifdef TEST_BG
    bg = TEST_BG;
#endif
#ifdef TEST_SYSOFF
    sys_off = TEST_SYSOFF;
#endif
#ifdef TEST_CODE
    code = TEST_CODE;
#endif
    if (!sdram_pic)
    {
        sdram_pic = _MemAlloc(IMAGE_BYTES, 2048, kMemSDRAM);
        sdram_card = _MemAlloc(IMAGE_BYTES, 2048, kMemSDRAM);
        if (sdram_pic)
            image_copy(sdram_pic, bg_picture);
        if (sdram_card)
            image_copy(sdram_card, bg_card);
    }
    create_balls();
    fps_reset();
    for (;;)
    {
        pad_read();
        if (pad.edge & PAD_START)
            break;
        if (pad.edge & PAD_B)
        {
            bg = (bg + 1) % BG_COUNT;
            fps_reset();
        }
        if (pad.rep & (PAD_LEFT | PAD_RIGHT))
        {
            sys_off += (pad.rep & PAD_RIGHT) ? SYS_STEP : -SYS_STEP;
            if (sys_off < 0)
                sys_off = SYS_SLIDE;
            if (sys_off > SYS_SLIDE)
                sys_off = 0;
            fps_reset();
        }
        if (pad.rep & (PAD_CLEFT | PAD_CRIGHT))
        {
            code = (code + ((pad.rep & PAD_CRIGHT) ? 1 : DRAW_COPIES - 1)) % DRAW_COPIES;
            fps_reset();
        }

        n = count;
        if (pad.rep & PAD_CUP)    n += 1;
        if (pad.rep & PAD_CDOWN)  n -= 1;
        if (pad.rep & PAD_R)      n += 10;
        if (pad.rep & PAD_L)      n -= 10;
        if (n > MAX_NUMBALLS) n = MAX_NUMBALLS;
        if (n < 1) n = 1;                       // Never fewer than 1 from the pad
#ifdef TEST_AUTOPLAY
        n = test_script(test_names[bg], script, sizeof(script) / sizeof(script[0]), n, count);
        if (n < 0)
            break;                              // Scripted run is over
#endif
        if (n != count)
        {
            count = n;
            fps_reset();
        }

        src = bg_source(bg, sys_off);   // Before draw_screen: a new buffer copy takes time
        scr = draw_screen();
        if (src)
            draw_pictures[code](scr, src);
        else
            clear_screen(scr, CLR_BLACK);
        move_and_draw(scr, count);
        msprintf(line2, "BG %s   B: NEXT BG", bg_names[bg]);
        hex8(a1, (unsigned long)src);
        hex8(a2, (unsigned long)draw_pictures[code]);
        msprintf(line3, "SRC %s  CODE %d AT %s", src ? a1 : "--------", code, a2);
        panel_draw3(scr, count, line2, line3);
        frame_end();
    }
}
