#ifdef __linux__
#define _POSIX_C_SOURCE 200809L   /* Linux needs this for clock_gettime */
#endif
#include <ncurses.h>
#include <signal.h>
#include <stdlib.h>
#include <time.h>
#include "animation.h"
#include "artwork.h"
#include "calculator.h"
#include "renderer.h"
#include "ui.h"

#define MIN_WIDTH 72
#define MIN_HEIGHT 20

/* A global is needed here: a signal handler cannot receive our own variables. */
static volatile sig_atomic_t stop_requested = 0;
static void request_stop(int signal_number) { (void)signal_number; stop_requested = 1; }

static double now_seconds(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (double)t.tv_sec + (double)t.tv_nsec / 1e9;
}

int main(void)
{
    Calculator calc = {0};
    Frame frame = {0};
    int glitch = 1, paused = 0, seen_results = 0, status = EXIT_SUCCESS;

    if (!initscr()) return EXIT_FAILURE;
    signal(SIGINT, request_stop);
    signal(SIGTERM, request_stop);
    signal(SIGHUP, request_stop);
    cbreak(); noecho(); nonl(); curs_set(0);
    keypad(stdscr, TRUE);
    nodelay(stdscr, TRUE);        /* getch() returns at once if no key */
    set_escdelay(25);
    renderer_init();
    calc_clear(&calc);            /* &calc = "address of calc" */

    double start = now_seconds(), previous = start;
    double art_time = 0, result_at = start, quit_at = 0;

    /* Main loop: time -> input -> draw layers -> show -> sleep. */
    while (!stop_requested) {
        double now = now_seconds();
        if (!paused) art_time += now - previous;   /* elapsed time, not frame count */
        previous = now;

        int key;
        while ((key = getch()) != ERR) {
            if (key == 'q' || key == 'Q' || key == 27) { if (!quit_at) quit_at = now; }
            else if (key == 'g' || key == 'G') glitch = !glitch;
            else if (key == 'p' || key == 'P') paused = !paused;
            else if (key != KEY_RESIZE) {
                if (key == KEY_BACKSPACE || key == 127) key = '\b';
                if (key == KEY_ENTER || key == '\r') key = '\n';
                if (key < 256) calc_key(&calc, key);
            }
        }
        if (calc.result_count != seen_results) { seen_results = calc.result_count; result_at = now; }
        if (quit_at && now - quit_at > 0.6) break;

        int width, height;
        getmaxyx(stdscr, height, width);
        if (width < MIN_WIDTH || height < MIN_HEIGHT) {
            erase();
            mvprintw(0, 0, "Enlarge to 72x20 (q quits)");
            refresh();
        } else {
            if (!frame_resize(&frame, width, height)) { status = EXIT_FAILURE; break; }
            float t = (float)art_time;
            float reveal = (float)(now - start) / 2.0f;   /* 2 s startup */
            clearBuffer(&frame);
            drawBackground(&frame, t);
            drawAsciiArt(&frame, t, reveal);
            if (glitch && !paused) apply_glitch(&frame, t);
            draw_ui(&frame, &calc, (float)(now - result_at), glitch, paused);
            if (reveal < 1.0f) apply_dissolve(&frame, 1.0f - reveal);
            if (quit_at) apply_dissolve(&frame, (float)(now - quit_at) / 0.6f);
            renderBuffer(&frame);
        }

        double left = 1.0 / 30.0 - (now_seconds() - now);   /* cap near 30 FPS */
        if (left > 0) nanosleep(&(struct timespec){0, (long)(left * 1e9)}, NULL);
    }

    free(frame.pixels);
    endwin();                     /* gives the terminal back */
    return status;
}
