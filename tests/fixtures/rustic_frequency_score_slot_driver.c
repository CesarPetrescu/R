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
    /* Each scalar query must release its input before the next operand. */
    if (!check(63, "frequency_score([7,7],7)+frequency_score([8],8)+a62[0]",
               RUSTIC_OK, 65)) return 1;
    if (!check(63, "frequency_score([8],8)+frequency_score([7,7],7)+a62[0]",
               RUSTIC_OK, 65)) return 2;

    /* Compaction must move, rather than tail-drop, a newer live array. */
    if (!check(62, "let saved=0; frequency_score([{saved=[11];7}],7)+frequency_score([8],8)+saved[0]+a61[0]",
               RUSTIC_OK, 74)) return 3;

    /* Enclosing argument roots and an in-progress literal remain live. */
    if (!check(62, "fn pick(xs,n){xs[0]+n}; pick([5],frequency_score([7],7)+frequency_score([8],8))+a61[0]",
               RUSTIC_OK, 68)) return 4;
    if (!check(62, "[frequency_score([7],7)+frequency_score([8],8)][0]+a61[0]",
               RUSTIC_OK, 63)) return 5;

    /* A false recheck still owns the older, unbound loop-body result. */
    if (!check(62, "let i=0; sum({while !i || (frequency_score([4],4)+[8][0]-9) {i=1;[9]}})",
               RUSTIC_OK, 9)) return 6;
    if (!check(63, "let i=0; sum({while !i || (frequency_score([4],4)+[8][0]-9) {i=1;[9]}})",
               RUSTIC_ERR_TOO_MANY_BINDINGS, 0)) return 7;

    /* Full storage rejects new temporaries, but bound inputs remain valid. */
    if (!check(64, "frequency_score([7],7)", RUSTIC_ERR_TOO_MANY_BINDINGS, 0)) return 8;
    if (!check(64, "frequency_score(a63,63)+frequency_score(a63,63)+a0[0]",
               RUSTIC_OK, 2)) return 9;

    /* Errors and skipped expressions retain their existing contracts. */
    if (!check(63, "frequency_score([7],7)+frequency_score(a62,[8])",
               RUSTIC_ERR_EXPECTED_INTEGER, 0)) return 10;
    if (!check(63, "frequency_score([7],7)+frequency_score(1,1)",
               RUSTIC_ERR_EXPECTED_ARRAY, 0)) return 11;
    if (!check(64, "1 || frequency_score([7],7)+frequency_score([8],8)",
               RUSTIC_OK, 1)) return 12;
    if (!check(64, "1 || frequency_score([7],7)+frequency_score([,])",
               RUSTIC_ERR_EXPECTED_INTEGER, 0)) return 13;
    if (!check(0, "6*7", RUSTIC_OK, 42)) return 14;
    return 0;
}
