#include "animation.h"
#include "artwork.h"

/* Shifts a few rows sideways in short bursts and swaps a few characters.
   "tick" changes 8 times per second, so the effect never strobes per frame. */
void apply_glitch(Frame *frame, float time)
{
    int tick = (int)(time * 8.0f);
    if (tick % 29 < 3) {                       /* brief burst every ~3.6 s */
        for (int band = 0; band < 3; band++) {
            int y = (int)(noise_at(band, tick, 11) * (float)(frame->height - 1));
            int shift = 2 + (int)(noise_at(band, tick, 12) * 8.0f);
            Pixel *row = frame->pixels + y * frame->width;   /* address of row y */
            for (int x = frame->width - 1; x >= shift; x--) row[x] = row[x - shift];
        }
    }
    for (int i = 0; i < frame->width * frame->height / 150; i++) {
        int x = (int)(noise_at(i, tick, 3) * (float)(frame->width - 1));
        int y = (int)(noise_at(i, tick, 4) * (float)(frame->height - 1));
        setPixel(frame, x, y, density_char(noise_at(i, tick, 5)), 1);
    }
}

/* Exit effect: erase a growing fraction of cells. */
void apply_dissolve(Frame *frame, float amount)
{
    for (int y = 0; y < frame->height; y++)
        for (int x = 0; x < frame->width; x++)
            if (noise_at(x, y, 21) < amount) setPixel(frame, x, y, ' ', 0);
}
