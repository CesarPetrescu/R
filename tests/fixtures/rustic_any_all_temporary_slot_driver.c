#include "rustic.h"

#include <stdio.h>

#define SENTINEL (-12345L)

static int check(unsigned int live_arrays, const char *body,
                 RusticStatus expected, long expected_result) {
    char source[4096];
    size_t used = 0;
    unsigned int index;
    long output = SENTINEL;
    RusticStatus status;
    int written;

    for (index = 0; index < live_arrays; index++) {
        written = snprintf(source + used, sizeof(source) - used,
                           "let a%u=[%u];", index, index);
        if (written < 0 || (size_t)written >= sizeof(source) - used) {
            return 0;
        }
        used += (size_t)written;
    }
    written = snprintf(source + used, sizeof(source) - used, "%s", body);
    if (written < 0 || (size_t)written >= sizeof(source) - used) {
        return 0;
    }

    status = rustic_eval_expression(source, &output);
    if (status != expected ||
        output != (expected == RUSTIC_OK ? expected_result : SENTINEL)) {
        fprintf(stderr, "%u bound arrays; %s: got %s (%ld), expected %s (%ld)\n",
                live_arrays, body, rustic_status_message(status), output,
                rustic_status_message(expected),
                expected == RUSTIC_OK ? expected_result : SENTINEL);
        return 0;
    }

    if (rustic_eval_expression("any([19],19)+count([23],23)", &output) != RUSTIC_OK ||
        output != 2) {
        fprintf(stderr, "fresh evaluation failed after: %s\n", body);
        return 0;
    }
    return 1;
}

int main(void) {
    /* Each scalar predicate must release its input before the next operand. */
    if (!check(63, "any([7],7)+count([8],8)+a62[0]", RUSTIC_OK, 64)) return 1;
    if (!check(63, "all([8],8)+count([7],7)+a62[0]", RUSTIC_OK, 64)) return 2;
    if (!check(63, "any([7],7)+all([8],8)+a62[0]", RUSTIC_OK, 64)) return 3;
    if (!check(63, "all([8],8)+any([7],7)+a62[0]", RUSTIC_OK, 64)) return 4;

    /* Compaction must move, rather than tail-drop, a newer live array. */
    if (!check(62, "let saved=0; any([{saved=[11];7}],7)+all([8],8)+saved[0]+a61[0]",
               RUSTIC_OK, 74)) return 5;
    if (!check(62, "let saved=0; all([{saved=[11];8}],8)+any([7],7)+saved[0]+a61[0]",
               RUSTIC_OK, 74)) return 6;

    /* Enclosing argument roots and an in-progress literal remain live. */
    if (!check(62, "fn pick(xs,n){xs[0]+n}; pick([5],any([7],7)+all([8],8))+a61[0]",
               RUSTIC_OK, 68)) return 7;
    if (!check(62, "[any([7],7)+all([8],8)][0]+a61[0]", RUSTIC_OK, 63)) return 8;

    /* A false recheck still owns the older, unbound loop-body result. */
    if (!check(62, "let i=0; sum({while !i || (any([4],4)+[8][0]-9) {i=1;[9]}})",
               RUSTIC_OK, 9)) return 9;
    if (!check(63, "let i=0; sum({while !i || (any([4],4)+[8][0]-9) {i=1;[9]}})",
               RUSTIC_ERR_TOO_MANY_BINDINGS, 0)) return 10;
    if (!check(62, "let i=0; sum({while !i || (all([4],4)+[8][0]-9) {i=1;[9]}})",
               RUSTIC_OK, 9)) return 11;
    if (!check(63, "let i=0; sum({while !i || (all([4],4)+[8][0]-9) {i=1;[9]}})",
               RUSTIC_ERR_TOO_MANY_BINDINGS, 0)) return 12;

    /* Full storage rejects new temporaries, but bound inputs remain valid. */
    if (!check(64, "any([7],7)", RUSTIC_ERR_TOO_MANY_BINDINGS, 0)) return 13;
    if (!check(64, "all([7],7)", RUSTIC_ERR_TOO_MANY_BINDINGS, 0)) return 14;
    if (!check(64, "any(a63,63)+all(a63,63)+a0[0]", RUSTIC_OK, 2)) return 15;

    /* Errors and skipped expressions retain their existing contracts. */
    if (!check(63, "any([7],7)+all(a62,[8])", RUSTIC_ERR_EXPECTED_INTEGER, 0)) return 16;
    if (!check(63, "all([7],7)+any(1,1)", RUSTIC_ERR_EXPECTED_ARRAY, 0)) return 17;
    if (!check(64, "1 || any([7],7)+all([8],8)", RUSTIC_OK, 1)) return 18;
    if (!check(0, "6*7", RUSTIC_OK, 42)) return 19;
    return 0;
}
