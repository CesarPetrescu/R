#include "rustic.h"

#include <limits.h>
#include <stdio.h>
#include <string.h>

static int rejects(const char *source, RusticStatus expected) {
    long output = 12345;
    RusticStatus status = rustic_eval_expression(source, &output);
    if (status != expected || output != 12345) {
        fprintf(stderr, "radix digit contract: %s got %s (%ld), expected %s\n",
                source, rustic_status_message(status), output,
                rustic_status_message(expected));
        return 0;
    }
    return rustic_eval_expression("0b10_1 + 0o45", &output) == RUSTIC_OK && output == 42;
}

int main(void) {
    /* More binary digits than any host long can hold, followed by an invalid digit. */
    char overflow[CHAR_BIT * sizeof(long) + 16];
    char skipped[sizeof(overflow) + 8];

    if (!rejects("0o78", RUSTIC_ERR_EXPECTED_INTEGER)) return 1;
    if (!rejects("1 || 0b10_2", RUSTIC_ERR_EXPECTED_INTEGER)) return 2;
    if (!rejects("match 0 { 0 => 1, -0o7_9 => 2 }", RUSTIC_ERR_EXPECTED_INTEGER)) return 3;

    strcpy(overflow, "0b");
    memset(overflow + 2, '1', CHAR_BIT * sizeof(long));
    strcpy(overflow + 2 + CHAR_BIT * sizeof(long), "_2");
    if (!rejects(overflow, RUSTIC_ERR_INTEGER_OVERFLOW)) return 4;
    snprintf(skipped, sizeof(skipped), "0 && %s", overflow);
    if (!rejects(skipped, RUSTIC_ERR_EXPECTED_INTEGER)) return 5;
    if (!rejects("0 && match 0 { 0b102 => 1, _ => 2 }", RUSTIC_ERR_EXPECTED_INTEGER)) return 6;
    if (!rejects("0 && match 0 { 0b1 | 0o78 => 1, _ => 2 }", RUSTIC_ERR_EXPECTED_INTEGER)) return 7;
    if (!rejects("0 && match 0 { 0b1..=0b102 => 1, _ => 2 }", RUSTIC_ERR_EXPECTED_INTEGER)) return 8;
    return 0;
}
