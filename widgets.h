#ifndef WIDGETS_H
#define WIDGETS_H
#include "renderer.h"
#define CALC_W 36        /* usable columns inside the panel border */
#define CALC_H 8
#define GUIDE_H 10
#define KEY_COUNT 18
typedef struct { int x, y, scene_w, pad_y, guide_y, show_sword, show_keypad, show_guide; } Layout;
typedef struct { double phase, effect_start; int movement_enabled; } SwordState;
typedef struct { int visible, navigating, selected, hover, pressed; float amount; double press_time; } Keypad;

Layout calculateLayout(int width, int height, float keypad_amount);
void drawBox(Frame *frame, int x, int y, int w, int h, const char *title, int color);
void drawSword(Frame *frame, const Layout *layout, const SwordState *sword, double now);
void drawKeypad(Frame *frame, const Layout *layout, const Keypad *pad, double now);
int  keypad_hit(const Layout *layout, int x, int y);   /* key index or -1 */
int  keypad_code(int index);                           /* what that key types */
void keypad_move(Keypad *pad, int dx, int dy);
#endif
