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

    if (rustic_eval_expression("chunk_count([19],1)+chunk_count([23],1)", &output) != RUSTIC_OK ||
        output != 2) {
        fprintf(stderr, "fresh evaluation failed after: %s\n", body);
        return 0;
    }
    return 1;
}

int main(void) {
    int ok = 1;

    /* Each scalar result releases only its own argument temporaries. */
    ok &= check(63, "chunk_count([7],1)+chunk_count([8],1)+a62[0]", RUSTIC_OK, 64);
    ok &= check(63, "chunk_count([8],1)+chunk_count([7],1)+a62[0]", RUSTIC_OK, 64);

    /* Compaction moves a newer live binding instead of tail-dropping it. */
    ok &= check(62, "let saved=0; chunk_count([{saved=[11];7}],1)+chunk_count([8],1)+saved[0]+a61[0]",
                RUSTIC_OK, 74);
    ok &= check(62, "let saved=0; chunk_count([8],1)+chunk_count([{saved=[11];7}],1)+saved[0]+a61[0]",
                RUSTIC_OK, 74);

    /* Enclosing argument roots and an in-progress literal remain live. */
    ok &= check(62, "fn pick(xs,n){xs[0]+n}; pick([5],chunk_count([7],1)+chunk_count([8],1))+a61[0]",
                RUSTIC_OK, 68);
    ok &= check(62, "[chunk_count([7],1)+chunk_count([8],1)][0]+a61[0]", RUSTIC_OK, 63);

    /* A false recheck still owns the older, unbound loop-body result. */
    ok &= check(62, "let i=0; sum({while !i || (chunk_count([4],1)+[8][0]-9) {i=1;[9]}})",
                RUSTIC_OK, 9);
    ok &= check(63, "let i=0; sum({while !i || (chunk_count([4],1)+[8][0]-9) {i=1;[9]}})",
                RUSTIC_ERR_TOO_MANY_BINDINGS, 0);

    /* Full storage rejects new temporaries, but bound inputs remain valid. */
    ok &= check(64, "chunk_count([7],1)", RUSTIC_ERR_TOO_MANY_BINDINGS, 0);
    ok &= check(64, "chunk_count(a63,1)+a0[0]", RUSTIC_OK, 1);

    /* Errors and skipped expressions retain their existing contracts. */
    ok &= check(63, "chunk_count([7],1)+chunk_count(a62,[8])", RUSTIC_ERR_EXPECTED_INTEGER, 0);
    ok &= check(63, "chunk_count([7],1)+chunk_count(1,1)", RUSTIC_ERR_EXPECTED_ARRAY, 0);
    ok &= check(64, "1 || chunk_count([7],1)+chunk_count([8],1)", RUSTIC_OK, 1);
    ok &= check(0, "6*7", RUSTIC_OK, 42);

    return ok ? 0 : 1;
}
