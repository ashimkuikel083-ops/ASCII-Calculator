#ifndef ARTWORK_H
#define ARTWORK_H
#include "renderer.h"
char density_char(float value);   /* 0..1 brightness -> character */
float noise_at(int x, int y, int seed);
void drawBackground(Frame *frame, float time);
void drawAsciiArt(Frame *frame, float time, float reveal, float centre, int limit);
#endif
