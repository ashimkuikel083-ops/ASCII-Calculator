#ifndef EFFECTS_H
#define EFFECTS_H
#include "renderer.h"
#define MAX_RIPPLES 16
typedef struct { float x, y, amplitude; double start_time; int active; } Ripple;
typedef struct { Ripple ripples[MAX_RIPPLES]; int next; Pixel *scratch; int size; } Effects;
void spawnRipple(Effects *fx, float x, float y, float amplitude, double now);
int  drawMouseEffects(Effects *fx, Frame *frame, double now); /* 0 = out of memory */
#endif
