#include <stdio.h>
#include <string.h>
#include "artwork.h"
#include "ui.h"

void draw_ui(Frame *frame, const Calculator *calc, float result_age, int glitch, int paused)
{
    int left = frame->width - 38, top = frame->height / 2 - 5;
    char line[64], result[32] = "";

    for (int y = top - 1; y < top + 11; y++)          /* quiet area for legibility */
        for (int x = left - 2; x < left + 36; x++) setPixel(frame, x, y, ' ', 0);

    drawText(frame, left, top, "CALC.SYS  //  " , 2);
    drawText(frame, left + 14, top, calc->message, 2);

    if (calc->has_total && calc->op) {
        snprintf(line, sizeof line, "%.10g %c", calc->total, calc->op);
        drawText(frame, left, top + 2, line, 2);
    } else if (calc->last_op) {
        snprintf(line, sizeof line, "last: %c %.10g", calc->last_op, calc->last_operand);
        drawText(frame, left, top + 2, line, 1);
    }
    drawText(frame, left, top + 4, "> ", 1);
    drawText(frame, left + 2, top + 4, calc->entry, 3);
    drawText(frame, left + 2 + (int)strlen(calc->entry), top + 4, "_", 2);

    if (calc->has_total) snprintf(result, sizeof result, "%.10g", calc->total);
    /* Reveal: digits settle from left to right over 0.5 seconds. */
    int settled = (int)(result_age * 2.0f * (float)strlen(result));
    for (int i = settled; i < (int)strlen(result); i++)
        result[i] = density_char(noise_at(i, (int)(result_age * 20.0f), 9));
    drawText(frame, left, top + 6, "= ", 1);
    drawText(frame, left + 2, top + 6, result, 3);

    snprintf(line, sizeof line, "glitch %s / motion %s", glitch ? "on" : "off", paused ? "held" : "live");
    drawText(frame, left, top + 8, line, 1);
    drawText(frame, left, top + 9, "enter  bksp  c  g  p  q", 1);
}
