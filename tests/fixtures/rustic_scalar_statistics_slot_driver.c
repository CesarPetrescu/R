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

    if (rustic_eval_expression("6*7", &output) != RUSTIC_OK || output != 42) {
        fprintf(stderr, "fresh evaluation failed after: %s\n", body);
        return 0;
    }
    return 1;
}

int main(void) {
    /* Each scalar statistics call releases its own temporary before the next operand. */
    if (!check(63, "median([7])+median([8])+a62[0]", RUSTIC_OK, 77)) return 1;
    if (!check(63, "median([8])+median([7])+a62[0]", RUSTIC_OK, 77)) return 2;
    if (!check(63, "mode([7,7])+mode([8,8])+a62[0]", RUSTIC_OK, 77)) return 3;
    if (!check(63, "mode([8,8])+mode([7,7])+a62[0]", RUSTIC_OK, 77)) return 4;
    if (!check(63, "variance_sum([1,3])+variance_sum([2,4])+a62[0]", RUSTIC_OK, 66)) return 5;
    if (!check(63, "variance_sum([2,4])+variance_sum([1,3])+a62[0]", RUSTIC_OK, 66)) return 6;

    /* Compaction moves a newer live binding instead of dropping only the tail. */
    if (!check(62, "let saved=0; median([{saved=[11];7}])+median([8])+saved[0]+a61[0]",
               RUSTIC_OK, 87)) return 7;

    /* Enclosing arguments and an in-progress literal stay rooted. */
    if (!check(62, "fn pick(xs,n){xs[0]+n}; pick([5],median([7])+median([8]))+a61[0]",
               RUSTIC_OK, 81)) return 8;
    if (!check(62, "[median([7])+median([8])][0]+a61[0]", RUSTIC_OK, 76)) return 9;

    /* A false recheck still owns the older, unbound loop-body result. */
    if (!check(62, "let i=0; sum({while !i || (median([4])+[8][0]-12) {i=1;[9]}})",
               RUSTIC_OK, 9)) return 10;
    if (!check(63, "let i=0; sum({while !i || (median([4])+[8][0]-12) {i=1;[9]}})",
               RUSTIC_ERR_TOO_MANY_BINDINGS, 0)) return 11;

    /* Full storage rejects new temporaries but retains bound-input behavior. */
    if (!check(64, "median([7])", RUSTIC_ERR_TOO_MANY_BINDINGS, 0)) return 12;
    if (!check(64, "median(a63)+median(a63)+a0[0]", RUSTIC_OK, 126)) return 13;
    if (!check(64, "mode(a63)+mode(a63)+a0[0]", RUSTIC_OK, 126)) return 14;
    if (!check(64, "variance_sum(a63)+variance_sum(a63)+a0[0]", RUSTIC_OK, 0)) return 15;

    /* Existing diagnostics, lazy grammar and API recovery remain unchanged. */
    if (!check(63, "median([7])+median(1)", RUSTIC_ERR_EXPECTED_ARRAY, 0)) return 16;
    if (!check(63, "median([7])+median(a62,8)", RUSTIC_ERR_WRONG_ARGUMENT_COUNT, 0)) return 17;
    if (!check(64, "1 || median([7])+median([8])", RUSTIC_OK, 1)) return 18;
    if (!check(64, "1 || median([,])", RUSTIC_ERR_EXPECTED_INTEGER, 0)) return 19;
    if (!check(0, "6*7", RUSTIC_OK, 42)) return 20;
    return 0;
}
