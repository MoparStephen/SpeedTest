//**************************************************************************************
// Test hooks for running SpeedTest headless in Nuance.  Everything here compiles away
// unless one of these is defined (gmake TEST="..."):
//   TEST_LOG        - write speedtest_log.txt (beside the .cof in Nuance)
//   TEST_AUTOPLAY   - with TEST_DEMO=n (0 stars, 1 balls, 2 quad, 3 cpu): skip the menu, step
//                     the test's object count through its script (4 s per step), log
//                     "name count N fps F low L" per step, then log "done"
//   TEST_DUMP       - with TEST_AUTOPLAY: dump the frame 3 s into each step as
//                     <name>_<count>.raw (32-bit YCrCb, width x height in the log)
//   TEST_BG=n       - with TEST_DEMO=1: background 0 picture, 1 test card, 2 black, 3/4 picture/card
//                     copy in system RAM, 5/6 in SDRAM; TEST_SYSOFF=bytes moves the system
//                     RAM copy, TEST_CODE=0..7 picks the copy routine (drawcopy.c)
//   TEST_MENUDUMP   - with TEST_LOG: dump the menu at frame 60 as menu.raw, then log "done"
// TEST_AUTOPLAY builds also dump the menu 30 frames after the test returns to it
// (menu_after.raw) and log "menu ok": proof the machine survived leaving the test.
//**************************************************************************************

#include "common.h"

#if defined(TEST_LOG)
#include <stdarg.h>
#include <stdio.h>
#include <fcntl.h>
static int logfd = -1;
#endif

int test_frames = 0;

void test_log(const char *fmt, ...)
{
#ifdef TEST_LOG
    char line[256];
    int err, n;
    va_list ap;

    if (logfd < 0)
    {
        logfd = _FileOpen("speedtest_log.txt", O_WRONLY | O_CREAT | O_TRUNC, 0666, &err);
        if (logfd < 0)
            return;
    }
    va_start(ap, fmt);
    n = vsprintf(line, fmt, ap);
    va_end(ap);
    _FileWrite(logfd, line, n, &err);
#else
    (void)fmt;
#endif
}

// Write a frame buffer to a raw file
void test_dump(const char *name, void *base, int w, int h)
{
#if (defined(TEST_DUMP) || defined(TEST_MENUDUMP) || defined(TEST_AUTOPLAY)) && defined(TEST_LOG)
    int err, fd;

    fd = _FileOpen(name, O_WRONLY | O_CREAT | O_TRUNC, 0666, &err);
    if (fd >= 0)
    {
        _FileWrite(fd, (char *)base, w * h * 4, &err);
        _FileClose(fd, &err);
        test_log("dumped %s %dx%d\n", name, w, h);
    }
#else
    (void)name;
    (void)base;
    (void)w;
    (void)h;
#endif
}

#if defined(TEST_AUTOPLAY) && defined(TEST_DUMP)
static char dump_name[32];
#endif
#ifdef TEST_AUTOPLAY
static int back_frame = -1;         // Frame when the scripted test came back to the menu (-1: not yet)
#endif

// Called by frame_end once per drawn frame, before the buffers swap
void test_frame(void)
{
    test_frames++;
#ifdef TEST_MENUDUMP
    if (test_frames == 60)
    {
        mmlDisplayPixmap *p = draw_screen();

        test_dump("menu.raw", p->memP, p->wide, p->high);
        test_log("done\n");
    }
#endif
#ifdef TEST_AUTOPLAY
    if (back_frame >= 0 && test_frames == back_frame + 30)
    {
        mmlDisplayPixmap *p = draw_screen();

        test_dump("menu_after.raw", p->memP, p->wide, p->high);
        test_log("menu ok\n");
    }
#endif
#if defined(TEST_AUTOPLAY) && defined(TEST_DUMP)
    if (dump_name[0])
    {
        mmlDisplayPixmap *p = draw_screen();

        test_dump(dump_name, p->memP, p->wide, p->high);
        dump_name[0] = 0;
    }
#endif
}

// Name of a dump that is due now (for tests that don't draw through frame_end), or NULL
const char *test_dump_due(void)
{
#if defined(TEST_AUTOPLAY) && defined(TEST_DUMP)
    static char name[32];

    if (!dump_name[0])
        return NULL;
    strcpy(name, dump_name);
    dump_name[0] = 0;
    return name;
#else
    return NULL;
#endif
}

// Scripted test builds choose a test from the menu themselves; after it returns, "done"
int test_menu_choice(void)
{
#ifdef TEST_AUTOPLAY
    static int state = 0;

    if (state == 0)
    {
        state = 1;
        return TEST_DEMO;
    }
    if (state == 1)
    {
        test_log("done\n");
        back_frame = test_frames;
        state = 2;
    }
#endif
    return -1;
}

// Called once per frame by a test.  Returns the object count to use: 'cur' normally;
// in TEST_AUTOPLAY builds the script's count for this step, or -1 when the script is over.
#define STEP_FIELDS (4 * FIELDS_PER_SEC)
int test_script(const char *name, const int *counts, int n, int cur, int objects)
{
#ifdef TEST_AUTOPLAY
    static const char *last_name;
    static int start, step;
#ifdef TEST_DUMP
    static int dumped;
#endif
    int now = _VidSync(-1);
    int s;

    if (name != last_name)              // A new test: start its script
    {
        last_name = name;
        start = now;
        step = -1;
    }
    s = (now - start) / STEP_FIELDS;
    if (s != step)
    {
        if (step >= 0)
            test_log("%s count %d fps %d low %d fld %d obj %d\n", name, counts[step], fps, fps_low, frame_fields, objects);
        step = s;
#ifdef TEST_DUMP
        dumped = 0;
#endif
        if (step >= n)
        {
            last_name = NULL;
            return -1;
        }
        fps_reset();
    }
#ifdef TEST_DUMP
    if (!dumped && now - start - step * STEP_FIELDS >= 3 * FIELDS_PER_SEC)
    {
        msprintf(dump_name, "%s_%d.raw", name, counts[step]);
        dumped = 1;
    }
#endif
    return counts[step];
#else
    (void)name;
    (void)counts;
    (void)n;
    (void)objects;
    return cur;
#endif
}
