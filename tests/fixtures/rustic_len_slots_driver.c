#include "rustic.h"

#include <stdio.h>

#define SENTINEL 12345L

static int check(int bound, const char *program, RusticStatus expected, long expected_value) {
    char source[2048];
    size_t length = 0;
    long value = SENTINEL;
    RusticStatus status;
    int i;
    int written;

    for (i = 0; i < bound; i++) {
        written = snprintf(source + length, sizeof(source) - length, "let a%d=[%d];", i, i);
        if (written < 0 || (size_t)written >= sizeof(source) - length) {
            return 0;
        }
        length += (size_t)written;
    }
    written = snprintf(source + length, sizeof(source) - length, "%s", program);
    if (written < 0 || (size_t)written >= sizeof(source) - length) {
        return 0;
    }

    status = rustic_eval_expression(source, &value);
    if (status != expected || value != expected_value) {
        fprintf(stderr, "%d bound arrays, %s: got %s (%ld), expected %s (%ld)\n",
                bound, program, rustic_status_message(status), value,
                rustic_status_message(expected), expected_value);
        return 0;
    }
    return 1;
}

int main(void) {
    const char *recheck = "let i=0; sum({while !i || (len([4])+[8][0]-9) {i=1;[9]}})";

    if (!check(63, "len([7])+len([8,9])+a62[0]", RUSTIC_OK, 65)) return 1;
    if (!check(62, "len([7])+len([len([8])])", RUSTIC_OK, 2)) return 2;

    /* The saved array occupies a newer slot than the consumed input. */
    if (!check(62, "let saved=0; fn first(a,b){a};"
                   "len(first([7],{saved=[11];0}))+len([8])+saved[0]+a61[0]",
               RUSTIC_OK, 74)) return 3;
    if (!check(62, "fn read(xs,n){xs[0]+n}; read([5],len([7])+len([8]))+a61[0]",
               RUSTIC_OK, 68)) return 4;
    if (!check(62, "[len([7])+len([8])][0]+a61[0]", RUSTIC_OK, 63)) return 5;

    /* Allocate again after len to expose loss of the unbound previous loop result. */
    if (!check(62, recheck, RUSTIC_OK, 9)) return 6;
    if (!check(63, recheck, RUSTIC_ERR_TOO_MANY_BINDINGS, SENTINEL)) return 7;
    if (!check(63, "len([len([8])])", RUSTIC_ERR_TOO_MANY_BINDINGS, SENTINEL)) return 8;
    if (!check(64, "len(a63)+a0[0]", RUSTIC_OK, 1)) return 9;
    if (!check(64, "1 || len([7])", RUSTIC_OK, 1)) return 10;
    if (!check(63, "len([])+[8][1]", RUSTIC_ERR_ARRAY_INDEX_OUT_OF_BOUNDS, SENTINEL)) return 11;
    if (!check(63, "len([7])+len(3)", RUSTIC_ERR_EXPECTED_ARRAY, SENTINEL)) return 12;
    if (!check(0, "6*7", RUSTIC_OK, 42)) return 13;
    return 0;
}
