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

    if (rustic_eval_expression("count([19],19)+find([23],23)", &output) != RUSTIC_OK ||
        output != 1) {
        fprintf(stderr, "fresh evaluation failed after: %s\n", body);
        return 0;
    }
    return 1;
}

int main(void) {
    int ok = 1;

    /* Each scalar helper must release its input before the next operand. */
    ok &= check(63, "count([7],7)+find([8],8)+a62[0]", RUSTIC_OK, 63);
    ok &= check(63, "find([8],8)+count([7],7)+a62[0]", RUSTIC_OK, 63);
    ok &= check(63, "count([7],7)+count([8],8)+a62[0]", RUSTIC_OK, 64);
    ok &= check(63, "find([7],7)+find([8],8)+a62[0]", RUSTIC_OK, 62);

    /* Compaction must move, rather than tail-drop, a newer live array. */
    ok &= check(62, "let saved=0; count([{saved=[11];7}],7)+find([8],8)+saved[0]+a61[0]",
                RUSTIC_OK, 73);
    ok &= check(62, "let saved=0; find([{saved=[11];7}],7)+count([8],8)+saved[0]+a61[0]",
                RUSTIC_OK, 73);

    /* Enclosing argument roots and an in-progress literal remain live. */
    ok &= check(62, "fn pick(xs,n){xs[0]+n}; pick([5],count([7],7)+find([8],8))+a61[0]",
                RUSTIC_OK, 67);
    ok &= check(62, "[count([7],7)+find([8],8)][0]+a61[0]", RUSTIC_OK, 62);

    /* A false recheck still owns the older, unbound loop-body result. */
    ok &= check(62, "let i=0; sum({while !i || (count([4],4)+[8][0]-9) {i=1;[9]}})",
                RUSTIC_OK, 9);
    ok &= check(63, "let i=0; sum({while !i || (count([4],4)+[8][0]-9) {i=1;[9]}})",
                RUSTIC_ERR_TOO_MANY_BINDINGS, 0);
    ok &= check(62, "let i=0; sum({while !i || (find([4],4)+[8][0]-8) {i=1;[9]}})",
                RUSTIC_OK, 9);
    ok &= check(63, "let i=0; sum({while !i || (find([4],4)+[8][0]-8) {i=1;[9]}})",
                RUSTIC_ERR_TOO_MANY_BINDINGS, 0);

    /* Full storage rejects new temporaries, but bound inputs remain valid. */
    ok &= check(64, "count([7],7)", RUSTIC_ERR_TOO_MANY_BINDINGS, 0);
    ok &= check(64, "find([7],7)", RUSTIC_ERR_TOO_MANY_BINDINGS, 0);
    ok &= check(64, "count(a63,63)+find(a63,63)+a0[0]", RUSTIC_OK, 1);

    /* Errors and skipped expressions retain their existing contracts. */
    ok &= check(63, "count([7],7)+find(a62,[8])", RUSTIC_ERR_EXPECTED_INTEGER, 0);
    ok &= check(63, "find([7],7)+count(1,1)", RUSTIC_ERR_EXPECTED_ARRAY, 0);
    ok &= check(64, "1 || count([7],7)+find([8],8)", RUSTIC_OK, 1);
    ok &= check(0, "6*7", RUSTIC_OK, 42);

    return ok ? 0 : 1;
}
