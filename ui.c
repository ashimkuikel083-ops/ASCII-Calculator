#include <stdio.h>
#include <string.h>
#include "artwork.h"
#include "ui.h"

static void drawRight(Frame *frame, const Layout *l, int row, const char *text, int color)
{
    drawText(frame, l->x + CALC_W - (int)strlen(text), l->y + row, text, color);
}

void draw_ui(Frame *frame, const Layout *l, const Calculator *calc, const UiState *ui)
{
    char line[64], result[32] = "";
    int x = l->x, y = l->y;
    int normal = !strcmp(calc->message, "READY") || !strcmp(calc->message, "RESULT") ||
                 !strcmp(calc->message, "INPUT") || !strcmp(calc->message, "OPERATOR");

    drawText(frame, x, y, "CALC.SYS  //  ", 2);
    drawText(frame, x + 14, y, calc->message, normal ? 2 : 3);

    if (calc->has_total && calc->op) {
        snprintf(line, sizeof line, "%.10g ", calc->total);
        drawText(frame, x + CALC_W - 1 - (int)strlen(line), y + 1, line, 2);
        setPixel(frame, x + CALC_W - 1, y + 1, calc->op, 4);      /* active operator */
    } else if (calc->last_op) {
        snprintf(line, sizeof line, "last: %c %.10g", calc->last_op, calc->last_operand);
        drawRight(frame, l, 1, line, 1);
    }
    drawText(frame, x, y + 3, ">", 1);
    snprintf(line, sizeof line, "%s_", calc->entry);
    drawRight(frame, l, 3, line, 3);

    if (calc->has_total) snprintf(result, sizeof result, "%.10g", calc->total);
    /* Only this copy is scrambled; the number itself never changes. */
    int length = (int)strlen(result);
    for (int i = (int)(ui->result_age * 2.0f * (float)length); i < length; i++)
        result[i] = density_char(0.2f + 0.8f * noise_at(i, (int)(ui->result_age * 20.0f), 9));
    drawText(frame, x, y + 5, "=", 1);
    drawRight(frame, l, 5, result, 3);
    if (length && ui->result_age < 0.8f)                          /* brief glow */
        for (int i = 0; i < length; i++)
            setPixel(frame, x + CALC_W - length + i, y + 6, ui->result_age < 0.4f ? '~' : '.', 1);

    if (ui->clear_age < 0.5f && !length) {
        snprintf(line, sizeof line, "%s", ui->ghost);
        for (int i = 0; line[i]; i++)
            if (noise_at(i, 0, 41) < ui->clear_age * 2.0f) line[i] = ' ';
        drawRight(frame, l, 5, line, 1);
    }

    snprintf(line, sizeof line, "glitch %s  wave %s  sword %s  %s", ui->glitch ? "on" : "off",
             ui->waves ? "on" : "off", ui->sword ? "on" : "off", ui->paused ? "held" : "live");
    drawText(frame, x, y + 7, line, 1);
    drawText(frame, x, y + 8, ui->navigating ? "arrows move  enter/space press" : "enter  bksp  c clear  q quit", 1);
    drawText(frame, x, y + 9, "k pad  tab  m  s  t  g  p", 1);
}
