CC = cc
CFLAGS = -std=c11 -Wall -Wextra -Wpedantic -O2
SRC = main.c calculator.c renderer.c animation.c artwork.c ui.c effects.c widgets.c

calc_sys: $(SRC) *.h
	$(CC) $(CFLAGS) $(SRC) -o $@ -lncurses -lm

debug: $(SRC) *.h
	$(CC) -std=c11 -Wall -Wextra -Wpedantic -g -fsanitize=address,undefined $(SRC) -o calc_sys -lncurses -lm

clean:
	rm -f calc_sys
