#include "rustic.h"

#include <limits.h>
#include <stdio.h>

static int check(unsigned live_arrays, const char *body, RusticStatus expected, long result) {
    char source[2048];
    size_t used = 0;
    unsigned i;
    int written;
    const long sentinel = -12345;
    long output = sentinel;
    RusticStatus status;

    for (i = 0; i < live_arrays; i++) {
        written = snprintf(source + used, sizeof(source) - used, "let a%u=[%u];", i, i);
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
    if (status != expected || output != (expected == RUSTIC_OK ? result : sentinel)) {
        fprintf(stderr, "%u bound arrays; %s: got %s (%ld), expected %s (%ld)\n",
                live_arrays, body, rustic_status_message(status), output,
                rustic_status_message(expected), expected == RUSTIC_OK ? result : sentinel);
        return 0;
    }
    if (rustic_eval_expression("sum([19,23])", &output) != RUSTIC_OK || output != 42) {
        fprintf(stderr, "subsequent evaluation failed after %s\n", body);
        return 0;
    }
    return 1;
}

int main(void) {
    char overflow[sizeof(long) * CHAR_BIT + 40];
    int ok = 1;

    /* One free slot is enough for sequential reductions, not for two live arrays. */
    ok &= check(63, "sum([7])+sum([8])+a62[0]", RUSTIC_OK, 77);
    ok &= check(62, "sum([7])+len([len([8])])+a61[0]", RUSTIC_OK, 69);
    ok &= check(64, "sum([7])", RUSTIC_ERR_TOO_MANY_BINDINGS, 0);
    ok &= check(64, "sum(a63)+sum(a0)", RUSTIC_OK, 63);

    /* The consumed argument can be below a newer live array. */
    ok &= check(62, "let saved=0; sum([{saved=[8];7}])+sum([9])+saved[0]+a61[0]",
                RUSTIC_OK, 85);
    ok &= check(62, "fn pick(xs,n){xs[0]+n}; pick([9],sum([7])+sum([8])+a61[0])",
                RUSTIC_OK, 85);
    ok &= check(62, "[sum([7])+sum([8])][0]+a61[0]", RUSTIC_OK, 76);
    ok &= check(63, "[sum([7])][0]", RUSTIC_ERR_TOO_MANY_BINDINGS, 0);

    /* A false recheck must keep the older, unbound body result. Allocate again
       after sum so restoring the condition's entry count can't mask its loss. */
    ok &= check(62, "let i=0; sum({while i==0 || (sum([8])+len([9])-9) {i=1;[3]};})+a61[0]",
                RUSTIC_OK, 64);
    ok &= check(63, "let i=0; sum({while i==0 || (sum([8])+len([9])-9) {i=1;[3]};})",
                RUSTIC_ERR_TOO_MANY_BINDINGS, 0);

    /* Failure in the next operand should not be masked by capacity. */
    snprintf(overflow, sizeof(overflow), "sum([7])+sum([%ld,1])", LONG_MAX);
    ok &= check(63, overflow, RUSTIC_ERR_INTEGER_OVERFLOW, 0);
    ok &= check(63, "sum([7])+sum(1)", RUSTIC_ERR_EXPECTED_ARRAY, 0);
    ok &= check(64, "1 || sum([7])+sum([8])", RUSTIC_OK, 1);
    ok &= check(64, "1 || sum([7])+sum([,])", RUSTIC_ERR_EXPECTED_INTEGER, 0);
    return ok ? 0 : 1;
}
