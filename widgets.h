#ifndef WIDGETS_H
#define WIDGETS_H
#include "renderer.h"
#define CALC_W 36
#define CALC_H 10
#define KEY_COUNT 18
typedef struct { int x, y, art_x, show_art, show_sword, show_keypad; } Layout;
typedef struct { double phase, effect_start; int movement_enabled; } SwordState;
typedef struct { int visible, navigating, selected, hover, pressed; float amount; double press_time; } Keypad;

Layout calculateLayout(int width, int height, float keypad_amount);
void fade_region(Frame *frame, const Layout *layout);
void drawSword(Frame *frame, const Layout *layout, const SwordState *sword, double now);
void drawKeypad(Frame *frame, const Layout *layout, const Keypad *pad, double now);
int  keypad_hit(const Layout *layout, int x, int y);   /* key index or -1 */
int  keypad_code(int index);                           /* what that key types */
void keypad_move(Keypad *pad, int dx, int dy);
#endif
