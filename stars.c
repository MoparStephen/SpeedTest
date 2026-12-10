//**************************************************************************************
// 3-D starfield you can fly around in, with a settable number of stars.
// Ported from Breakout's controller config screen (gamestuff.c).
//
// The stars live in a cube around the viewer (-STAR_W..STAR_W on each axis, in camera
// space) that wraps around on every side, so you can fly or turn any way and never run
// out of stars.  Each frame the stars are moved and turned the opposite way to the
// viewer, then projected: screen = centre + x * STAR_F / z.  Nearer stars are brighter
// (each keeps its own colour), and the nearest are drawn 2x2.  Everything runs on MPE 3;
// each star on screen is one direct DMA.
//
// Controls: stick = turn, C-Left / C-Right = roll, A / B = thrust forward / back,
// C-Up / C-Down = stars +/- 50, R / L = stars +/- 1000, Start = menu.
//**************************************************************************************

#include "common.h"

#define MAX_STARS       20000
#define STAR_W          16384           // Half size of the star cube
#define STAR_NEAR       256             // Nothing nearer than this is drawn
#define STAR_BIG        4096            // Stars nearer than this are 2x2
#define STAR_F          180             // Focal length in pixels: a 90 degree view across 360
#define STAR_DRIFT      48              // Starting forward speed per frame
#define STAR_MAXSPEED   400             // Top speed (both directions)
#define STAR_THRUST     4               // Speed change per frame while A / B is held
#define STAR_TURN       3               // Turn rate per stick unit (2.14 radians per frame)
#define STAR_ROLL       300             // Roll rate (2.14 radians per frame, about 1 degree)
#define STAR_DEAD       16              // Stick dead zone
#define STAR_PITCH      1               // 1: stick up looks up; -1: stick up looks down

#define STAR_YAW_AXES   0               // Turn in the x-z plane
#define STAR_PITCH_AXES 1               // Turn in the y-z plane
#define STAR_ROLL_AXES  2               // Turn in the x-y plane

typedef struct
{
    int x, y, z;
    long color;                         // Cr, Cb only: depth sets Y
} STAR;

static STAR stars[MAX_STARS];
static int  star_luma[STAR_W / 256 + 1];   // Brightness (Y) by depth, z >> 8

// Star colours (Cr Cb of white, red, green, blue, yellow, cyan, magenta, orange);
// white is listed three times so most stars are white
static const long star_chroma[] = {
    0x00808000, 0x00808000, 0x00808000, 0x00f05b00, 0x00233700,
    0x006ff000, 0x00921100, 0x0011a600, 0x00deca00, 0x00c13600
};

static void stars_init(void)
{
    int a, i;

    rnd_seed(1);
    for (i = 0; i <= STAR_W / 256; i++)
        star_luma[i] = 235 - (i * i * 175) / ((STAR_W / 256) * (STAR_W / 256));   // Bright, fading only far away
    for (a = 0; a < MAX_STARS; a++)
    {
        stars[a].x = rnd() - STAR_W;
        stars[a].y = rnd() - STAR_W;
        stars[a].z = rnd() - STAR_W;
        stars[a].color = star_chroma[rnd() % (sizeof(star_chroma) / sizeof(star_chroma[0]))];
    }
}

// Turn the first n stars by a small angle in one plane.  s = sin of the angle in 2.14
// (small, so cos = 1 - s*s/2).  The products stay well inside 32 bits.
static void stars_rotate(int n, int axes, int s)
{
    int a, c, u, v, *p, *q;

    c = 16384 - ((s * s) >> 15);
    for (a = 0; a < n; a++)
    {
        p = (axes == STAR_PITCH_AXES) ? &stars[a].y : &stars[a].x;
        q = (axes == STAR_ROLL_AXES) ? &stars[a].y : &stars[a].z;
        u = *p;
        v = *q;
        *p = (u * c - v * s) >> 14;
        *q = (u * s + v * c) >> 14;
    }
}

#define STAR_WRAP(v)    if ((v) >= STAR_W) (v) -= 2 * STAR_W; else if ((v) < -STAR_W) (v) += 2 * STAR_W

// Move the first n stars toward the viewer by 'speed', wrap them around the cube, and
// draw them.  Returns how many were drawn.
static int stars_draw(mmlDisplayPixmap *scr, int n, int speed)
{
    int a, x, y, z, sx, sy, size, recip, drawn = 0;

    for (a = 0; a < n; a++)
    {
        x = stars[a].x;
        y = stars[a].y;
        z = stars[a].z - speed;
        if (z < -STAR_W || z >= STAR_W)
        {
            STAR_WRAP(z);                       // Out the back (or front): new place on the far side
            x = rnd() - STAR_W;
            y = rnd() - STAR_W;
        }
        STAR_WRAP(x);                           // Turning can carry stars out of the cube's sides
        STAR_WRAP(y);
        stars[a].x = x;
        stars[a].y = y;
        stars[a].z = z;

        if (z <= STAR_NEAR)
            continue;                           // Behind the viewer (or too close)
        recip = (STAR_F << 16) / z;             // One divide per star: F / z in 16.16
        sx = (SCREENWIDTH / 2) + ((x * recip) >> 16);
        sy = (SCREENHEIGHT / 2) + ((y * recip) >> 16);
        size = (z < STAR_BIG) ? 2 : 1;
        if (sx < 0 || sy < 0 || sx > SCREENWIDTH - size || sy > SCREENHEIGHT - size)
            continue;
        _DMABiLinear(scr->dmaFlags | DMA_DIRECT_BIT, scr->memP, (size << 16) | sx, (size << 16) | sy,
            (void *)((star_luma[z >> 8] << 24) | stars[a].color));
        drawn++;
    }
    return drawn;
}

// TEST_SCRIPT=a,b,... replaces the counts (no spaces), e.g. to match N501 readings
#ifdef TEST_SCRIPT
static const int script[] = { TEST_SCRIPT };
#else
static const int script[] = { 1000, 2000, 4000, 6000, 8000, 10000, 12000, 16000, 20000 };
#endif
#ifndef TEST_SPEED
#define TEST_SPEED  STAR_DRIFT              // Starting speed (scripted runs can set it)
#endif
#ifndef TEST_TURN
#define TEST_TURN   40                      // Scripted runs turn at this stick value (0 = no turn)
#endif

void stars_run(void)
{
    mmlDisplayPixmap *scr;
    int nstars = 1000, speed = TEST_SPEED, drawn = 0;
    int jx, jy, roll, thrust, n;
    char line2[48];

    stars_init();
    fps_reset();
    for (;;)
    {
        pad_read();
        if (pad.edge & PAD_START)
            break;

        // Star count
        n = nstars;
        if (pad.rep & PAD_CUP)    n += 50;
        if (pad.rep & PAD_CDOWN)  n -= 50;
        if (pad.rep & PAD_R)      n += 1000;
        if (pad.rep & PAD_L)      n -= 1000;
        if (n > MAX_STARS) n = MAX_STARS;
        if (n < 1) n = 1;                       // Never fewer than 1 from the pad
        n = test_script("stars", script, sizeof(script) / sizeof(script[0]), n, nstars);
#ifdef TEST_AUTOPLAY
        if (n < 0)
            break;                              // Scripted run is over
#endif
        if (n != nstars)
        {
            nstars = n;
            fps_reset();
        }

        // Flying
        jx = pad.jx;
        jy = pad.jy;
#ifdef TEST_AUTOPLAY
        jx = TEST_TURN;                         // Scripted runs turn steadily
        jy = 0;
#endif
        roll = (pad.now & PAD_CRIGHT) ? 1 : (pad.now & PAD_CLEFT) ? -1 : 0;
        thrust = (pad.now & PAD_A) ? 1 : (pad.now & PAD_B) ? -1 : 0;
        if (jx > -STAR_DEAD && jx < STAR_DEAD)
            jx = 0;
        if (jy > -STAR_DEAD && jy < STAR_DEAD)
            jy = 0;
        if (jx)
            stars_rotate(nstars, STAR_YAW_AXES, jx * STAR_TURN);
        if (jy)
            stars_rotate(nstars, STAR_PITCH_AXES, -STAR_PITCH * jy * STAR_TURN);
        if (roll)
            stars_rotate(nstars, STAR_ROLL_AXES, roll * STAR_ROLL);
        speed += thrust * STAR_THRUST;
        if (speed > STAR_MAXSPEED)
            speed = STAR_MAXSPEED;
        if (speed < -STAR_MAXSPEED)
            speed = -STAR_MAXSPEED;

        // Draw
        scr = draw_screen();
        clear_screen(scr, CLR_BLACK);
        drawn = stars_draw(scr, nstars, speed);
        msprintf(line2, "DRAWN %5d  SPEED %4d", drawn, speed);
        panel_draw(scr, nstars, line2);
        frame_end();
    }
}
