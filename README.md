# CALC.SYS
Build and run (macOS needs `xcode-select --install`; ncurses is included):

    make
    ./calc_sys

Sanitizer build: `make debug && ./calc_sys`

| Key | Action |
|---|---|
| 0-9 . + - * / | type |
| Enter / Backspace, Delete / C | calculate / erase / clear |
| K, Tab | keypad, keypad navigation (arrows, then Enter or Space) |
| M, S, T | mouse waves, sword movement, sword shimmer |
| G, P, Q | glitch, pause, quit (Esc leaves navigation first, else quits) |

Operations run left to right: 2+3*4 = 20. Enter again repeats the last operation.

## How it works
- **Loop** (`main.c`): time, input (`handle_key`, `handle_mouse`), layout, layers, show.
- **Layers:** background and particles, figure, ripples, glitch, fade, sword, UI, keypad, credit. Later layers cover earlier ones, so text stays sharp.
- **Waves** (`effects.c`): for distance d and age t, `front = d - 18t` and `w = A * exp(-1.8t) * exp(-front^2/10) * sin(1.3 front)`. Rows count double because cells are tall. Each cell copies from a point shifted by w.
- **Layout** (`widgets.c`, `calculateLayout`): 90+ columns puts the figure left and calculator right; narrower centres the calculator. Short windows drop the sword.
- **Keypad:** `key_box` is used for both drawing and clicking; keys go through `send_key` to `calc_key`.
- **Sword:** `phase` advances only while movement is on; T records a start time for one sweep.

## Limits
Not tested on macOS. Minimum 44x12 (keypad needs 16 rows). Movement waves need a terminal that supports xterm mode 1003; try iTerm2 or Terminal.app with "Allow Mouse Reporting" on. Without it, keys still work. Very wide terminals (over 223 columns) may misreport the mouse with older ncurses.
