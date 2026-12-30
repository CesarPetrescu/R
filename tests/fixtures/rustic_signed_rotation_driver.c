#include "rustic.h"

#include <limits.h>
#include <stdio.h>

static int check_value(const char *source, long expected) {
    long out = 123;
    RusticStatus status = rustic_eval_expression(source, &out);
    if (status != RUSTIC_OK || out != expected) {
        fprintf(stderr, "%s: wanted %ld, got status '%s' and output %ld\n",
                source, expected, rustic_status_message(status), out);
        return 0;
    }
    return 1;
}

int main(void) {
    char source[128];
    long out = 123;

    if (!check_value("rotate([1, 2, 3, 4], -1)[0]", 4) ||
        !check_value("rotate_right([1, 2, 3, 4], -1)[0]", 2) ||
        !check_value("len(rotate([], -1))", 0) ||
        !check_value("len(rotate_right([], -1))", 0)) {
        return 1;
    }

    snprintf(source, sizeof(source), "rotate([1, 2, 3], %ld)[0]", LONG_MIN);
    if (!check_value(source, 2)) {
        return 2;
    }
    snprintf(source, sizeof(source), "rotate_right([1, 2, 3], %ld)[0]", LONG_MIN);
    if (!check_value(source, 3)) {
        return 3;
    }

    if (rustic_eval_expression("rotate([1], [1])", &out) != RUSTIC_ERR_EXPECTED_INTEGER ||
        out != 123) {
        fprintf(stderr, "invalid rotation count changed C API output\n");
        return 4;
    }
    if (rustic_eval_expression("rotate_right([1, 2, 3, 4], -1)[0]", &out) != RUSTIC_OK ||
        out != 2) {
        fprintf(stderr, "valid follow-up rotation did not return 2\n");
        return 5;
    }
    return 0;
}
