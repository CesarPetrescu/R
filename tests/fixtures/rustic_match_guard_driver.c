#include "rustic.h"

#include <stdio.h>

static int check(const char *source, RusticStatus expected_status, long expected_value) {
    long out = 12345;
    RusticStatus status = rustic_eval_expression(source, &out);
    if (status != expected_status || out != expected_value) {
        fprintf(stderr, "%s: expected %s / %ld, got %s / %ld\n", source,
                rustic_status_message(expected_status), expected_value,
                rustic_status_message(status), out);
        return 0;
    }
    return 1;
}

int main(void) {
    if (!check("match 2 { 2 if 1 => 7, _ => 9 }", RUSTIC_OK, 7) ||
        !check("match 2 { 2 if 0 => 7, _ => 9 }", RUSTIC_OK, 9) ||
        !check("match 2 { 3 if 1 / 0 => 7, _ => 9 }", RUSTIC_OK, 9)) {
        return 1;
    }
    if (!check("match 2 { 2 if [1] => 7, _ => 9 }",
               RUSTIC_ERR_EXPECTED_INTEGER, 12345) ||
        !check("match 2 { 2 if 1 / 0 => 7, _ => 9 }",
               RUSTIC_ERR_DIVISION_BY_ZERO, 12345) ||
        !check("0 && match 2 { 2 if 1 + * => 7, _ => 9 }",
               RUSTIC_ERR_EXPECTED_INTEGER, 12345)) {
        return 2;
    }
    if (!check("match 2 { 2 if 1 => 7, _ => 9 }", RUSTIC_OK, 7)) {
        return 3;
    }
    puts("C API match guards: ok");
    return 0;
}
