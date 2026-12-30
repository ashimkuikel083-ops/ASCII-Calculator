#ifndef UI_H
#define UI_H
#include "calculator.h"
#include "renderer.h"
/* "const" promises the UI only reads the calculator. */
void draw_ui(Frame *frame, const Calculator *calc, float result_age, int glitch, int paused);
#endif
