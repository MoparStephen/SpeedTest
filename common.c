//**************************************************************************************
// SpeedTest - screen buffers, frame counter, debug panel, pad input
//**************************************************************************************

#include "common.h"

mmlSysResources  gl_sysRes;
mmlGC            gl_gc;
mmlDisplayPixmap gl_screen[2];
int              gl_draw = 1;

int fps = 0;
int fps_low = 99;
int frame_fields = 1;

int chip_mode = -1;
int aries3_on = 0;

PadState pad;

// Frame counter state
static int fc_frames, fc_second, fc_lastfield, fc_lowfrom;

//**************************************************************************************
// Screens: two 360x240 32-bit buffers, drawn one while the other is shown
//**************************************************************************************
void screens_init(void)
{
    mmlInitDisplayPixmaps(&gl_screen[0], &gl_sysRes, SCREENWIDTH, SCREENHEIGHT, e888Alpha, 1, NULL);
    mmlInitDisplayPixmaps(&gl_screen[1], &gl_sysRes, SCREENWIDTH, SCREENHEIGHT, e888Alpha, 1, NULL);
    clear_screen(&gl_screen[0], CLR_BLACK);
    clear_screen(&gl_screen[1], CLR_BLACK);
    screens_show();
}

void screens_show(void)
{
    gl_draw = 1;
    mmlSimpleVideoSetup(&gl_screen[0], &gl_sysRes, eTwoTapVideoFilter);
}

mmlDisplayPixmap *draw_screen(void)
{
    return &gl_screen[gl_draw];
}

// Fill a rectangle with direct DMA, in blocks of at most 8x8 (the BIOS DMA limit is
// 256 bytes per transfer)
void fill_rect(mmlDisplayPixmap *scr, int x, int y, int w, int h, long color)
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
            _DMABiLinear(scr->dmaFlags | DMA_DIRECT_BIT, scr->memP, (bw << 16) | xx, (bh << 16) | yy, (void *)color);
        }
    }
}

// The same 8x8 direct-DMA clear Breakout uses (1350 transfers for 360x240)
void clear_screen(mmlDisplayPixmap *scr, long color)
{
    fill_rect(scr, 0, 0, scr->wide, scr->high, color);
}

//**************************************************************************************
// Frame counter.  fps = frames finished per second of fields.  LOW is the lowest fps
// reading whose whole second started at least 2 seconds after the last setting change.
//**************************************************************************************
void fps_reset(void)
{
    int cur = _VidSync(-1);

    fc_frames = 0;
    fc_second = cur;
    fc_lastfield = cur;
    fc_lowfrom = cur + 2 * FIELDS_PER_SEC;
    fps_low = 99;
}

// Show the buffer just drawn, wait until it is on screen, then count the frame
void frame_end(void)
{
    int cur, d;

    test_frame();
    mmlSimpleVideoSetup(&gl_screen[gl_draw], &gl_sysRes, eTwoTapVideoFilter);
    gl_draw ^= 1;

    // Wait for the next field, so the buffer we draw next is no longer on screen
    cur = _VidSync(0);
    while (cur == fc_lastfield)
        cur = _VidSync(-1);

    frame_fields = cur - fc_lastfield;
    fc_lastfield = cur;
    fc_frames++;

    d = cur - fc_second;
    if (d >= FIELDS_PER_SEC)
    {
        fps = (fc_frames * FIELDS_PER_SEC + d / 2) / d;
        if (fc_second >= fc_lowfrom && fps < fps_low)
            fps_low = fps;
        fc_frames = 0;
        fc_second = cur;
    }
}

//**************************************************************************************
// Pad: controller 1.  'rep' repeats a held button after 1/3 s, then every 4 fields.
//**************************************************************************************
void pad_read(void)
{
    static unsigned short last;
    static int held_since, last_rep;
    unsigned short b = _Controller[1].buttons;
    int cur = _VidSync(-1);

    pad.now = b;
    pad.edge = b & ~last;
    pad.rep = pad.edge;
    if (b != last)
    {
        held_since = cur;
        last_rep = cur;
    }
    else if (b && cur - held_since > 20 && cur - last_rep >= 4)
    {
        pad.rep = b;
        last_rep = cur;
    }
    last = b;
    pad.jx = JoyXAxis(_Controller[1]);
    pad.jy = JoyYAxis(_Controller[1]);
#ifdef TEST_AUTOPLAY
    // Scripted runs ignore the pad: Nuance reads the PC's controller even on a hidden
    // desktop, and stray presses changed settings or left tests early
    memset(&pad, 0, sizeof(pad));
#endif
}

//**************************************************************************************
// Chip tag for the panel: A2 = real Aries 2 (N501), A3C = Aries 3 in Aries 2 mode,
// A3 = Aries 3 speed switched on from the menu
//**************************************************************************************
const char *chip_tag(void)
{
    if (chip_mode < 0)
        return "A2";
    return aries3_on ? "A3" : "A3C";
}

void text(mmlDisplayPixmap *scr, int x, int y, long color, const char *s)
{
    DebugWS(scr->dmaFlags, scr->memP, x, y, color, s);
}

// The debug panel, top left: object count, fps, LOW, fields per frame, chip
#define PANEL_X     20
#define PANEL_Y     14
#define PANEL_W     320
void panel_draw(mmlDisplayPixmap *scr, int objects, const char *line2)
{
    panel_draw3(scr, objects, line2, NULL);
}

void panel_draw3(mmlDisplayPixmap *scr, int objects, const char *line2, const char *line3)
{
    char buf[48], lowbuf[8];
    int h = line3 ? 52 : (line2 ? 36 : 20);

    if (fps_low == 99)
        strcpy(lowbuf, "--");
    else
        msprintf(lowbuf, "%2d", fps_low);
    msprintf(buf, "OBJ %5d FPS %2d LOW %s FLD %d %s", objects, fps, lowbuf, frame_fields, chip_tag());
    fill_rect(scr, PANEL_X, PANEL_Y, PANEL_W, h, CLR_BLACK);
    text(scr, PANEL_X + 4, PANEL_Y + 3, CLR_YELLOW, buf);
    if (line2)
        text(scr, PANEL_X + 4, PANEL_Y + 19, CLR_WHITE, line2);
    if (line3)
        text(scr, PANEL_X + 4, PANEL_Y + 35, CLR_WHITE, line3);
}

// 8 upper-case hex digits (DebugWS has no lower case)
void hex8(char *buf, unsigned long v)
{
    int i;

    for (i = 7; i >= 0; i--, v >>= 4)
        buf[i] = "0123456789ABCDEF"[v & 15];
    buf[8] = 0;
}

//**************************************************************************************
// Random numbers: each test seeds its own, so every machine starts from the same place
//**************************************************************************************
static unsigned int rnd_state = 1;

void rnd_seed(unsigned int s)
{
    rnd_state = s;
}

unsigned int rnd(void)          // 0..32767
{
    rnd_state = rnd_state * 1103515245 + 12345;
    return (rnd_state >> 16) & 0x7fff;
}
