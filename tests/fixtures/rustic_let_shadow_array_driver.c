#include "rustic.h"

#include <stdio.h>
#include <string.h>

#define UNCHANGED 12345L

static int check(const char *source, RusticStatus expected_status, long expected_output) {
    long output = UNCHANGED;
    RusticStatus status = rustic_eval_expression(source, &output);
    if (status != expected_status || output != expected_output) {
        fprintf(stderr, "got %s (%ld), expected %s (%ld): %.100s\n",
                rustic_status_message(status), output,
                rustic_status_message(expected_status), expected_output, source);
        return 0;
    }
    return 1;
}

int main(void) {
    char source[2048] = "let xs=[1];";
    size_t prefix_length = 0;
    size_t i;

    /* A shadow must not evict the previous value-bearing statement's result. */
    if (!check("sum({let a=[2];a=[3];let a=[4];let t=len(push([1],2));})",
               RUSTIC_OK, 3)) return 1;
    if (!check("let a=[1];let b=[2];let a=[a[0]+3];a[0]*10+b[0]",
               RUSTIC_OK, 42)) return 2;
    if (!check("sum({let a=[1];let b=[2];b=[3];let a=[4];})",
               RUSTIC_OK, 3)) return 15;
    if (!check("let a=[1];let alias=a;let a=[a[0]+1];alias[0]*10+a[0]",
               RUSTIC_OK, 12)) return 3;
    if (!check("let a=[1];fn read(x,n){10*x[0]+n};"
               "read(a,{let a=[2];let a=[a[0]+1];a[0]})+a[0]",
               RUSTIC_OK, 14)) return 4;

    /* The initializer still reads the previous binding; it needs just one
     * other live array slot while building the replacement. */
    for (i = 0; i < 64; i++) {
        strcat(source, "let xs=[xs[0]+1];");
    }
    strcat(source, "xs[0]");
    if (!check(source, RUSTIC_OK, 65)) return 5;

    /* There is no replacement in progress here: an unneeded old binding
     * can be released even when the store was full at the start of let. */
    for (i = 0; i < 64; i++) {
        int written = snprintf(source + prefix_length, sizeof(source) - prefix_length,
                               "let a%zu=[%zu];", i, i);
        if (written < 0 || (size_t)written >= sizeof(source) - prefix_length) return 6;
        prefix_length += (size_t)written;
    }
    strcpy(source + prefix_length, "let a0=a0[0];let spare=[42];spare[0]+a0+a63[0]");
    if (!check(source, RUSTIC_OK, 105)) return 7;
    strcpy(source + prefix_length, "let a0=[a0[0]+1];a0[0]");
    if (!check(source, RUSTIC_ERR_TOO_MANY_BINDINGS, UNCHANGED)) return 8;
    strcpy(source + prefix_length, "let alias=a0;let a0=0;len([1])");
    if (!check(source, RUSTIC_ERR_TOO_MANY_BINDINGS, UNCHANGED)) return 9;
    strcpy(source + prefix_length, "{let a0=0;0};len([1])");
    if (!check(source, RUSTIC_ERR_TOO_MANY_BINDINGS, UNCHANGED)) return 10;

    if (!check("let a=[1];let a=1/0;a", RUSTIC_ERR_DIVISION_BY_ZERO, UNCHANGED)) return 11;
    if (!check("let a=[1];let a=2 a", RUSTIC_ERR_EXPECTED_SEMICOLON, UNCHANGED)) return 12;
    /* An inherited array may be a prior loop result during a false recheck.
     * Allocate again after the shadow so restoring the count can't mask loss. */
    if (!check("let a=[5];let i=0;sum({while !i || "
               "{let mid=a;a=0;let mid=[9];len([8])-1} {i=1;a}})",
               RUSTIC_OK, 5)) return 13;
    if (!check("let a=[1];0 && {let a=1/0;a};a[0]+41", RUSTIC_OK, 42)) return 14;
    return 0;
}
