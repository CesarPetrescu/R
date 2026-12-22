#include "rustic.h"

#include <stdio.h>
#include <string.h>

static int check(unsigned int live_arrays, const char *expression,
                 RusticStatus expected_status, long expected_output) {
    char source[2048];
    size_t used = 0;
    unsigned int i;
    long output = 12345;
    RusticStatus status;

    for (i = 0; i < live_arrays; i++) {
        int written = snprintf(source + used, sizeof(source) - used, "let a%u=[%u];", i, i);
        if (written < 0 || (size_t)written >= sizeof(source) - used) return 0;
        used += (size_t)written;
    }
    if (strlen(expression) >= sizeof(source) - used) return 0;
    strcpy(source + used, expression);
    status = rustic_eval_expression(source, &output);
    if (status != expected_status || output != expected_output) {
        fprintf(stderr, "%u live arrays, %s: got %s (%ld), expected %s (%ld)\n",
                live_arrays, expression, rustic_status_message(status), output,
                rustic_status_message(expected_status), expected_output);
        return 0;
    }
    return 1;
}

int main(void) {
    if (!check(62, "sum([len([7]),len([8])])+a61[0]", RUSTIC_OK, 63)) return 1;
    /* The final element also releases its temporary before an allocating index. */
    if (!check(62, "[len([7])][len([8])-1]", RUSTIC_OK, 1)) return 2;
    if (!check(62, "[len([7])][len([8])]", RUSTIC_ERR_ARRAY_INDEX_OUT_OF_BOUNDS, 12345)) return 3;
    if (!check(62, "sum([len([7]),1/0])", RUSTIC_ERR_DIVISION_BY_ZERO, 12345)) return 4;
    if (!check(62, "sum([len([7]),[8]])", RUSTIC_ERR_EXPECTED_INTEGER, 12345)) return 5;

    /* The dead first argument precedes a newer array kept by an outer binding. */
    if (!check(61, "let saved=0; fn size(a,n){len(a)+n}; "
                   "sum([size([7],{saved=[9];0}),len([8])])+saved[0]+a60[0]", RUSTIC_OK, 71)) return 6;
    if (!check(61, "fn pick(a,n){a[0]+n}; pick([5],sum([len([7]),len([8])]))+a60[0]",
               RUSTIC_OK, 67)) return 7;
    /* The last body value predates element evaluation and has no binding. */
    if (!check(61, "let i=0; sum({while !i || len([len([7])])+len([8])-2 {i=1;[5]}})+a60[0]",
               RUSTIC_OK, 65)) return 8;

    /* Real simultaneous allocation pressure, not a limit on total allocations. */
    if (!check(63, "sum([len([7]),len([8])])", RUSTIC_ERR_TOO_MANY_BINDINGS, 12345)) return 9;
    if (!check(62, "sum([len([len([7])])])", RUSTIC_ERR_TOO_MANY_BINDINGS, 12345)) return 10;
    if (!check(64, "0 && [len([7]),1/0,]", RUSTIC_OK, 0)) return 11;
    if (!check(64, "0 && [len([7]),,]", RUSTIC_ERR_EXPECTED_INTEGER, 12345)) return 12;
    if (!check(0, "6 * 7", RUSTIC_OK, 42)) return 13;
    return 0;
}
