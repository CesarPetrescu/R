#include "rustic.h"

#include <limits.h>
#include <stdio.h>
#include <string.h>

static int check(const char *source, RusticStatus expected_status, long expected_output) {
    long output = 12345;
    RusticStatus status = rustic_eval_expression(source, &output);
    if (status != expected_status || output != expected_output) {
        fprintf(stderr, "%s: got %s (%ld), expected %s (%ld)\n", source,
                rustic_status_message(status), output,
                rustic_status_message(expected_status), expected_output);
        return 0;
    }
    return 1;
}

int main(void) {
    char boundary[128];
    char source[2048] = "";
    char *tail = source;
    char *after_61 = source;
    char *after_62 = source;
    int i;

    if (!check("[1; 17][0]", RUSTIC_ERR_TOO_MANY_BINDINGS, 12345)) return 1;
    snprintf(boundary, sizeof(boundary), "[1; %ld][0]", LONG_MAX);
    if (!check(boundary, RUSTIC_ERR_TOO_MANY_BINDINGS, 12345)) return 2;
    if (!check("[1; 16][15]", RUSTIC_OK, 1)) return 3;
    if (!check("len([1; -1])", RUSTIC_ERR_EXPECTED_INTEGER, 12345)) return 4;
    if (!check("1 || [1; 2,]", RUSTIC_ERR_EXPECTED_CLOSING_BRACKET, 12345)) return 5;
    if (!check("0 && [1; 0o8]", RUSTIC_ERR_EXPECTED_INTEGER, 12345)) return 6;
    if (!check("while 1 { [1; {break;}]; 1/0; }; 42", RUSTIC_OK, 42)) return 7;
    if (!check("while 1 { [{fn f(){1}; f; break;}; 1/0]; }; 42", RUSTIC_OK, 42)) return 8;

    for (i = 0; i < 63; i++) {
        size_t remaining = sizeof(source) - (size_t)(tail - source);
        int written = snprintf(tail, remaining, "let a%d=[%d]; ", i, i);
        if (written < 0 || (size_t)written >= remaining) return 13;
        tail += written;
        if (i == 60) after_61 = tail;
        if (i == 61) after_62 = tail;
    }
    strcpy(tail, "let n=0; while n<4 { [1; {n=n+1; continue;}]; }; [a62[0]; 16][15]+n");
    if (!check(source, RUSTIC_OK, 66)) return 9;
    strcpy(tail, "[7; 2][1]+a62[0]");
    if (!check(source, RUSTIC_OK, 69)) return 10;
    strcpy(tail, "let full=[0]; len([7; 2])");
    if (!check(source, RUSTIC_ERR_TOO_MANY_BINDINGS, 12345)) return 11;
    strcpy(tail, "let n=0; while n<4 { len([{n=n+1;continue;}]); }; a62[0]+n");
    if (!check(source, RUSTIC_OK, 66)) return 14;
    strcpy(tail, "sum([len([7]);len([8])])");
    if (!check(source, RUSTIC_ERR_TOO_MANY_BINDINGS, 12345)) return 15;
    strcpy(tail, "0 && [len([7]);len([8])]");
    if (!check(source, RUSTIC_OK, 0)) return 16;

    /* With two free slots the repeat reserves one and its operands can share the other. */
    tail = after_62;
    strcpy(tail, "sum([len([7]);len([8])])+a61[0]");
    if (!check(source, RUSTIC_OK, 62)) return 17;
    strcpy(tail, "sum([len([7]);[8][1]])");
    if (!check(source, RUSTIC_ERR_ARRAY_INDEX_OUT_OF_BOUNDS, 12345)) return 18;
    strcpy(tail, "let i=0; len([len([{i=i+1; i}]);len([8])-1])+i");
    if (!check(source, RUSTIC_OK, 1)) return 19;
    strcpy(tail, "let saved=0; sum([len({saved=[9];saved});len([8])])");
    if (!check(source, RUSTIC_ERR_TOO_MANY_BINDINGS, 12345)) return 23;
    /* A postfix index can reuse the slot consumed by the repeat count. */
    strcpy(tail, "[7;len([8])][len([9])-1]");
    if (!check(source, RUSTIC_OK, 7)) return 24;
    strcpy(tail, "[7;len([8])-1][len([9])-1]");
    if (!check(source, RUSTIC_ERR_ARRAY_INDEX_OUT_OF_BOUNDS, 12345)) return 25;
    strcpy(tail, "let saved=0; [7;len({saved=[8];saved})][len([9])-1]");
    if (!check(source, RUSTIC_ERR_TOO_MANY_BINDINGS, 12345)) return 26;

    tail = after_61;
    /* The dead count argument precedes a newer array saved in a binding. */
    strcpy(tail, "let saved=0; fn size(a,b){len(a)+b}; "
                 "[7;size([8],{saved=[11];0})][len([9])-1]+saved[0]+a60[0]");
    if (!check(source, RUSTIC_OK, 78)) return 27;
    /* Composed repeat and comma-list cleanup share the age-aware compactor. */
    strcpy(tail, "sum([len([len([7]);len([8])]),len([len([9])])])+a60[0]");
    if (!check(source, RUSTIC_OK, 62)) return 30;
    strcpy(tail, "fn both(a,b){a[0]+b}; both([5],[7;len([8])][len([9])-1])+a60[0]");
    if (!check(source, RUSTIC_OK, 72)) return 28;
    /* The false recheck still needs the unbound result of the previous body. */
    strcpy(tail, "let i=0; sum({while i==0 || [0;len([8])][len([9])-1] {i=1;[5]}})+a60[0]");
    if (!check(source, RUSTIC_OK, 65)) return 29;
    /* The seed argument is older than saved, which must survive moving down a slot. */
    strcpy(tail, "let saved=0; fn seed(a,x){len(a)+x}; "
                 "sum([seed([7],{saved=[9];1});len([8])])+saved[0]+a60[0]");
    if (!check(source, RUSTIC_OK, 71)) return 20;
    strcpy(tail, "let i=0; sum({while i==0 || len([len([7]);len([8])-1]) {i=1;[5]}})+a60[0]");
    if (!check(source, RUSTIC_OK, 65)) return 21;
    strcpy(tail, "fn scored(a,b){a[0]+sum(b)}; scored([5],[len([7]);len([8])])+a60[0]");
    if (!check(source, RUSTIC_OK, 66)) return 22;
    if (!check("6 * 7", RUSTIC_OK, 42)) return 12;
    return 0;
}
