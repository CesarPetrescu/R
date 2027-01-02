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

    if (rustic_eval_expression("chunk_sum([19],1)[0]", &output) != RUSTIC_OK ||
        output != 19) {
        fprintf(stderr, "fresh evaluation failed after: %s\n", body);
        return 0;
    }
    return 1;
}

int main(void) {
    int ok = 1;

    /* A call-created input can share its slot with the result array. */
    ok &= check(63, "chunk_sum([7],1)[0]+a62[0]", RUSTIC_OK, 69);

    /* Cleanup remaps newer live bindings and preserves enclosing roots. */
    ok &= check(62, "let saved=0; chunk_sum([{saved=[11];7}],1)[0]+saved[0]+a61[0]",
                RUSTIC_OK, 79);
    ok &= check(62, "fn pick(xs,n){xs[0]+n}; pick([5],chunk_sum([7],1)[0])+a61[0]",
                RUSTIC_OK, 73);
    ok &= check(62, "[chunk_sum([7],1)[0]][0]+a61[0]", RUSTIC_OK, 68);

    /* A false recheck retains the older, unbound loop-body result. */
    ok &= check(62, "let i=0; sum({while !i || (count(chunk_sum([4],1),4)+[8][0]-9) {i=1;[9]}})",
                RUSTIC_OK, 9);
    ok &= check(63, "let i=0; sum({while !i || (count(chunk_sum([4],1),4)+[8][0]-9) {i=1;[9]}})",
                RUSTIC_ERR_TOO_MANY_BINDINGS, 0);

    /* Full storage still rejects a new result; bound inputs remain valid. */
    ok &= check(64, "chunk_sum([7],1)", RUSTIC_ERR_TOO_MANY_BINDINGS, 0);
    ok &= check(63, "chunk_sum(a62,1)[0]+a0[0]", RUSTIC_OK, 62);
    /* A bound input must not suppress cleanup of an older dead temporary. */
    ok &= check(63, "len([7])+chunk_sum(a62,1)[0]", RUSTIC_OK, 63);

    /* Errors and skipped expressions retain their existing contracts. */
    ok &= check(63, "chunk_sum(a62,[8])", RUSTIC_ERR_EXPECTED_INTEGER, 0);
    ok &= check(63, "chunk_sum(1,1)", RUSTIC_ERR_EXPECTED_ARRAY, 0);
    ok &= check(64, "1 || chunk_sum([7],1)", RUSTIC_OK, 1);
    ok &= check(0, "6*7", RUSTIC_OK, 42);

    return ok ? 0 : 1;
}
