CC = cc
CFLAGS = -std=c11 -Wall -Wextra -O2
SRC = main.c calculator.c renderer.c animation.c artwork.c ui.c

calc_sys: $(SRC) *.h
	$(CC) $(CFLAGS) $(SRC) -o $@ -lncurses -lm

clean:
	rm -f calc_sys
