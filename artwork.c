#include <math.h>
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

/* Sine waves that bend each other give an organic, flowing field. */
void drawBackground(Frame *frame, float time)
{
    for (int y = 0; y < frame->height; y++)
        for (int x = 0; x < frame->width; x++) {
            float bend = sinf((float)y * 0.19f + time * 0.6f) * 4.0f;
            float a = sinf(((float)x + bend) * 0.11f + time * 0.4f);
            float b = cosf((float)y * 0.27f - time * 0.3f + a * 2.0f);
            float turn = time * 0.07f;
            float swell = sinf(((float)x * cosf(turn) + (float)y * 2.0f * sinf(turn)) * 0.06f - time * 0.5f);
            float depth = 0.6f + 0.4f * (float)y / (float)frame->height;
            float value = (0.30f + 0.15f * a * b + 0.13f * swell) * depth + 0.16f * (noise_at(x, y, 1) - 0.5f);
            setPixel(frame, x, y, density_char(value), value > 0.42f ? 1 : 0);
        }
    for (int i = 0; i < frame->width * frame->height / 220; i++) {   /* particles */
        float speed = 1.0f + 3.0f * noise_at(i, 1, 51);
        int px = (int)(noise_at(i, 2, 51) * (float)frame->width + time * speed) % frame->width;
        int py = (int)(noise_at(i, 3, 51) * (float)(frame->height - 1) + sinf(time * 0.4f + (float)i));
        setPixel(frame, px, py, speed > 2.5f ? '+' : '.', 2);
    }
}

/* How deep (u,v) is inside an ellipse: 1 at the centre, <= 0 outside. */
static float ellipse(float u, float v, float cu, float cv, float ru, float rv)
{
    float du = (u - cu) / ru, dv = (v - cv) / rv;
    return 1.0f - du * du - dv * dv;
}

/* A bust built from ellipses, lit from a slowly moving side light. */
void drawAsciiArt(Frame *frame, float time, float reveal, float centre, int limit)
{
    float height = (float)frame->height;
    float light = sinf(time * 0.5f) * 0.6f - 0.3f;

    for (int y = 0; y < frame->height; y++)
        for (int x = 0; x < limit && x < frame->width; x++) {
            float v = (float)y / height;
            /* Cells are about twice as tall as wide, hence the 2.0. */
            float u = ((float)x - centre) / (height * 2.0f) + 0.008f * sinf(v * 9.0f + time);
            float head  = ellipse(u, v, 0.0f, 0.31f, 0.17f, 0.24f);
            float neck  = ellipse(u, v, 0.02f, 0.57f, 0.09f, 0.17f);
            float torso = ellipse(u, v, 0.0f, 1.08f, 0.46f, 0.43f);
            float depth = fmaxf(head, fmaxf(neck, torso));
            if (depth <= 0.0f || noise_at(x, y, 7) > reveal) continue;

            float shade = 0.35f + 0.5f * sqrtf(depth) + u * light * 2.2f;
            shade += 0.16f * sinf(v * 55.0f + sinf(u * 18.0f + time) * 3.0f); /* contour lines */
            if (ellipse(u, v, -0.065f, 0.29f, 0.045f, 0.028f) > 0 ||
                ellipse(u, v,  0.065f, 0.29f, 0.045f, 0.028f) > 0) shade *= 0.2f; /* eyes */
            shade += 0.2f * (noise_at(x, y, (int)(time * 3.0f)) - 0.5f);
            int color = shade > 0.8f ? 3 : shade > 0.5f ? 2 : 1;
            setPixel(frame, x, y, density_char(shade), color);
        }
}
