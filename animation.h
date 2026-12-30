#ifndef ANIMATION_H
#define ANIMATION_H
#include "renderer.h"
#define TREAT_SECONDS 4.0f
typedef enum { TREAT_NONE, TREAT_DOUGHNUT, TREAT_LIPS } Treat;
Treat treat_for(double result);
void draw_treat(Frame *frame, Treat treat, float age, int width);
/* Types text out; age is seconds since it appeared. */
void reveal_text(Frame *frame, int x, int y, const char *text, int color, float age);
void apply_glitch(Frame *frame, float time, int width);
void apply_dissolve(Frame *frame, float amount);
#endif
