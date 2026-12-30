/* The night-time campsite. Layers are drawn back to front. Everything is a
   function of time, so motion is smooth and nothing is allocated. */
#include <math.h>
#include <string.h>
#include "artwork.h"

char density_char(float value)
{
    static const char ramp[] = " .,:;~-+=*xXoO%#@MW";
    int last = (int)sizeof ramp - 2;
    int index = (int)(value * (float)last);
    if (index < 0) index = 0;
    if (index > last) index = last;
    return ramp[index];
}

/* Repeatable "random" number 0..1: same inputs always give the same output. */
float noise_at(int x, int y, int seed)
{
    unsigned n = (unsigned)x * 374761393u + (unsigned)y * 668265263u + (unsigned)seed * 2246822519u;
    n = (n ^ (n >> 13)) * 1274126177u;
    return (float)((n ^ (n >> 16)) & 1023u) / 1023.0f;
}

/* setPixel limited to the campsite's columns. */
static void put(Frame *f, const Scene *s, int x, int y, char c, int color)
{
    if (x >= 0 && x < s->width) setPixel(f, x, y, c, color);
}

/* Draws text rows. Spaces inside the outline are solid; outside, transparent. */
static void sprite(Frame *f, const Scene *s, int x, int y, const char *const *rows, int count, int color)
{
    for (int r = 0; r < count; r++) {
        int first = (int)strspn(rows[r], " "), last = (int)strlen(rows[r]) - 1;
        while (last >= 0 && rows[r][last] == ' ') last--;
        for (int i = first; i <= last; i++) put(f, s, x + i, y + r, rows[r][i], color);
    }
}

static void sky(Frame *f, const Scene *s, int ground)
{
    for (int i = 0; i < s->width * ground / 28; i++) {       /* twinkling stars */
        int x = (int)(noise_at(i, 0, 61) * (float)s->width);
        int y = (int)(noise_at(i, 1, 61) * (float)ground * 0.7f);
        float glow = sinf(s->twinkle * (0.6f + noise_at(i, 2, 61)) + (float)i);
        put(f, s, x, y, glow > 0.85f ? '*' : glow > 0.2f ? '+' : '.',
            glow > 0.85f ? C_WHITE : C_DIM);
    }
    static const char *const moon[] = {"  _..._  ", " /@@%#:. ", "|@@%#:   ", " \\@@%#:' ", "  `---'  "};
    int mx = s->width * 2 / 3, my = 1;
    float breathe = 0.5f + 0.5f * sinf(s->twinkle * 0.8f);
    for (int y = -1; y < 7; y++)                             /* soft halo */
        for (int x = -5; x < 14; x++) {
            float dx = (float)(x - 4) / 9.0f, dy = (float)(y - 2) / 4.0f;
            float d = dx * dx + dy * dy;
            if (d < 1.0f && noise_at(x, y, 62) < (1.0f - d) * (0.25f + 0.15f * breathe))
                put(f, s, mx + x, my + y, '.', C_DIM);
        }
    for (int r = 0; r < 5; r++)                              /* solid disc over stars */
        for (int i = 0; moon[r][i]; i++)
            if (moon[r][i] != ' ') put(f, s, mx + i, my + r, moon[r][i], C_WARM);

    for (int c = 0; c < 2; c++) {                            /* clouds drift left */
        int span = s->width + 24;
        float travel = s->motion * (0.7f + 0.5f * (float)c) + (float)(c * 29);
        int x = span - (int)fmodf(travel, (float)span) - 12, y = 2 + c * 4;
        if (y < ground - 6) {
            static const char *const cloud[] = {"   .--~~-.  ", " (~  ~  ~ )_"};
            sprite(f, s, x, y, cloud, 2, C_DIM);
        }
    }
    if (s->special < 1.6f)                                   /* T: shooting star */
        for (int i = 0; i < 7; i++) {
            float head = s->special / 1.6f * (float)s->width - (float)i;
            if (head >= 0) put(f, s, (int)head, 1 + (int)(head * 0.2f), i ? '-' : '*', i < 3 ? C_WHITE : C_DIM);
        }
}

static void land(Frame *f, const Scene *s, int ground, int left)
{
    int previous = 0;
    for (int x = -1; x < s->width; x++) {                    /* mountain ridge */
        float h = 3.0f + 2.0f * sinf((float)x * 0.21f) + 1.2f * sinf((float)x * 0.47f + 2.0f);
        int top = ground - 7 - (int)h;
        char c = top < previous ? '/' : top > previous ? '\\' : '_';
        previous = top;
        put(f, s, x, top, c, C_DIM);
        for (int y = top + 1; y < ground; y++) put(f, s, x, y, ' ', C_DARK);   /* hides stars */
    }
    static const char *const pine[] = {"  ^  ", " /|\\ ", "//|\\\\", "  |  "};
    int sway = sinf(s->motion * 0.9f) > 0.7f;
    for (int x = 0; x < s->width; x += 13) {                 /* pine trees */
        int px = x + (int)(noise_at(x, 0, 64) * 6.0f);
        if (px > left - 5 && px < left + 40) continue;       /* keep the camp clear */
        sprite(f, s, px + sway, ground - 4, pine, 2, C_PINE);
        sprite(f, s, px, ground - 2, pine + 2, 2, C_PINE);
    }
    for (int x = 0; x < s->width; x++) {                     /* grass in the wind */
        float wind = sinf((float)x * 0.35f - s->motion * 2.0f);
        float n = noise_at(x, ground, 65);
        put(f, s, x, ground, n < 0.3f ? (wind > 0.3f ? '/' : wind < -0.3f ? '\\' : '|') : '_', C_PINE);
    }
}

/* Two currents run in opposite directions; moonlight shimmers on top. */
static void river(Frame *f, const Scene *s, int ground)
{
    int rows = f->height - ground - 1, moon_x = s->width * 2 / 3 + 4;
    for (int r = 0; r < rows; r++) {
        int y = ground + 1 + r;
        float dir = r % 3 == 2 ? -1.0f : 1.0f;
        for (int x = 0; x < s->width; x++) {
            float phase = ((float)x + (float)(r * 5)) * 0.45f - dir * s->water * (2.0f + 0.3f * (float)r);
            float wave = sinf(phase) + 0.6f * sinf(phase * 0.37f + (float)r);
            char c = wave > 1.1f ? GLYPH_TRIPLE : wave > 0.45f ? GLYPH_APPROX : wave > -0.3f ? '~' : wave > -1.0f ? '-' : ' ';
            int color = wave > 0.45f ? C_WATER : C_DIM;
            if (fabsf((float)(x - moon_x)) < 2.0f + (float)r * 0.6f && wave > 0.0f) color = C_WARM;
            put(f, s, x, y, c, color);
        }
    }
}

static void tent(Frame *f, const Scene *s, int cx, int ground)
{
    const int h = 8;
    int top = ground - h + 1;
    for (int r = 0; r < h; r++) {
        int y = top + r, door = r > 2 ? (r - 1) / 2 : -1;
        for (int d = -r; d <= r; d++) {
            char c = d < 0 ? (noise_at(d, r, 66) < 0.7f ? ':' : ';') : '.';  /* lit / shaded side */
            int color = d < 0 ? C_MID : C_DIM;
            if (door >= 0 && d >= -door && d <= door) {      /* lantern-lit doorway */
                float flicker = noise_at(d, r, (int)(s->motion * 5.0f));
                c = flicker > 0.75f ? '"' : ' ';
                color = C_WARM;
                if (d == -door) c = sinf(s->motion * 1.7f + (float)r * 0.5f) > 0.4f ? ')' : '|';
                if (d == door) c = '|';
            }
            put(f, s, cx + d, y, c, color);
        }
        put(f, s, cx - r - 1, y, '/', C_WHITE);
        put(f, s, cx + r + 1, y, '\\', C_WHITE);
    }
    put(f, s, cx, top - 1, '|', C_WHITE);                    /* pole and pennant */
    int gust = sinf(s->motion * 3.0f) > 0;
    put(f, s, cx + 1, top - 1, gust ? '~' : '-', C_PINK);
    put(f, s, cx + 2, top - 1, gust ? '>' : '~', C_PINK);
}

static void camp(Frame *f, const Scene *s, int left, int ground)
{
    tent(f, s, left + 9, ground);

    static const char *const fire_a[] = {"  ) ", " )\\( ", "=##="};
    static const char *const fire_b[] = {" (  ", " (/) ", "=##="};
    int step = (int)(s->motion * 5.0f) & 1;
    sprite(f, s, left + 19, ground - 2, step ? fire_a : fire_b, 3, C_WARM);
    for (int i = 0; i < 6; i++) {                            /* sparks rise, smoke drifts */
        float life = fmodf(s->motion * 0.45f + (float)i / 6.0f, 1.0f);
        int x = left + 20 + (int)(life * 4.0f + sinf(life * 9.0f + (float)i));
        put(f, s, x, ground - 3 - (int)(life * 6.0f), life < 0.4f ? '\'' : '.', life < 0.4f ? C_WARM : C_DIM);
    }

    int blink = fmodf(s->motion, 4.3f) < 0.2f, ear = fmodf(s->motion, 7.0f) < 0.4f;
    const char *pet[4];
    pet[0] = ear ? " /^-~\\ " : " /^-^\\ ";
    pet[1] = blink || s->special < 1.6f ? "( -.- )" : "( o.o )";
    pet[2] = " /> <\\ ";
    pet[3] = sinf(s->motion * 4.0f) > 0 ? "(_| |_)~" : "(_| |_)_";
    sprite(f, s, left + 24, ground - 3, pet, 4, C_WHITE);

    static const char *const chair[] = {"|    ", "|    ", "|====", "|/ \\|", "/   \\"};
    sprite(f, s, left + 34, ground - 4, chair, 5, C_MID);
}

static void wildlife(Frame *f, const Scene *s, int ground)
{
    for (int i = 0; i < s->width / 14; i++) {                 /* fireflies wander */
        float t = s->motion * 0.3f + (float)i * 2.4f;
        int x = (int)(noise_at(i, 0, 67) * (float)s->width + 4.0f * sinf(t));
        int y = ground - 2 - (int)(noise_at(i, 1, 67) * 7.0f + 1.5f * cosf(t * 1.7f));
        if (sinf(t * 3.0f) > 0) put(f, s, x, y, '*', C_WARM);
    }
    for (int i = 0; i < 3; i++) {                            /* leaves fall diagonally */
        float fall = fmodf(s->motion * 0.08f + (float)i * 0.37f, 1.0f);
        int x = (int)(noise_at(i, 2, 68) * (float)s->width + fall * 14.0f + 2.0f * sinf(fall * 20.0f));
        put(f, s, x, (int)(fall * (float)ground), ',', C_PINE);
    }
}

void drawScene(Frame *frame, const Scene *scene)
{
    int rows = frame->height / 4;
    if (rows < 2) rows = 2;
    int ground = frame->height - rows - 1;
    int left = (scene->width - 39) / 2;
    if (left < 0) left = 0;
    sky(frame, scene, ground);
    land(frame, scene, ground, left);
    wildlife(frame, scene, ground);
    camp(frame, scene, left, ground - 1);
    river(frame, scene, ground);
}
