#include "rustic.h"

#include <stdio.h>

static int expect_success(const char *source, long expected) {
    long output = -1;
    RusticStatus status = rustic_eval_expression(source, &output);
    if (status != RUSTIC_OK || output != expected) {
        fprintf(stderr, "success case failed: %s (status=%d output=%ld)\n",
                source, (int)status, output);
        return 0;
    }
    return 1;
}

static int expect_error(const char *source, RusticStatus expected) {
    long output = 123456;
    RusticStatus status = rustic_eval_expression(source, &output);
    if (status != expected || output != 123456) {
        fprintf(stderr, "error case failed: %s (status=%d output=%ld)\n",
                source, (int)status, output);
        return 0;
    }
    return 1;
}

int main(void) {
    if (!expect_success("for x in [1, 2, 3] { x }", 3) ||
        !expect_error("for x in 3 { x }", RUSTIC_ERR_EXPECTED_ARRAY) ||
        !expect_error("for x in [] { 1 2 }", RUSTIC_ERR_EXPECTED_CLOSING_BRACE) ||
        !expect_success("1 + 2", 3)) {
        return 1;
    }
    puts("for-in C API contract: ok");
    return 0;
}
