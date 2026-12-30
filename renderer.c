#include <ncurses.h>
#include <stdlib.h>
#include "renderer.h"

void renderer_init(void)
{
    if (!has_colors()) return;
    start_color();
    const int greys[4] = {238, 243, 249, 231};   /* 256-color greyscale */
    for (int i = 0; i < 4; i++)
        init_pair((short)(i + 1), (short)(COLORS >= 256 ? greys[i] : COLOR_WHITE), COLOR_BLACK);
}

int frame_resize(Frame *frame, int width, int height)
{
    if (width == frame->width && height == frame->height) return 1;
    /* malloc-family calls return a pointer to new memory, or NULL on failure. */
    Pixel *pixels = realloc(frame->pixels, (size_t)width * (size_t)height * sizeof *pixels);
    if (!pixels) return 0;
    frame->pixels = pixels;
    frame->width = width;
    frame->height = height;
    return 1;
}

/* A 2D picture stored in a 1D array: index = y * width + x. */
void setPixel(Frame *frame, int x, int y, char character, int color)
{
    if (x < 0 || y < 0 || x >= frame->width || y >= frame->height) return;
    frame->pixels[y * frame->width + x] = (Pixel){character, color};
}

void clearBuffer(Frame *frame)
{
    for (int y = 0; y < frame->height; y++)
        for (int x = 0; x < frame->width; x++) setPixel(frame, x, y, ' ', 0);
}

void drawText(Frame *frame, int x, int y, const char *text, int color)
{
    for (int i = 0; text[i]; i++) setPixel(frame, x + i, y, text[i], color);
}

/* ncurses compares with the previous screen and sends only what changed. */
void renderBuffer(const Frame *frame)
{
    for (int y = 0; y < frame->height; y++)
        for (int x = 0; x < frame->width; x++) {
            Pixel p = frame->pixels[y * frame->width + x];
            chtype look = (chtype)(unsigned char)p.character | COLOR_PAIR(p.color + 1);
            if (COLORS < 256 && p.color == 0) look |= A_DIM;
            if (p.color == 3) look |= A_BOLD;
            if (p.color == 4) look = (chtype)(unsigned char)p.character | COLOR_PAIR(4) | A_REVERSE | A_BOLD;
            mvaddch(y, x, look);
        }
    refresh();
}
