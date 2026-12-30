/* The framebuffer is a picture held in memory. We draw the whole frame here,
   then copy it to the terminal once, which avoids flicker. */
#ifndef RENDERER_H
#define RENDERER_H
typedef struct { char character; int color; } Pixel;  /* color: 0 dark .. 3 white, 4 highlight */
typedef struct { int width, height; Pixel *pixels; } Frame;

void renderer_init(void);
int  frame_resize(Frame *frame, int width, int height);
void clearBuffer(Frame *frame);
void setPixel(Frame *frame, int x, int y, char character, int color);
void drawText(Frame *frame, int x, int y, const char *text, int color);
void renderBuffer(const Frame *frame);
#endif
