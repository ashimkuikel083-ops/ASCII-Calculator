/* Run with "make test": calculator, result triggers and drawing at many sizes. */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "animation.h"
#include "artwork.h"
#include "calculator.h"
#include "ui.h"

static Calculator run(const char *keys)
{
    Calculator c = {0};
    calc_clear(&c);
    while (*keys) calc_key(&c, *keys++);
    return c;
}

int main(int argc, char **argv)
{
    (void)argv;
    assert(run("2+3*4\n").total == 20);
    assert(run("2+3\n\n").total == 8);
    assert(run("9/0\n").total == 9);
    assert(!strcmp(run("9/0\n").message, "CANNOT DIVIDE BY ZERO"));
    assert(run("-5+1\n").total == -4);
    assert(run("12\b+1\n").total == 2);
    assert(treat_for(run("4+4\n").total) == TREAT_DOUGHNUT);
    assert(treat_for(run("70-1\n").total) == TREAT_LIPS);
    assert(treat_for(run("2.2+5.8\n").total) == TREAT_DOUGHNUT);
    assert(treat_for(run("8.001+0\n").total) == TREAT_NONE);
    assert(run("8\n").last_op == 0);   /* typing 8 is not a calculation */

    Frame f = {0};
    Calculator c = run("4+4\n");
    for (int w = 44; w <= 200; w += 13)
        for (int h = 12; h <= 60; h += 4) {
            assert(frame_resize(&f, w, h));
            Layout l = calculateLayout(w, h, 1.0f);
            UiState ui = {.ghost = "", .uptime = 3};
            Keypad pad = {.amount = 1, .hover = -1};
            for (float t = 0; t < 5; t += 0.7f) {
                clearBuffer(&f);
                Scene s = {t, t, t, t, l.scene_w};
                if (l.scene_w) drawScene(&f, &s);
                apply_glitch(&f, t, l.scene_w);
                draw_ui(&f, &l, &c, &ui);
                drawKeypad(&f, &l, &pad, t);
                draw_treat(&f, TREAT_DOUGHNUT, t, l.scene_w ? l.scene_w : w);
                draw_treat(&f, TREAT_LIPS, t, l.scene_w ? l.scene_w : w);
            }
        }
    if (argc > 1) {                    /* ./tests show: print sample frames */
        for (int k = 0; k < 3; k++) {
            frame_resize(&f, 80, 24);
            Layout l = calculateLayout(80, 24, 0);
            UiState ui = {9, 9, 9, 3, "", 0, 0, 1, 1, 0};
            SwordState sw = {0, -10, 1};
            Scene s = {2, 2, 2, 99, l.scene_w};
            clearBuffer(&f);
            drawScene(&f, &s);
            drawSword(&f, &l, &sw, 100);
            draw_ui(&f, &l, &c, &ui);
            if (k) draw_treat(&f, k == 1 ? TREAT_DOUGHNUT : TREAT_LIPS, 2.5f, l.scene_w);
            for (int y = 0; y < f.height; y++, putchar('\n'))
                for (int x = 0; x < f.width; x++) {
                    char ch = f.pixels[y * f.width + x].character;
                    putchar(ch == 1 ? '~' : ch == 2 ? '=' : ch);
                }
        }
    }
    free(f.pixels);
    puts("all tests passed");
    return 0;
}
