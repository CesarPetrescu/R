#include "rustic.h"

#include <stdio.h>
#include <string.h>

static int check(size_t count, const char *expression, RusticStatus expected, long result) {
    char source[2048];
    size_t used = 0;
    size_t i;
    const long sentinel = -12345;
    long output = sentinel;
    RusticStatus status;

    for (i = 0; i < count; i++) {
        int written = snprintf(source + used, sizeof(source) - used, "let a%zu=[%zu];", i, i);
        if (written < 0 || (size_t)written >= sizeof(source) - used) {
            return 0;
        }
        used += (size_t)written;
    }
    if (strlen(expression) >= sizeof(source) - used) {
        return 0;
    }
    strcpy(source + used, expression);
    status = rustic_eval_expression(source, &output);
    if (status != expected || output != (expected == RUSTIC_OK ? result : sentinel)) {
        fprintf(stderr, "%zu bound arrays; %s: got %s (%ld), expected %s (%ld)\n",
                count, expression, rustic_status_message(status), output,
                rustic_status_message(expected), expected == RUSTIC_OK ? result : sentinel);
        return 0;
    }
    if (rustic_eval_expression("sum([19,23])", &output) != RUSTIC_OK || output != 42) {
        fprintf(stderr, "subsequent evaluation failed after %s\n", expression);
        return 0;
    }
    return 1;
}

int main(void) {
    if (!check(63, "push([7],8)[0] + len([9])", RUSTIC_OK, 8)) {
        return 1;
    }
    if (!check(63, "set([7],0,8)[0] + len([9])", RUSTIC_OK, 9)) {
        return 2;
    }
    if (!check(63, "range(2)[0] + len([9])", RUSTIC_OK, 1)) {
        return 3;
    }
    if (!check(63, "reverse([7])[0] + len([9])", RUSTIC_OK, 8)) {
        return 4;
    }
    if (!check(62, "concat([7],[8])[0] + len([9])", RUSTIC_OK, 8)) {
        return 5;
    }
    if (!check(63, "repeat(7,2)[0] + len([9])", RUSTIC_OK, 8)) {
        return 6;
    }
    if (!check(63, "(push([7],8))[0] + len([9])", RUSTIC_OK, 8)) {
        return 7;
    }
    if (!check(63, "{[7];}[0] + len([9])", RUSTIC_OK, 8)) {
        return 8;
    }
    if (!check(63, "if 1 {[7];} else {[8];}[0] + len([9])", RUSTIC_OK, 8)) {
        return 9;
    }
    if (!check(63, "fn id(xs){xs}; id([7])[0] + len([9])", RUSTIC_OK, 8)) {
        return 10;
    }
    if (!check(63, "fn id(x){x}; map([7],id)[0] + len([9])", RUSTIC_OK, 8)) {
        return 11;
    }
    /* A false recheck must retain the older loop result after reclaiming the
     * indexed push result. */
    if (!check(62, "let i=0; sum({while i==0 || (push([8],9)[0]+len([9])-9) {i=1;[3]};})+a61[0]",
               RUSTIC_OK, 64)) {
        return 12;
    }
    /* A binding keeps its array alive across a later allocation. */
    if (!check(62, "let kept=push([7],8); kept[0]+len([9])+kept[0]", RUSTIC_OK, 15)) {
        return 13;
    }
    if (!check(63, "let i=0; sum({while i==0 || (push([8],9)[0]+len([9])-9) {i=1;[3]};})",
               RUSTIC_ERR_TOO_MANY_BINDINGS, -12345)) {
        return 14;
    }
    return 0;
}
