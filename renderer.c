#include <langinfo.h>
#include <ncurses.h>
#include <stdlib.h>
#include <string.h>
#include "renderer.h"

static int unicode;   /* true when the terminal locale is UTF-8 */

void renderer_init(void)
{
    unicode = !strcmp(nl_langinfo(CODESET), "UTF-8");
    if (!has_colors()) return;
    start_color();
    /* Order follows the enum in renderer.h: 256-colour value, 8-colour fallback. */
    static const short shades[C_COUNT][2] = {
        {238, COLOR_WHITE}, {243, COLOR_WHITE}, {249, COLOR_WHITE}, {231, COLOR_WHITE},
        {231, COLOR_WHITE}, {74, COLOR_CYAN},   {222, COLOR_YELLOW}, {65, COLOR_GREEN},
        {211, COLOR_MAGENTA}};
    for (int i = 0; i < C_COUNT; i++)
        init_pair((short)(i + 1), shades[i][COLORS >= 256 ? 0 : 1], COLOR_BLACK);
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
            attr_t style = (attr_t)COLOR_PAIR(p.color + 1);
            if (COLORS < 256 && p.color <= C_DIM) style |= A_DIM;
            if (p.color == C_WHITE) style |= A_BOLD;
            if (p.color == C_HILITE) style |= A_REVERSE | A_BOLD;
            if (p.character == GLYPH_APPROX || p.character == GLYPH_TRIPLE) {
                int triple = p.character == GLYPH_TRIPLE;
                attrset((int)style);
                mvaddstr(y, x, unicode ? (triple ? "\u224B" : "\u2248") : (triple ? "=" : "~"));
                attrset(0);
            } else {
                mvaddch(y, x, (chtype)(unsigned char)p.character | (chtype)style);
            }
        }
    refresh();
}
