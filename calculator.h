/* A header lists what other .c files may use. Calculator code knows no graphics. */
#ifndef CALCULATOR_H
#define CALCULATOR_H
#define ENTRY_MAX 16

typedef struct {
    char entry[ENTRY_MAX + 1];  /* text being typed */
    double total;               /* stored value / last result */
    double last_operand;        /* lets Enter repeat an operation */
    char op, last_op;           /* '+', '-', '*', '/', or 0 for none */
    int has_total;
    int result_count;           /* rises on each result; UI animates on change */
    const char *message;
} Calculator;

/* "Calculator *calc" is a pointer: the address of the caller's struct,
   so these functions change the original, not a copy. calc->op means
   "the op field of the struct that calc points to". */
void calc_clear(Calculator *calc);
void calc_key(Calculator *calc, int key);
#endif
