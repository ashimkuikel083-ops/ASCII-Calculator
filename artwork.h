#ifndef ARTWORK_H
#define ARTWORK_H
#include "renderer.h"
typedef struct {
    float motion;      /* wind, clouds, pet, tent: stops with S */
    float water;       /* river flow: stops with M */
    float twinkle;     /* stars and moonlight: stops only with P */
    float special;     /* seconds since T was pressed (large = idle) */
    int width;         /* columns the campsite may use */
} Scene;
char density_char(float value);   /* 0..1 brightness -> character */
float noise_at(int x, int y, int seed);
void drawScene(Frame *frame, const Scene *scene);
#endif
