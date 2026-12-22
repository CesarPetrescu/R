#include "rustic.h"

#include <stdio.h>

static int check(unsigned int bindings, const char *expression, RusticStatus expected, long result) {
    char source[2048];
    size_t used = 0;
    unsigned int index;
    long out = 12345;
    RusticStatus status;
    int written;

    for (index = 0; index < bindings; index++) {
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

    status = rustic_eval_expression(source, &out);
    if (status != expected || out != (expected == RUSTIC_OK ? result : 12345)) {
        fprintf(stderr, "%u prebound arrays; %s: expected %s / %ld, got %s / %ld\n",
                bindings, expression, rustic_status_message(expected),
                expected == RUSTIC_OK ? result : 12345, rustic_status_message(status), out);
        return 0;
    }
    return 1;
}

int main(void) {
    /* Both evaluation orders need to release the first input before the second. */
    int ok = check(63, "min([8,7])+max([34,35])+a62[0]", RUSTIC_OK, 104);
    ok &= check(63, "max([34,35])+min([8,7])", RUSTIC_OK, 42);

    /* The consumed input is below the new live array, so tail-only deletion is insufficient. */
    ok &= check(61, "let saved=0;fn pick(a,n){a[0]+n};"
                "pick([5],min([{saved=[9];7}])+max([42]))+saved[0]+a60[0]", RUSTIC_OK, 123);
    /* The previous body result is older and unbound on the false condition recheck. */
    ok &= check(62, "let i=0;sum({while !i || (min([7])+max([8])+count([9],9)-16) {i=1;[5]}})",
                RUSTIC_OK, 5);
    ok &= check(63, "let i=0;sum({while !i || (min([7])+max([8])+count([9],9)-16) {i=1;[5]}})",
                RUSTIC_ERR_TOO_MANY_BINDINGS, 0);

    ok &= check(64, "min(a0)+max(a63)+a63[0]", RUSTIC_OK, 126);
    ok &= check(64, "min([7])", RUSTIC_ERR_TOO_MANY_BINDINGS, 0);
    ok &= check(64, "1 || max([1/0])", RUSTIC_OK, 1);
    ok &= check(63, "min([7])+max([])", RUSTIC_ERR_EMPTY_ARRAY, 0);
    ok &= check(63, "max([7])+min([1/0])", RUSTIC_ERR_DIVISION_BY_ZERO, 0);
    ok &= check(0, "6 * 7", RUSTIC_OK, 42);
    return ok ? 0 : 1;
}
