/* The framebuffer is a picture held in memory. We draw the whole frame here,
   then copy it to the terminal once, which avoids flicker. */
#ifndef RENDERER_H
#define RENDERER_H
enum { C_DARK, C_DIM, C_MID, C_WHITE, C_HILITE, C_WATER, C_WARM, C_PINE, C_PINK, C_COUNT };
/* Stand-ins for wave glyphs; the renderer turns them into UTF-8. */
#define GLYPH_APPROX '\001'
#define GLYPH_TRIPLE '\002'
typedef struct { char character; int color; } Pixel;
typedef struct { int width, height; Pixel *pixels; } Frame;

void renderer_init(void);
int  frame_resize(Frame *frame, int width, int height);
void clearBuffer(Frame *frame);
void setPixel(Frame *frame, int x, int y, char character, int color);
void drawText(Frame *frame, int x, int y, const char *text, int color);
void renderBuffer(const Frame *frame);
#endif
