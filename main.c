#ifdef __linux__
#define _POSIX_C_SOURCE 200809L   /* Linux needs this for clock_gettime */
#endif
#include <locale.h>
#include <math.h>
#include <ncurses.h>
#include <signal.h>
#include <stdlib.h>
#include <time.h>
#include <stdio.h>
#include "animation.h"
#include "artwork.h"
#include "calculator.h"
#include "effects.h"
#include "renderer.h"
#include "ui.h"

#define MIN_WIDTH 44
#define MIN_HEIGHT 12

/* A global is needed here: a signal handler cannot receive our own variables. */
static volatile sig_atomic_t stop_requested = 0;
static void request_stop(int signal_number) { (void)signal_number; stop_requested = 1; }

static double now_seconds(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (double)t.tv_sec + (double)t.tv_nsec / 1e9;
}

typedef struct {
    Calculator calc;
    Effects fx;
    Keypad pad;
    SwordState sword;
    Layout layout;
    int glitch, paused, waves, mouse_x, mouse_y;
    double art_time, scene_time, water_time, result_at, clear_at, quit_at, ripple_at;
    double message_at, treat_at;
    const char *shown_message;
    Treat treat;
    char ghost[32];
} App;

/* Every calculator input, typed or clicked, goes through this one function. */
static void send_key(App *app, int key, double now)
{
    if ((key == 'c' || key == 'C') && app->calc.has_total) {
        snprintf(app->ghost, sizeof app->ghost, "%.10g", app->calc.total);
        app->clear_at = now;
    }
    int before = app->calc.result_count;
    calc_key(&app->calc, key);
    if (!app->layout.scene_w) app->treat = TREAT_NONE;   /* narrow: never block typing */
    if (app->calc.result_count != before) {
        app->result_at = now;
        /* Only real calculations count; "8 Enter" on its own does not. */
        Treat treat = app->calc.last_op ? treat_for(app->calc.total) : TREAT_NONE;
        app->treat = treat;
        app->treat_at = now;
    }
}

static void press_pad(App *app, int index, double now)
{
    app->pad.pressed = index;
    app->pad.press_time = now;
    send_key(app, keypad_code(index), now);
}

static void handle_mouse(App *app, double now)
{
    MEVENT e;
    if (getmouse(&e) != OK) return;
    int click = (e.bstate & (BUTTON1_PRESSED | BUTTON1_CLICKED)) != 0;
    int dx = e.x - app->mouse_x, dy = (e.y - app->mouse_y) * 2;
    app->pad.hover = keypad_hit(&app->layout, e.x, e.y);
    /* Ripples use art_time, so pausing freezes them too. */
    if (app->waves && (click || ((dx || dy) && now - app->ripple_at > 0.07))) {
        float speed = sqrtf((float)(dx * dx + dy * dy));
        float amplitude = click ? 1.6f : fminf(0.45f + speed * 0.05f, 1.0f);
        spawnRipple(&app->fx, (float)e.x, (float)e.y, amplitude, app->art_time);
        app->ripple_at = now;
    }
    app->mouse_x = e.x;
    app->mouse_y = e.y;
    if (click && app->pad.hover >= 0) press_pad(app, app->pad.hover, now);
}

static void handle_key(App *app, int key, double now)
{
    Keypad *pad = &app->pad;
    if (key == 27 && pad->navigating) { pad->navigating = 0; return; }
    if (key == 'q' || key == 'Q' || key == 27) { if (!app->quit_at) app->quit_at = now; }
    else if (key == 'g' || key == 'G') app->glitch = !app->glitch;
    else if (key == 'p' || key == 'P') app->paused = !app->paused;
    else if (key == 'm' || key == 'M') app->waves = !app->waves;
    else if (key == 's' || key == 'S') app->sword.movement_enabled = !app->sword.movement_enabled;
    else if (key == 't' || key == 'T') app->sword.effect_start = now;
    else if (key == 'k' || key == 'K') { pad->visible = !pad->visible; pad->navigating = 0; pad->hover = -1; }
    else if (key == '\t') { if (pad->visible) pad->navigating = !pad->navigating; }
    else if (key == KEY_MOUSE) handle_mouse(app, now);
    else if (pad->navigating && key == KEY_LEFT) keypad_move(pad, -1, 0);
    else if (pad->navigating && key == KEY_RIGHT) keypad_move(pad, 1, 0);
    else if (pad->navigating && key == KEY_UP) keypad_move(pad, 0, -1);
    else if (pad->navigating && key == KEY_DOWN) keypad_move(pad, 0, 1);
    else if (key != KEY_RESIZE) {
        if (key == KEY_BACKSPACE || key == KEY_DC || key == 127) key = '\b';
        if (key == KEY_ENTER || key == '\r') key = '\n';
        if (pad->navigating && (key == '\n' || key == ' ')) press_pad(app, pad->selected, now);
        else if (key < 256) send_key(app, key, now);
    }
}

int main(void)
{
    App app = {.waves = 1, .treat_at = -10, .clear_at = -10, .sword = {0, -10, 1}, .pad = {.hover = -1}};
    Frame frame = {0};
    int status = EXIT_SUCCESS;

    setlocale(LC_CTYPE, "");      /* needed for the UTF-8 wave glyphs */
    if (!initscr()) return EXIT_FAILURE;
    signal(SIGINT, request_stop);
    signal(SIGTERM, request_stop);
    signal(SIGHUP, request_stop);
    cbreak(); noecho(); nonl(); curs_set(0);
    keypad(stdscr, TRUE);
    nodelay(stdscr, TRUE);        /* getch() returns at once if no key */
    set_escdelay(25);
    renderer_init();
    calc_clear(&app.calc);
    mousemask(ALL_MOUSE_EVENTS | REPORT_MOUSE_POSITION, NULL);
    mouseinterval(0);
    refresh();
    fputs("\033[?1003h", stdout); /* ask the terminal to report plain movement */
    fflush(stdout);

    double start = now_seconds(), previous = start;
    app.result_at = start - 10;

    /* Main loop: time -> input -> draw layers -> show -> sleep. */
    while (!stop_requested) {
        double now = now_seconds(), step = now - previous;
        previous = now;
        if (!app.paused) {
            app.art_time += step;
            if (app.sword.movement_enabled) { app.sword.phase += step; app.scene_time += step; }
            if (app.waves) app.water_time += step;
        }
        int key;
        while ((key = getch()) != ERR) handle_key(&app, key, now);
        if (app.quit_at && now - app.quit_at > 0.6) break;

        /* The keypad opens or closes over a quarter of a second. */
        float change = (float)step * 4.0f;
        app.pad.amount = app.pad.visible ? fminf(1.0f, app.pad.amount + change)
                                         : fmaxf(0.0f, app.pad.amount - change);
        int width, height;
        getmaxyx(stdscr, height, width);
        if (width < MIN_WIDTH || height < MIN_HEIGHT) {
            app.layout = (Layout){0};
            erase();
            mvprintw(0, 0, "Enlarge to %dx%d (q quits)", MIN_WIDTH, MIN_HEIGHT);
            refresh();
        } else {
            if (!frame_resize(&frame, width, height)) { status = EXIT_FAILURE; break; }
            float reveal = (float)(now - start) / 1.5f;   /* start-up fade */
            app.layout = calculateLayout(width, height, app.pad.amount);
            clearBuffer(&frame);
            if (app.layout.scene_w) {
                Scene scene = {(float)app.scene_time, (float)app.water_time, (float)app.art_time,
                               (float)(now - app.sword.effect_start), app.layout.scene_w};
                drawScene(&frame, &scene);
            }
            if (app.waves && !drawMouseEffects(&app.fx, &frame, app.art_time)) { status = EXIT_FAILURE; break; }
            if (app.glitch && !app.paused) apply_glitch(&frame, (float)app.art_time, app.layout.scene_w);
            if (app.calc.message != app.shown_message) {
                app.shown_message = app.calc.message;
                app.message_at = now;
            }
            drawText(&frame, width - 6, height - 1, "ashim", C_MID);
            drawSword(&frame, &app.layout, &app.sword, now);   /* text goes over all effects */
            UiState ui = {(float)(now - app.result_at), (float)(now - app.clear_at),
                          (float)(now - app.message_at), (float)(now - start), app.ghost,
                          app.glitch, app.paused, app.waves, app.sword.movement_enabled, app.pad.navigating};
            draw_ui(&frame, &app.layout, &app.calc, &ui);
            drawKeypad(&frame, &app.layout, &app.pad, now);
            if (app.paused && app.layout.scene_w)
                reveal_text(&frame, 2, 0, "-- PAUSED --", C_WHITE, 1.0f);
            draw_treat(&frame, app.treat, (float)(now - app.treat_at),
                       app.layout.scene_w ? app.layout.scene_w : width);
            if (reveal < 1.0f) apply_dissolve(&frame, 1.0f - reveal);
            if (app.quit_at) apply_dissolve(&frame, (float)(now - app.quit_at) / 0.6f);
            renderBuffer(&frame);
        }
        double left = 1.0 / 30.0 - (now_seconds() - now);   /* cap near 30 FPS */
        if (left > 0) nanosleep(&(struct timespec){0, (long)(left * 1e9)}, NULL);
    }

    fputs("\033[?1003l", stdout);  /* stop movement reports before leaving */
    fflush(stdout);
    free(frame.pixels);
    free(app.fx.scratch);
    endwin();                     /* gives the terminal back */
    return status;
}
