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
    /* Each rank_of call releases its own temporary before the next operand. */
    if (!check(63, "rank_of([9,1,5,3],5)+rank_of([8,2],8)+a62[0]",
               RUSTIC_OK, 65)) return 1;
    if (!check(63, "rank_of([8,2],8)+rank_of([9,1,5,3],5)+a62[0]",
               RUSTIC_OK, 65)) return 2;

    /* Compaction moves a newer live binding instead of dropping only the tail. */
    if (!check(62, "let saved=0; rank_of([{saved=[11];9},1,5,3],5)+rank_of([8,2],8)+saved[0]+a61[0]",
               RUSTIC_OK, 75)) return 3;

    /* Enclosing arguments and an in-progress literal stay rooted. */
    if (!check(62, "fn pick(xs,n){xs[0]+n}; pick([5],rank_of([9,1,5,3],5)+rank_of([8,2],8))+a61[0]",
               RUSTIC_OK, 69)) return 4;
    if (!check(62, "[rank_of([9,1,5,3],5)+rank_of([8,2],8)][0]+a61[0]",
               RUSTIC_OK, 64)) return 5;

    /* A false recheck still owns the older, unbound loop-body result. */
    if (!check(62, "let i=0; sum({while !i || (rank_of([4],4)+[8][0]-8) {i=1;[9]}})",
               RUSTIC_OK, 9)) return 6;
    if (!check(63, "let i=0; sum({while !i || (rank_of([4],4)+[8][0]-8) {i=1;[9]}})",
               RUSTIC_ERR_TOO_MANY_BINDINGS, 0)) return 7;

    /* Full storage rejects new temporaries but retains bound-input behavior. */
    if (!check(64, "rank_of([7],7)", RUSTIC_ERR_TOO_MANY_BINDINGS, 0)) return 8;
    if (!check(64, "rank_of(a63,63)+rank_of(a63,63)+a63[0]",
               RUSTIC_OK, 63)) return 9;

    /* Existing diagnostics, lazy grammar and API recovery remain unchanged. */
    if (!check(63, "rank_of([9,1],5)+rank_of(1,1)",
               RUSTIC_ERR_EXPECTED_ARRAY, 0)) return 10;
    if (!check(63, "rank_of([9,1],5)+rank_of(a62)",
               RUSTIC_ERR_WRONG_ARGUMENT_COUNT, 0)) return 11;
    if (!check(64, "1 || rank_of([7],7)+rank_of([8],8)", RUSTIC_OK, 1)) return 12;
    if (!check(0, "6*7", RUSTIC_OK, 42)) return 13;
    return 0;
}
