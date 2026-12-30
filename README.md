# CALC.SYS
Build and run (macOS needs `xcode-select --install`; ncurses is included):

    make
    ./calc_sys

Keys: digits . + - * /, Enter, Backspace, C clear, G glitch, P pause, Q/Esc quit.
Operations run left to right: 2+3*4 = 20. Enter again repeats the last operation.

## How it works
- **Data flow:** `main` reads a key, `calc_key` updates the `Calculator` struct, `draw_ui` reads that struct. The math never draws.
- **Renderer:** every layer writes into `Frame` (an array of `Pixel`); later layers cover earlier ones; `renderBuffer` copies it to ncurses.
- **Animation:** background = sine waves bent by other sine waves plus noise. Figure = ellipses with moving light and contour lines. Brightness picks a character from a density ramp.
- **Headers:** each `.h` declares what its `.c` offers to the other files.

## Limits
Not tested on macOS. Window must be at least 72x20. About 15 significant digits of precision; results show 10.
