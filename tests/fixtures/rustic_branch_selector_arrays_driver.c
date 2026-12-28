#include "rustic.h"

#include <stdio.h>

static int check(unsigned live_arrays, const char *expression,
                 RusticStatus expected_status, long expected_value) {
    char source[2048];
    size_t used = 0;
    unsigned index;
    int written;
    const long sentinel = -12345;
    long output = sentinel;
    RusticStatus status;
    const long expected_output = expected_status == RUSTIC_OK ? expected_value : sentinel;

    for (index = 0; index < live_arrays; index++) {
        written = snprintf(source + used, sizeof(source) - used, "let a%u=[%u];", index, index);
        if (written < 0 || (size_t)written >= sizeof(source) - used) {
            return 0;
        }
        used += (size_t)written;
    }
    written = snprintf(source + used, sizeof(source) - used, "%s", expression);
    if (written < 0 || (size_t)written >= sizeof(source) - used) {
        return 0;
    }

    status = rustic_eval_expression(source, &output);
    if (status != expected_status || output != expected_output) {
        fprintf(stderr, "%u bound arrays; %s: got %s (%ld), expected %s (%ld)\n",
                live_arrays, expression, rustic_status_message(status), output,
                rustic_status_message(expected_status), expected_output);
        return 0;
    }
    if (rustic_eval_expression("6 * 7", &output) != RUSTIC_OK || output != 42) {
        fprintf(stderr, "fresh evaluation did not recover: %s\n", expression);
        return 0;
    }
    return 1;
}

int main(void) {
    int ok = 1;

    /* The integer selector no longer needs its last-slot temporary array. */
    ok &= check(63, "sum(if len([7]) { [42] } else { missing() })+a62[0]", RUSTIC_OK, 104);
    ok &= check(63, "sum(if len([7])-1 { missing() } else { [42] })", RUSTIC_OK, 42);
    ok &= check(63, "sum(match len([7]) { 1 => [42], _ => missing() })+a62[0]", RUSTIC_OK, 104);
    ok &= check(63, "match len([7]) { 0 => missing(), _ => [42][0] }", RUSTIC_OK, 42);
    ok &= check(62, "sum(match len([7]) { 1 => [len([8])] })", RUSTIC_OK, 1);
    /* Scalar helpers can also leave their own temporary arrays behind. */
    ok &= check(63, "sum(if median([7]) { [42] } else { [0] })+a62[0]", RUSTIC_OK, 104);
    ok &= check(63, "sum(match top_sum([7],1) { 7 => [42], _ => [0] })+a62[0]", RUSTIC_OK, 104);

    /* Keep a newer array assigned into an outer binding and moved to a lower slot. */
    ok &= check(62, "let saved=0; sum(if len([{saved=[8];7}]) { [42] } else { [0] })"
                   "+saved[0]+a61[0]", RUSTIC_OK, 111);
    ok &= check(63, "let visits=0; let weight=match len([{visits=visits+1;7}]) { 1 => [42][0] };"
                   "weight+visits", RUSTIC_OK, 43);

    /* An earlier argument, unfinished literal, or previous loop result stays live. */
    ok &= check(62, "fn pick(xs,n){xs[0]+n}; pick([9],match len([7]) { 1 => [42][0] })",
                RUSTIC_OK, 51);
    ok &= check(62, "sum([if len([7]) { [42][0] } else { 0 }])", RUSTIC_OK, 42);
    /* Allocate again after cleanup so restoring a stale count cannot hide loss. */
    ok &= check(62, "let i=0; sum({while i==0 || (if len([7]) {len([8])-1} else {1})"
                   " {i=1;[3]};})+a61[0]", RUSTIC_OK, 64);
    ok &= check(62, "let i=0; sum({while i==0 || (match len([7]) {1=>len([8])-1,_=>1})"
                   " {i=1;[3]};})+a61[0]",
                RUSTIC_OK, 64);

    /* Real exhaustion, lazy operands, and diagnostics remain distinct. */
    ok &= check(64, "if len(a0) { [42][0] } else { 0 }", RUSTIC_ERR_TOO_MANY_BINDINGS, 0);
    ok &= check(63, "match len([7]) { 1 => [len([8])][0] }", RUSTIC_ERR_TOO_MANY_BINDINGS, 0);
    ok &= check(64, "1 || (if len([7]) { [42][0] } else { 1/0 })", RUSTIC_OK, 1);
    ok &= check(64, "0 && match len([,]) { 1 => [42][0] }", RUSTIC_ERR_EXPECTED_INTEGER, 0);
    ok &= check(63, "if len([7]) { [7/0][0] } else {0}", RUSTIC_ERR_DIVISION_BY_ZERO, 0);
    ok &= check(63, "match len([7]) { 1 => [42][0], 1 => missing() }", RUSTIC_ERR_DUPLICATE_MATCH_PATTERN, 0);
    ok &= check(63, "match [7] { 1 => 42 }", RUSTIC_ERR_EXPECTED_INTEGER, 0);
    return ok ? 0 : 1;
}
