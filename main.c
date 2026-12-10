//**************************************************************************************
// SpeedTest - main menu
// Pick a test with the d-pad and A.  Start leaves any test and comes back here.
// (DebugWS draws digits, letters and + , - . : ; < = > ? only.)
//**************************************************************************************

#include "common.h"

#define MENU_STARS  0
#define MENU_BALLS  1
#define MENU_QUAD   2
#define MENU_CPU    3
#define MENU_ARIES3 4
#define MENU_COUNT  5

static void menu_draw(mmlDisplayPixmap *scr, int sel)
{
    static const char *items[MENU_COUNT] = { "3-D STARFIELD", "VMBALLS", "4-MPE QUADRANTS", "CPU AND CACHE", "ARIES 3 SPEED: " };
    char buf[48];
    int i, y;

    clear_screen(scr, CLR_BLACK);
    text(scr, 108, 24, CLR_YELLOW, "NUON SPEEDTEST");
    text(scr, 45, 44, CLR_GREY, "N501 VS NUANCE - SAME SETTINGS");

    y = 70;
    for (i = 0; i < MENU_COUNT; i++)
    {
        strcpy(buf, items[i]);
        if (i == MENU_ARIES3)
            strcat(buf, chip_mode < 0 ? "N.A." : (aries3_on ? "ON" : "OFF"));
        if (i == sel)
        {
            fill_rect(scr, 56, y - 3, 256, 20, CLR_DKBLUE);
            text(scr, 64, y, CLR_WHITE, ">");
        }
        text(scr, 84, y, i == sel ? CLR_WHITE : CLR_GREY, buf);
        y += 20;
    }

    text(scr, 40, 178, CLR_GREY, "D-PAD: CHOOSE    A: START TEST");
    text(scr, 40, 194, CLR_GREY, "START: BACK TO THIS MENU");
    msprintf(buf, "CHIP: %s", chip_tag());
    text(scr, 40, 210, CLR_CYAN, buf);
}

static int menu_run(void)
{
    static int sel = 0;
    int choice;

    screens_show();
    fps_reset();
    for (;;)
    {
        menu_draw(draw_screen(), sel);
        pad_read();

        choice = test_menu_choice();        // Scripted test builds pick a test themselves
        if (choice >= 0)
            return choice;

        if (pad.rep & PAD_UP)
            sel = (sel + MENU_COUNT - 1) % MENU_COUNT;
        if (pad.rep & PAD_DOWN)
            sel = (sel + 1) % MENU_COUNT;
        if (pad.edge & (PAD_A | PAD_START))
        {
            if (sel != MENU_ARIES3)
                return sel;
            if (chip_mode >= 0)
            {
                aries3_on = !aries3_on;
                _CompatibilityMode(aries3_on);
            }
        }
        frame_end();
    }
}

int main(void)
{
    mmlPowerUpGraphics(&gl_sysRes);
    mmlInitGC(&gl_gc, &gl_sysRes);

    // Find out what chip this is, without leaving Aries 2 mode (-1 = Aries 2)
    chip_mode = _CompatibilityMode(0);

    screens_init();
    test_log("boot chip %d\n", chip_mode);

    for (;;)
    {
        switch (menu_run())
        {
        case MENU_STARS:
            stars_run();
            break;
        case MENU_BALLS:
            balls_run();
            break;
        case MENU_QUAD:
            quad_run();
            break;
        case MENU_CPU:
            cpu_run();
            break;
        }
    }
    return 0;
}
