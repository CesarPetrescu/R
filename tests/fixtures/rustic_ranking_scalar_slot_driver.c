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
    /* Each scalar ranking call releases its own temporary before the next operand. */
    if (!check(63, "nth_sorted([9,1,5,3],2)+nth_sorted([8,7],0)+a62[0]",
               RUSTIC_OK, 74)) return 1;
    if (!check(63, "nth_sorted([8,7],0)+nth_sorted([9,1,5,3],2)+a62[0]",
               RUSTIC_OK, 74)) return 2;
    if (!check(63, "top_sum([5,1,9,3],2)+top_sum([8,7],1)+a62[0]",
               RUSTIC_OK, 84)) return 3;
    if (!check(63, "top_sum([8,7],1)+top_sum([5,1,9,3],2)+a62[0]",
               RUSTIC_OK, 84)) return 4;

    /* Compaction moves a newer live binding instead of dropping only the tail. */
    if (!check(62, "let saved=0; nth_sorted([{saved=[11];9}],0)+nth_sorted([8],0)+saved[0]+a61[0]",
               RUSTIC_OK, 89)) return 5;

    /* Enclosing arguments and an in-progress literal stay rooted. */
    if (!check(62, "fn pick(xs,n){xs[0]+n}; pick([5],nth_sorted([7],0)+nth_sorted([8],0))+a61[0]",
               RUSTIC_OK, 81)) return 6;
    if (!check(62, "[nth_sorted([7],0)+nth_sorted([8],0)][0]+a61[0]",
               RUSTIC_OK, 76)) return 7;

    /* A false recheck still owns the older, unbound loop-body result. */
    if (!check(62, "let i=0; sum({while !i || (nth_sorted([4],0)+[8][0]-12) {i=1;[9]}})",
               RUSTIC_OK, 9)) return 8;
    if (!check(63, "let i=0; sum({while !i || (nth_sorted([4],0)+[8][0]-12) {i=1;[9]}})",
               RUSTIC_ERR_TOO_MANY_BINDINGS, 0)) return 9;
    if (!check(62, "let i=0; sum({while !i || (top_sum([4],1)+[8][0]-12) {i=1;[9]}})",
               RUSTIC_OK, 9)) return 10;
    if (!check(63, "let i=0; sum({while !i || (top_sum([4],1)+[8][0]-12) {i=1;[9]}})",
               RUSTIC_ERR_TOO_MANY_BINDINGS, 0)) return 11;

    /* Full storage rejects new temporaries but retains bound-input behavior. */
    if (!check(64, "nth_sorted([7],0)", RUSTIC_ERR_TOO_MANY_BINDINGS, 0)) return 12;
    if (!check(64, "top_sum([7],1)", RUSTIC_ERR_TOO_MANY_BINDINGS, 0)) return 13;
    if (!check(64, "nth_sorted(a63,0)+nth_sorted(a63,0)+a0[0]", RUSTIC_OK, 126)) return 14;
    if (!check(64, "top_sum(a63,1)+top_sum(a63,1)+a0[0]", RUSTIC_OK, 126)) return 15;

    /* Existing diagnostics, lazy grammar and API recovery remain unchanged. */
    if (!check(63, "nth_sorted([7],0)+nth_sorted(1,0)", RUSTIC_ERR_EXPECTED_ARRAY, 0)) return 16;
    if (!check(63, "top_sum([7],1)+top_sum(a62)", RUSTIC_ERR_WRONG_ARGUMENT_COUNT, 0)) return 17;
    if (!check(64, "1 || nth_sorted([7],0)+top_sum([8],1)", RUSTIC_OK, 1)) return 18;
    if (!check(64, "1 || nth_sorted([,],0)", RUSTIC_ERR_EXPECTED_INTEGER, 0)) return 19;
    if (!check(0, "6*7", RUSTIC_OK, 42)) return 20;
    if (!check(62, "let i=0; sum({while !i || (nth_sorted([4],0)+count([9],9)+[8][0]-13) {i=1;[9]}})",
               RUSTIC_OK, 9)) return 21;
    if (!check(62, "let i=0; sum({while !i || (top_sum([4],1)+count([9],9)+[8][0]-13) {i=1;[9]}})",
               RUSTIC_OK, 9)) return 22;
    if (!check(63, "len([7])+nth_sorted(a62,0)+[8][0]+a0[0]", RUSTIC_OK, 71)) return 23;
    if (!check(63, "len([7])+top_sum(a62,1)+[8][0]+a0[0]", RUSTIC_OK, 71)) return 24;
    return 0;
}
