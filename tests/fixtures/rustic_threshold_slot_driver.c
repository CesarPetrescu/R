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
    /* Each scalar query releases only its own argument temporaries. */
    if (!check(63, "threshold_count([7,7],0,10)+threshold_count([8],0,10)+a62[0]",
               RUSTIC_OK, 65)) return 1;
    if (!check(63, "threshold_count([8],0,10)+threshold_count([7,7],0,10)+a62[0]",
               RUSTIC_OK, 65)) return 2;
    if (!check(63, "threshold_all([7,7],0,10)+threshold_all([8],0,10)+a62[0]",
               RUSTIC_OK, 64)) return 3;
    if (!check(63, "outlier_count([7,7],0,0)+outlier_count([8],0,0)+a62[0]",
               RUSTIC_OK, 65)) return 4;
    if (!check(63, "outlier_score([7,7],0,0)+outlier_score([8],0,0)+a62[0]",
               RUSTIC_OK, 84)) return 5;
    if (!check(63, "threshold_window_count([7,7],0,10,1)+threshold_window_count([8],0,10,1)+a62[0]",
               RUSTIC_OK, 65)) return 6;

    /* Compaction moves a newer live binding instead of tail-dropping it. */
    if (!check(62, "let saved=0; threshold_count([{saved=[11];7}],0,10)+threshold_count([8],0,10)+saved[0]+a61[0]",
               RUSTIC_OK, 74)) return 7;

    /* An older unbound loop-body result remains live through a false recheck. */
    if (!check(62, "let i=0; sum({while !i || (threshold_count([4],0,10)+[8][0]-9) {i=1;[9]}})",
               RUSTIC_OK, 9)) return 8;
    if (!check(63, "let i=0; sum({while !i || (threshold_count([4],0,10)+[8][0]-9) {i=1;[9]}})",
               RUSTIC_ERR_TOO_MANY_BINDINGS, 0)) return 9;

    /* Full storage still rejects new temporaries but accepts bound inputs. */
    if (!check(64, "threshold_count([7],0,10)", RUSTIC_ERR_TOO_MANY_BINDINGS, 0)) return 10;
    if (!check(64, "threshold_count(a63,0,100)+threshold_count(a63,0,100)+a0[0]",
               RUSTIC_OK, 2)) return 11;

    /* Errors and skipped expressions retain their existing contracts. */
    if (!check(63, "threshold_count([7],0,10)+threshold_count(1,0,10)",
               RUSTIC_ERR_EXPECTED_ARRAY, 0)) return 12;
    if (!check(64, "1 || threshold_count([7],0,10)+threshold_count([8],0,10)",
               RUSTIC_OK, 1)) return 13;
    if (!check(0, "6*7", RUSTIC_OK, 42)) return 14;
    return 0;
}
