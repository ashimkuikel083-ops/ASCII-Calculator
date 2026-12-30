CC = cc
CFLAGS = -std=c11 -Wall -Wextra -Wpedantic -O2
# Linux needs the wide library to print UTF-8; macOS builds it into -lncurses.
CURSES = $(shell [ "`uname`" = Darwin ] && echo -lncurses || echo -lncursesw)
LIBS = $(CURSES) -lm
LOGIC = calculator.c renderer.c animation.c artwork.c ui.c effects.c widgets.c
SRC = main.c $(LOGIC)

calc_sys: $(SRC) *.h
	$(CC) $(CFLAGS) $(SRC) -o $@ $(LIBS)

debug: $(SRC) *.h
	$(CC) -std=c11 -Wall -Wextra -Wpedantic -g -fsanitize=address,undefined $(SRC) -o calc_sys $(LIBS)

test: tests.c $(LOGIC) *.h
	$(CC) $(CFLAGS) tests.c $(LOGIC) -o tests $(LIBS)
	./tests

clean:
	rm -f calc_sys tests

.PHONY: debug test clean
