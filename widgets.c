#include <math.h>
#include <string.h>
#include "artwork.h"
#include "widgets.h"

/* All positions come from here. keypad_amount slides 0..1 as the pad opens. */
Layout calculateLayout(int width, int height, float keypad_amount)
{
    Layout l = {0};
    l.show_art = width >= 90;
    l.show_keypad = keypad_amount > 0 && height >= CALC_H + 6;
    float pad = l.show_keypad ? keypad_amount : 0.0f;
    l.show_sword = height >= CALC_H + 4 + (l.show_keypad ? 6 : 0);
    int sword = l.show_sword ? 4 : 0;
    l.x = l.show_art ? width - CALC_W - width / 10 : (width - CALC_W) / 2;
    l.y = (int)((float)(height - CALC_H - sword) / 2.0f - 3.0f * pad) + sword;
    if (l.y < sword) l.y = sword;
    l.art_x = l.x / 2;
    return l;
}

/* Thins the background gradually near the calculator instead of a hard box. */
void fade_region(Frame *frame, const Layout *l)
{
    int top = l->y - (l->show_sword ? 4 : 0);
    int bottom = l->y + CALC_H + (l->show_keypad ? 6 : 0) - 1;
    for (int y = 0; y < frame->height; y++)
        for (int x = 0; x < frame->width; x++) {
            float dx = fmaxf(0, fmaxf((float)(l->x - 1 - x), (float)(x - l->x - CALC_W)));
            float dy = fmaxf(0, fmaxf((float)(top - y), (float)(y - bottom))) * 2.0f;
            float keep = sqrtf(dx * dx + dy * dy) / 9.0f;
            if (keep < 1.0f && noise_at(x, y, 31) >= keep * keep) setPixel(frame, x, y, ' ', 0);
        }
}

void drawSword(Frame *frame, const Layout *l, const SwordState *s, double now)
{
    static const char *art[3] = {"       |\\", "(@)=###| >=======================>", "       |/"};
    if (!l->show_sword) return;
    int x = l->x + 1 + (int)lround(sin(s->phase * 0.9));
    int y = l->y - 4 + (sin(s->phase * 0.6) > 0.6);
    for (int row = 0; row < 3; row++)
        for (int i = 0; art[row][i]; i++)
            if (art[row][i] != ' ') setPixel(frame, x + i, y + row, art[row][i], 2);

    double age = now - s->effect_start;               /* T: one bright sweep */
    int glint = 10 + (int)fmod(s->phase * 6.0, 40.0);
    if (age < 0.8) glint = 10 + (int)(age / 0.8 * 24.0);
    for (int i = glint; i < glint + 3; i++)
        if (i >= 10 && i < 33) setPixel(frame, x + i, y + 1, age < 0.8 ? '#' : '=', 3);
}

static const char *labels[KEY_COUNT] = {"7","8","9","/","4","5","6","*","1","2","3","-",
                                        "0",".","=","+","CLEAR","DEL"};

/* Screen position and width of one key. Drawing and clicking share this. */
static void key_box(const Layout *l, int i, int *x, int *y, int *w)
{
    *x = l->x + (i < 16 ? (i % 4) * 7 : (i - 16) * 14);
    *y = l->y + CALC_H + 1 + i / 4;
    *w = i < 16 ? 5 : (int)strlen(labels[i]) + 4;
}

void drawKeypad(Frame *frame, const Layout *l, const Keypad *pad, double now)
{
    if (!l->show_keypad) return;
    for (int i = 0; i < KEY_COUNT; i++) {
        if ((float)i >= pad->amount * KEY_COUNT) break;      /* reveal key by key */
        int x, y, w;
        key_box(l, i, &x, &y, &w);
        int lit = (pad->navigating && i == pad->selected) || i == pad->hover;
        int pressed = i == pad->pressed && now - pad->press_time < 0.18;
        drawText(frame, x, y, pressed ? "<" : "[", lit ? 3 : 1);
        drawText(frame, x + 2, y, labels[i], pressed || lit ? 4 : 2);
        drawText(frame, x + w - 1, y, pressed ? ">" : "]", lit ? 3 : 1);
    }
}

int keypad_hit(const Layout *l, int mx, int my)
{
    if (!l->show_keypad) return -1;
    for (int i = 0; i < KEY_COUNT; i++) {
        int x, y, w;
        key_box(l, i, &x, &y, &w);
        if (my == y && mx >= x && mx < x + w) return i;
    }
    return -1;
}

int keypad_code(int i)
{
    static const char codes[] = "789/456*123-0.\n+c\b";
    return i >= 0 && i < KEY_COUNT ? codes[i] : 0;
}

void keypad_move(Keypad *pad, int dx, int dy)
{
    int next = pad->selected + dx + 4 * dy;
    if (next >= KEY_COUNT) next = KEY_COUNT - 1;
    if (next >= 0) pad->selected = next;
}
