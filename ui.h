#ifndef UI_H
#define UI_H
#include "calculator.h"
#include "renderer.h"
#include "widgets.h"
typedef struct {
    float result_age, clear_age, message_age, uptime;
    const char *ghost;      /* text dissolving after a clear */
    int glitch, paused, waves, sword, navigating;
} UiState;
/* "const" promises the UI only reads these. */
void draw_ui(Frame *frame, const Layout *layout, const Calculator *calc, const UiState *ui);
#endif
