#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "artwork.h"
#include "effects.h"

/* Fixed pool: the oldest slot is reused, so no allocation per ripple. */
void spawnRipple(Effects *fx, float x, float y, float amplitude, double now)
{
    fx->ripples[fx->next] = (Ripple){x, y, amplitude, now, 1};
    fx->next = (fx->next + 1) % MAX_RIPPLES;
}

/* Height of one ripple: a sine wave, strongest at a front moving outward. */
static float sampleRipple(const Ripple *r, float distance, float age)
{
    float front = distance - 18.0f * age;           /* cells per second */
    if (fabsf(front) > 6.0f) return 0.0f;
    return r->amplitude * expf(-1.8f * age) * expf(-front * front / 10.0f) * sinf(front * 1.3f);
}

/* Bends the picture: each cell copies from a point nearer or farther away. */
int drawMouseEffects(Effects *fx, Frame *frame, double now)
{
    int size = frame->width * frame->height, live = 0;
    for (int i = 0; i < MAX_RIPPLES; i++) {
        if (now - fx->ripples[i].start_time > 2.5) fx->ripples[i].active = 0;
        live |= fx->ripples[i].active;
    }
    if (!live) return 1;
    if (size != fx->size) {
        Pixel *p = realloc(fx->scratch, (size_t)size * sizeof *p);
        if (!p) return 0;
        fx->scratch = p;
        fx->size = size;
    }
    memcpy(fx->scratch, frame->pixels, (size_t)size * sizeof *fx->scratch);

    for (int y = 0; y < frame->height; y++)
        for (int x = 0; x < frame->width; x++) {
            float sx = (float)x, sy = (float)y, total = 0;
            for (int i = 0; i < MAX_RIPPLES; i++) {
                const Ripple *r = &fx->ripples[i];
                if (!r->active) continue;
                /* Cells are about 2x taller than wide, so double dy. */
                float dx = (float)x - r->x, dy = ((float)y - r->y) * 2.0f;
                float d = sqrtf(dx * dx + dy * dy);
                if (d < 0.5f) continue;             /* avoid dividing by zero */
                float w = sampleRipple(r, d, (float)(now - r->start_time));
                sx += 3.0f * w * dx / d;
                sy += 1.5f * w * dy / d;
                total += w;
            }
            if (fabsf(total) < 0.04f) continue;
            int ix = (int)lroundf(sx), iy = (int)lroundf(sy);
            if (ix < 0) ix = 0;
            if (iy < 0) iy = 0;
            if (ix >= frame->width) ix = frame->width - 1;
            if (iy >= frame->height) iy = frame->height - 1;
            Pixel p = fx->scratch[iy * frame->width + ix];
            if (total > 0.2f) {
                p.color = p.color < 2 ? p.color + 1 : 3;
                p.character = density_char(0.25f + total * 0.6f);
            }
            setPixel(frame, x, y, p.character, p.color);
        }
    return 1;
}
