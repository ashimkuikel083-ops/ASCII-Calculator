#include <math.h>
#include <string.h>
#include "animation.h"
#include "artwork.h"

/* The tiny tolerance only absorbs rounding, e.g. from decimal arithmetic. */
Treat treat_for(double result)
{
    if (fabs(result - 8.0) < 1e-12) return TREAT_DOUGHNUT;
    if (fabs(result - 69.0) < 1e-12) return TREAT_LIPS;
    return TREAT_NONE;
}

void reveal_text(Frame *frame, int x, int y, const char *text, int color, float age)
{
    int shown = age < 0 ? 0 : (int)fminf(age * 40.0f, 1000.0f);
    for (int i = 0; text[i] && i < shown; i++)          /* newest letters are faint */
        setPixel(frame, x + i, y, text[i], shown - i < 3 ? C_DIM : color);
}

/* A centred picture that fades in and out cell by cell. */
static void faded(Frame *f, int x, int y, const char *const *rows, int count, int color, float alpha)
{
    for (int r = 0; r < count; r++)
        for (int i = 0; rows[r][i]; i++)
            if (noise_at(i, r, 71) < alpha)
                setPixel(f, x + i, y + r, rows[r][i], alpha < 0.7f ? C_DIM : color);
}

void draw_treat(Frame *frame, Treat treat, float age, int width)
{
    if (treat == TREAT_NONE || age < 0 || age >= TREAT_SECONDS) return;
    float alpha = fminf(1.0f, fminf(age / 0.5f, (TREAT_SECONDS - age) / 0.6f));
    float ease = 1.0f - fminf(1.0f, age / 1.2f);
    ease = ease * ease * ease;                          /* fast start, gentle stop */
    int y = frame->height / 2 - 5, cx = width / 2;
    const char *message;
    if (alpha > 0.3f)                                   /* quiet backdrop */
        for (int r = -1; r < 12; r++)
            for (int c = -19; c <= 19; c++)
                setPixel(frame, cx + c, y + r, r == -1 || r == 11 ? '-' : ' ', C_DIM);

    if (treat == TREAT_DOUGHNUT) {                      /* a tray offered from the left */
        static const char *const nut[] = {"  .-\"\"-.  ", " /;'.~,;\\ ", "|:, () ';|", " \\_    _/ ", "   '--'   "};
        static const char *const tray[] = {"\\================================/", " `------------------------------' "};
        int x = cx - 17 - (int)(ease * (float)(cx + 20));
        int bob = age > 1.2f && sinf(age * 5.0f) > 0;
        for (int i = 0; i < 3; i++) faded(frame, x + 2 + i * 10, y + 1 - bob, nut, 5, i == 1 ? C_PINK : C_WARM, alpha);
        faded(frame, x, y + 6 - bob, tray, 2, C_WHITE, alpha);
        message = "EIGHT! Fresh doughnuts, just for you.";
    } else {
        static const char *const lips[] = {
            "   .-~~~-.   .-~~~-.   ",
            " .'#######`-'#######`. ",
            "<~~~~~~~~-----~~~~~~~~>",
            " `.%%%%%%%%%%%%%%%%%.' ",
            "   `-.%%%%%%%%%%%.-'   ",
            "      `~-------~'      "};
        int lift = (int)(ease * 6.0f);
        faded(frame, cx - 11, y + lift, lips, 6, C_PINK, alpha);
        for (int i = 0; i < 8; i++) {                   /* little hearts float up */
            float life = fmodf(age * 0.5f + (float)i * 0.13f, 1.0f);
            if (alpha > 0.7f) setPixel(frame, cx - 16 + i * 4 + (int)(2.0f * sinf(age * 3.0f + (float)i)),
                                       y + 6 - (int)(life * 9.0f), i % 2 ? '*' : 'v', C_PINK);
        }
        message = "69... nice. *mwah*";
    }
    if (alpha > 0.5f)
        reveal_text(frame, cx - (int)strlen(message) / 2, y + 9, message, C_WHITE, age - 0.4f);
}

/* Shifts a few campsite rows sideways in short bursts. */
void apply_glitch(Frame *frame, float time, int width)
{
    int tick = (int)(time * 8.0f);
    if (tick % 29 >= 3 || width < 1) return;            /* brief burst every ~3.6 s */
    for (int band = 0; band < 3; band++) {
        int y = (int)(noise_at(band, tick, 11) * (float)(frame->height - 1));
        int shift = 2 + (int)(noise_at(band, tick, 12) * 6.0f);
        Pixel *row = frame->pixels + y * frame->width;
        for (int x = width - 1; x >= shift; x--) row[x] = row[x - shift];
    }
}

/* Start-up and exit effect: erase a fraction of cells. */
void apply_dissolve(Frame *frame, float amount)
{
    for (int y = 0; y < frame->height; y++)
        for (int x = 0; x < frame->width; x++)
            if (noise_at(x, y, 21) < amount) setPixel(frame, x, y, ' ', C_DARK);
}
