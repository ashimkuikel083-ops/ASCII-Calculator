/* The calculator panel and the separate guide box. */
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "animation.h"
#include "artwork.h"
#include "ui.h"

static void right(Frame *frame, int x, int y, const char *text, int color)
{
    drawText(frame, x + CALC_W - (int)strlen(text), y, text, color);
}

static void draw_calculator(Frame *frame, const Layout *l, const Calculator *calc, const UiState *ui)
{
    char line[64], result[32] = "";
    int x = l->x, y = l->y;
    int normal = !strcmp(calc->message, "READY") || !strcmp(calc->message, "RESULT") ||
                 !strcmp(calc->message, "INPUT") || !strcmp(calc->message, "OPERATOR");

    drawBox(frame, x - 1, y, CALC_W + 2, CALC_H, " CALC.SYS ", C_MID);
    reveal_text(frame, x + 1, y + 1, calc->message, normal ? C_MID : C_PINK, ui->message_age);

    if (calc->has_total && calc->op) {
        snprintf(line, sizeof line, "%.10g %c ", calc->total, calc->op);
        right(frame, x, y + 2, line, C_MID);
    } else if (calc->last_op) {
        snprintf(line, sizeof line, "last: %c %.10g ", calc->last_op, calc->last_operand);
        right(frame, x, y + 2, line, C_DIM);
    }
    drawText(frame, x + 1, y + 3, ">", C_DIM);
    snprintf(line, sizeof line, "%s%c ", calc->entry, fmodf(ui->uptime, 1.0f) < 0.6f ? '_' : ' ');
    right(frame, x, y + 3, line, C_WHITE);

    for (int i = 0; i < 4; i++) {                        /* operator indicators */
        char op = "+-*/"[i];
        int on = calc->op == op;
        snprintf(line, sizeof line, on ? "[%c]" : " %c ", op);
        drawText(frame, x + 6 + i * 7, y + 4, line, on ? C_HILITE : C_DIM);
    }

    if (calc->has_total) snprintf(result, sizeof result, "%.10g", calc->total);
    /* Only this copy is scrambled; the number itself never changes. */
    int length = (int)strlen(result);
    for (int i = (int)(ui->result_age * 2.0f * (float)length); i < length; i++)
        result[i] = density_char(0.2f + 0.8f * noise_at(i, (int)(ui->result_age * 20.0f), 9));
    drawText(frame, x + 1, y + 5, "=", C_DIM);
    right(frame, x, y + 5, result, C_WHITE);
    if (length && ui->result_age < 0.8f)                 /* brief glow */
        for (int i = 0; i < length; i++)
            setPixel(frame, x + CALC_W - length + i, y + 6, ui->result_age < 0.4f ? '~' : '.', C_WARM);

    if (ui->clear_age < 0.5f && !length) {
        snprintf(line, sizeof line, "%s", ui->ghost);
        for (int i = 0; line[i]; i++)
            if (noise_at(i, 0, 41) < ui->clear_age * 2.0f) line[i] = ' ';
        right(frame, x, y + 5, line, C_DIM);
    }
}

/* Rotating messages: type in, hold, erase, then a small ember animation. */
static void draw_tip(Frame *frame, int x, int y, float uptime)
{
    static const char *const tips[] = {"Operations run left to right.", "Enter again repeats the last one.",
                                       "Some answers hide a surprise.", "Press T and watch the sky."};
    float age = fmodf(uptime, 6.0f);
    const char *tip = tips[(int)(uptime / 6.0f) % 4];
    if (age > 5.2f) {
        static const char *const ember[] = {".  o  O", "o  O  .", "O  .  o"};
        drawText(frame, x + 13, y, ember[(int)(age * 8.0f) % 3], C_WARM);
        return;
    }
    reveal_text(frame, x, y, tip, age > 4.6f ? C_DARK : C_DIM, age);
}

static void draw_guide(Frame *frame, const Layout *l, const UiState *ui)
{
    if (!l->show_guide) {
        drawText(frame, l->x, l->guide_y, "g p m s t k tab | c clear | q quit", C_DIM);
        return;
    }
    char rows[3][40];
    int x = l->x, y = l->guide_y;
    drawBox(frame, x - 1, y, CALC_W + 2, GUIDE_H, " GUIDE / CONTROLS ", C_WATER);
    drawText(frame, x + 1, y + 1, "0-9 . type       + - * / operate", C_MID);
    drawText(frame, x + 1, y + 2, "Enter equals     Bksp/Del erase", C_MID);
    drawText(frame, x + 1, y + 3, "C clear          Q/Esc quit", C_MID);
    snprintf(rows[0], sizeof rows[0], "G glitch %-7s P %s", ui->glitch ? "on" : "off", ui->paused ? "paused" : "running");
    snprintf(rows[1], sizeof rows[1], "M water  %-7s S motion %s", ui->waves ? "on" : "off", ui->sword ? "on" : "off");
    snprintf(rows[2], sizeof rows[2], "K keypad         T special");
    for (int i = 0; i < 3; i++) drawText(frame, x + 1, y + 4 + i, rows[i], C_MID);
    drawText(frame, x + 1, y + 7, ui->navigating ? "Arrows move, Enter/Space press" : "Tab  keypad navigation", C_MID);
    draw_tip(frame, x + 1, y + 8, ui->uptime);
}

void draw_ui(Frame *frame, const Layout *layout, const Calculator *calc, const UiState *ui)
{
    draw_calculator(frame, layout, calc, ui);
    draw_guide(frame, layout, ui);
}
