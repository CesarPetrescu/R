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
    if (!check(63, "fn double(x){x*2}; weighted_score([7],double)+weighted_score([8],double)+a62[0]",
               RUSTIC_OK, 92)) {
        return 1;
    }
    if (!check(63, "fn double(x){x*2}; weighted_score([8],double)+weighted_score([7],double)+a62[0]",
               RUSTIC_OK, 92)) {
        return 2;
    }
    if (!check(63, "fn cb(x){[x]; x}; weighted_score([7],cb)", RUSTIC_OK, 7)) {
        return 3;
    }
    /* Compaction must move, rather than tail-drop, a newer live array. */
    if (!check(62, "fn double(x){x*2}; let saved=0; weighted_score([{saved=[11];7}],double)+weighted_score([8],double)+saved[0]+a61[0]",
               RUSTIC_OK, 102)) {
        return 4;
    }
    /* Enclosing argument roots and an in-progress literal remain live. */
    if (!check(62, "fn double(x){x*2}; fn pick(xs,n){xs[0]+n}; pick([5],weighted_score([7],double)+weighted_score([8],double))+a61[0]",
               RUSTIC_OK, 96)) {
        return 5;
    }
    if (!check(62, "fn double(x){x*2}; [weighted_score([7],double)+weighted_score([8],double)][0]+a61[0]",
               RUSTIC_OK, 91)) {
        return 6;
    }
    /* A false recheck still owns the older, unbound loop-body result. */
    if (!check(62, "fn double(x){x*2}; let i=0; sum({while !i || (weighted_score([4],double)+[8][0]-16) {i=1;[9]}})",
               RUSTIC_OK, 9)) {
        return 7;
    }
    if (!check(63, "fn double(x){x*2}; let i=0; sum({while !i || (weighted_score([4],double)+[8][0]-16) {i=1;[9]}})",
               RUSTIC_ERR_TOO_MANY_BINDINGS, 0)) {
        return 8;
    }
    /* Full storage rejects new temporaries, but bound inputs remain valid. */
    if (!check(64, "fn double(x){x*2}; weighted_score(a63,double)+weighted_score(a63,double)+a0[0]",
               RUSTIC_OK, 252)) {
        return 9;
    }
    if (!check(64, "fn double(x){x*2}; weighted_score([7],double)",
               RUSTIC_ERR_TOO_MANY_BINDINGS, 0)) {
        return 10;
    }
    /* Errors and skipped expressions retain their existing contracts. */
    if (!check(63, "fn double(x){x*2}; weighted_score([7],double)+weighted_score(1,double)",
               RUSTIC_ERR_EXPECTED_ARRAY, 0)) {
        return 11;
    }
    if (!check(63, "fn double(x){x*2}; weighted_score(a62)",
               RUSTIC_ERR_WRONG_ARGUMENT_COUNT, 0)) {
        return 12;
    }
    if (!check(63, "fn double(x){x*2}; weighted_score([7],8)",
               RUSTIC_ERR_UNDEFINED_IDENTIFIER, 0)) {
        return 13;
    }
    if (!check(63, "fn bad(x){[x]}; weighted_score([7],bad)",
               RUSTIC_ERR_EXPECTED_INTEGER, 0)) {
        return 14;
    }
    if (!check(64, "fn double(x){x*2}; 1 || weighted_score([7],double)+weighted_score([8],double)",
               RUSTIC_OK, 1)) {
        return 15;
    }
    if (!check(0, "6*7", RUSTIC_OK, 42)) {
        return 16;
    }
    return 0;
}
