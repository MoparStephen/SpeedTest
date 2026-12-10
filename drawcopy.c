//**************************************************************************************
// Eight identical copies of the VMBalls background copy, each starting 512 bytes after
// the one before (8 x 512 = 4 KB). On Aries 2, MPE 3 runs C code through a 4 KB
// instruction cache, so each copy lands at a different place in the cache relative to
// the BIOS DMA routines it calls. If the N501's speed changes between copies, code
// placement alone moves the frame rate. Nuance has no cache timing, so all eight
// should run at the same speed there.
// This file must be compiled on its own: the copies are called through draw_pictures[],
// never inlined.
//**************************************************************************************

#include "common.h"

#define DMA_SEGMENT_LENGTH  32

// Copy a 360x240 picture to the screen: each scanline is read into local memory 32
// pixels at a time, then written to the screen (as in the VMBalls3 sample)
#define DRAW_PICTURE(name)                                                              \
asm("\t.text\n\t.align\t512");                                                          \
void name(mmlDisplayPixmap *scr, long *picture)                                         \
{                                                                                       \
    long *line = picture;                                                               \
    int scratchsize, x, y, w;                                                           \
    long *buf = _MemLocalScratch(&scratchsize);                                         \
                                                                                        \
    for (y = 0; y < SCREENHEIGHT; y++)                                                  \
    {                                                                                   \
        for (x = 0; x < SCREENWIDTH; x += DMA_SEGMENT_LENGTH)                           \
        {                                                                               \
            w = SCREENWIDTH - x;                                                        \
            if (w > DMA_SEGMENT_LENGTH)                                                 \
                w = DMA_SEGMENT_LENGTH;                                                 \
            _DMALinear(DMA_READ_BIT | (w << 16), &line[x], buf);                        \
            _DMABiLinear(scr->dmaFlags, scr->memP, x | (w << 16), y | (1 << 16), buf);  \
        }                                                                               \
        line += SCREENWIDTH;                                                            \
    }                                                                                   \
}

DRAW_PICTURE(draw_picture0)
DRAW_PICTURE(draw_picture1)
DRAW_PICTURE(draw_picture2)
DRAW_PICTURE(draw_picture3)
DRAW_PICTURE(draw_picture4)
DRAW_PICTURE(draw_picture5)
DRAW_PICTURE(draw_picture6)
DRAW_PICTURE(draw_picture7)

void (*const draw_pictures[DRAW_COPIES])(mmlDisplayPixmap *, long *) =
{
    draw_picture0, draw_picture1, draw_picture2, draw_picture3,
    draw_picture4, draw_picture5, draw_picture6, draw_picture7
};

//**************************************************************************************
// For the CPU test: eight tiny functions packed together, and eight spread 1 KB apart
// (8 KB in all, twice the instruction cache). Calling the spread ones in turn can't all
// stay in a 4 KB cache.
//**************************************************************************************
#define TINY(name, k)   int name(int x) { return x * 3 + k; }

TINY(near0, 0) TINY(near1, 1) TINY(near2, 2) TINY(near3, 3)
TINY(near4, 4) TINY(near5, 5) TINY(near6, 6) TINY(near7, 7)

#define FAR(name, k)    asm("\t.text\n\t.align\t1024"); TINY(name, k)

FAR(far0, 0) FAR(far1, 1) FAR(far2, 2) FAR(far3, 3)
FAR(far4, 4) FAR(far5, 5) FAR(far6, 6) FAR(far7, 7)

int (*const near_funcs[8])(int) = { near0, near1, near2, near3, near4, near5, near6, near7 };
int (*const far_funcs[8])(int) = { far0, far1, far2, far3, far4, far5, far6, far7 };
