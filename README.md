# CALC.SYS
A terminal calculator beside a moonlit campsite.

Build and run (Linux needs `libncurses-dev`; macOS needs `xcode-select --install`):

    make
    ./calc_sys

`make test` checks the logic. `make debug && ./calc_sys` is the sanitizer build.

| Key | Action |
|---|---|
| 0-9 . + - * / | type |
| Enter / Backspace, Delete / C | calculate / erase / clear |
| K, Tab | keypad, keypad navigation (arrows, then Enter or Space) |
| M | river flow and mouse water ripples |
| S | wind, clouds, pet, tent and sword movement |
| T | shooting star and sword shimmer |
| G, P | glitch (off at start), pause |
| Q, Esc | quit (Esc leaves keypad navigation first) |

Operations run left to right: 2+3*4 = 20. Enter again repeats the last operation.
A calculated result of exactly 8 or 69 plays a short animation.

## Layout
80 columns or more: campsite left, calculator and guide right. Narrower: calculator only.
The sword, guide box and keypad hide when the window is too short. Minimum 44x12.

## Files
`artwork.c` campsite, `animation.c` result animations and transitions, `ui.c` calculator
panel and guide, `widgets.c` layout, keypad, sword, `renderer.c` framebuffer,
`effects.c` mouse ripples, `calculator.c` arithmetic, `main.c` input and timing.

## Limits
Mouse ripples need a terminal that supports xterm mode 1003. Wave glyphs need a UTF-8
locale (plain `~` and `=` otherwise).
