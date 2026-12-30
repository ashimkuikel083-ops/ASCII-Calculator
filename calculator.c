#include <ctype.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "calculator.h"

void calc_clear(Calculator *calc)
{
    int count = calc->result_count;
    memset(calc, 0, sizeof *calc);
    calc->result_count = count;
    calc->message = "READY";
}

/* Turns typed text into a number. Returns 0 if the text is not a number. */
static int read_entry(Calculator *calc, double *value)
{
    char *end;
    *value = strtod(calc->entry, &end);   /* &end lets strtod report where it stopped */
    if (end == calc->entry || *end != '\0') {
        calc->message = "INCOMPLETE NUMBER";
        return 0;
    }
    return 1;
}

static int apply(Calculator *calc, char op, double right)
{
    double out = calc->total;
    if (op == '/' && right == 0.0) { calc->message = "CANNOT DIVIDE BY ZERO"; return 0; }
    if (op == '+') out += right;
    if (op == '-') out -= right;
    if (op == '*') out *= right;
    if (op == '/') out /= right;
    if (!isfinite(out)) { calc->message = "OUT OF RANGE"; return 0; }
    out += 0.0;                 /* turns -0 into 0 */
    calc->total = out;
    calc->last_op = op;
    calc->last_operand = right;
    calc->result_count++;
    calc->message = "RESULT";
    return 1;
}

/* Finishes the pending operation. Returns 1 on success. */
static int commit(Calculator *calc)
{
    double value;
    if (!read_entry(calc, &value)) return 0;
    if (calc->op) {
        int ok = apply(calc, calc->op, value);
        calc->entry[0] = '\0';
        if (ok) calc->op = 0;
        return ok;
    }
    calc->total = value;
    calc->has_total = 1;
    calc->last_op = 0;
    calc->entry[0] = '\0';
    return 1;
}

void calc_key(Calculator *calc, int key)
{
    size_t length = strlen(calc->entry);

    if (key == 'c' || key == 'C') { calc_clear(calc); return; }
    if (key == '\b') { if (length) calc->entry[length - 1] = '\0'; return; }

    /* A '-' means "negative" when a number is expected and nothing is typed. */
    int sign = key == '-' && length == 0 && (calc->op || !calc->has_total);

    if (isdigit((unsigned char)key) || key == '.' || sign) {
        if (length >= ENTRY_MAX) { calc->message = "INPUT FULL"; return; }
        if (key == '.' && strchr(calc->entry, '.')) { calc->message = "ONE DECIMAL POINT"; return; }
        if (!calc->op && length == 0) { calc->has_total = 0; calc->last_op = 0; }
        calc->entry[length] = (char)key;
        calc->entry[length + 1] = '\0';
        calc->message = "INPUT";
    } else if (key && strchr("+-*/", key)) {
        if (length && !commit(calc)) return;
        if (!calc->has_total) { calc->message = "ENTER A NUMBER FIRST"; return; }
        calc->op = (char)key;
        calc->message = "OPERATOR";
    } else if (key == '\n') {
        if (length) { if (commit(calc)) { if (!calc->last_op) calc->result_count++; calc->message = "RESULT"; } }
        else if (calc->op) calc->message = "NEED SECOND NUMBER";
        else if (calc->last_op) apply(calc, calc->last_op, calc->last_operand);
    } else {
        calc->message = "UNKNOWN KEY";
    }
}
