//**************************************************************************************
// SpeedTest - shared definitions
// A set of tests that push the NUON past one video frame on purpose, so the frame rate
// on a real N501 can be compared with the Nuance emulator at the same settings.
//**************************************************************************************

#ifndef _COMMON_H_
#define _COMMON_H_

#include <stdlib.h>
#include <string.h>
#include <nuon/mml2d.h>
#include <nuon/bios.h>
#include <nuon/dma.h>
#include <nuon/mutil.h>
#include <nuon/msprintf.h>
#include <nuon/joystick.h>
#include <nuon/video.h>
#include <nuon/mpe.h>
#include <nuon/mediaio.h>
#include <nuon/sdram.h>

// BIOS: 0 = Aries 2 compatible, 1 = Aries 3 (2x MPE clock) if possible.
// Returns the previous mode, or -1 on an Aries 2.  Not declared in the SDK headers.
extern int _CompatibilityMode(int mode);

#define SCREENWIDTH     360
#define SCREENHEIGHT    240
#define FIELDS_PER_SEC  60              // NTSC

// Colours: 32-bit Y Cr Cb Alpha
#define CLR_BLACK       0x10808000
#define CLR_WHITE       0xeb808000
#define CLR_GREY        0x7e808000
#define CLR_YELLOW      0xd2921100
#define CLR_CYAN        0xaa11a600
#define CLR_GREEN       0x91233700
#define CLR_RED         0x51f05b00
#define CLR_DKBLUE      0x1d78b800

// Pad buttons (CTRLR_* bits of _Controller[1].buttons)
#define PAD_A       CTRLR_BUTTON_A
#define PAD_B       CTRLR_BUTTON_B
#define PAD_START   CTRLR_BUTTON_START
#define PAD_L       CTRLR_BUTTON_L
#define PAD_R       CTRLR_BUTTON_R
#define PAD_UP      CTRLR_DPAD_UP
#define PAD_DOWN    CTRLR_DPAD_DOWN
#define PAD_LEFT    CTRLR_DPAD_LEFT
#define PAD_RIGHT   CTRLR_DPAD_RIGHT
#define PAD_CUP     CTRLR_BUTTON_C_UP
#define PAD_CDOWN   CTRLR_BUTTON_C_DOWN
#define PAD_CLEFT   CTRLR_BUTTON_C_LEFT
#define PAD_CRIGHT  CTRLR_BUTTON_C_RIGHT

typedef struct
{
    unsigned short now;     // Held this frame
    unsigned short edge;    // Pressed this frame
    unsigned short rep;     // Pressed this frame, or held long enough to repeat
    int jx, jy;             // Analog stick, -128..127 (up is positive)
} PadState;

extern PadState pad;

// common.c
extern mmlSysResources  gl_sysRes;
extern mmlGC            gl_gc;
extern mmlDisplayPixmap gl_screen[2];
extern int              gl_draw;            // Index of the buffer being drawn

extern int  fps;                // Frames finished in the last second
extern int  fps_low;            // Lowest fps since the last setting change (after settling)
extern int  frame_fields;       // Fields the last frame took

extern int  chip_mode;          // _CompatibilityMode(0) at boot: -1 = Aries 2
extern int  aries3_on;          // Aries 3 speed requested from the menu

void screens_init(void);
void screens_show(void);        // Put the 360x240 buffers back on the TV
mmlDisplayPixmap *draw_screen(void);
void clear_screen(mmlDisplayPixmap *scr, long color);
void fill_rect(mmlDisplayPixmap *scr, int x, int y, int w, int h, long color);
void frame_end(void);           // Show the drawn buffer, wait for vblank, count fps
void fps_reset(void);           // Start fps and LOW over (call when a setting changes)
void pad_read(void);
const char *chip_tag(void);
void text(mmlDisplayPixmap *scr, int x, int y, long color, const char *s);
void panel_draw(mmlDisplayPixmap *scr, int objects, const char *line2);
void panel_draw3(mmlDisplayPixmap *scr, int objects, const char *line2, const char *line3);
void hex8(char *buf, unsigned long v);   // 8 hex digits and a 0
unsigned int rnd(void);         // Own random numbers, fixed seed per test
void rnd_seed(unsigned int s);

// stars.c, balls.c, quad.c, cpu.c
void stars_run(void);
void balls_run(void);
void quad_run(void);
void cpu_run(void);

// drawcopy.c: 8 copies of the VMBalls background copy, 512 bytes apart; tiny functions
#define DRAW_COPIES 8
extern void (*const draw_pictures[DRAW_COPIES])(mmlDisplayPixmap *, long *);
extern int (*const near_funcs[8])(int);
extern int (*const far_funcs[8])(int);

// sprite.s
extern long sprites[];
extern long bg_picture[];
extern long bg_card[];
#define IMAGE_SCALARS   (SCREENWIDTH * SCREENHEIGHT)

// testhooks.c (no-ops unless TEST_ options are built in)
extern int test_frames;
void test_log(const char *fmt, ...);
void test_frame(void);
int  test_script(const char *name, const int *counts, int n, int cur, int objects);
void test_dump(const char *name, void *base, int w, int h);
const char *test_dump_due(void);
int  test_menu_choice(void);

#endif
