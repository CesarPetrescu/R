#include "rustic.h"

#include <stdio.h>
#include <string.h>

#define UNCHANGED 12345L

static int check(const char *source, const char *label, RusticStatus expected_status, long expected_value) {
    long value = UNCHANGED;
    RusticStatus status = rustic_eval_expression(source, &value);
    if (status != expected_status || value != expected_value) {
        fprintf(stderr, "%s: got %s (%ld), expected %s (%ld)\n", label,
                rustic_status_message(status), value, rustic_status_message(expected_status), expected_value);
        return 0;
    }
    return 1;
}

static int run_case(int bound, const char *program, const char *label,
                    RusticStatus status, long value) {
    char source[2048];
    size_t length = 0;
    int i;
    for (i = 0; i < bound; i++) {
        int written = snprintf(source + length, sizeof(source) - length, "let a%d=[%d];", i, i);
        if (written < 0 || (size_t)written >= sizeof(source) - length) return 0;
        length += (size_t)written;
    }
    if (strlen(program) >= sizeof(source) - length) return 0;
    strcpy(source + length, program);
    return check(source, label, status, value);
}

int main(void) {
    /* Only one slot is free. The input and each callback's local array can share it
     * after the elements have been copied, without changing order or count. */
    if (!run_case(63, "let seen=0; fn weight(x){let extra=len([1]);seen=seen*10+x;x+extra};"
                      "weighted_score([7,8],weight)+seen+a62[0]",
                  "temporary input and allocating callbacks", RUSTIC_OK, 157)) return 1;

    /* The callback needs two slots at once. Releasing the snapshotted input
     * must not depend on whether the store is already full. */
    if (!run_case(62, "fn weight(x){x+len([len([x])])};"
                      "weighted_score([7,8],weight)+a61[0]",
                  "temporary input and two-slot callback", RUSTIC_OK, 78)) return 11;
    if (!run_case(63, "fn weight(x){x+len([len([x])])}; weighted_score([7],weight)",
                  "two-slot callback with only one free slot",
                  RUSTIC_ERR_TOO_MANY_BINDINGS, UNCHANGED)) return 12;
    if (!run_case(62, "let input=[7];fn weight(x){x+len([len([x])])};"
                      "weighted_score(input,weight)",
                  "bound input cannot be reclaimed", RUSTIC_ERR_TOO_MANY_BINDINGS, UNCHANGED)) return 13;

    /* Removing the input moves the newer array saved by the callback argument. */
    if (!run_case(62, "let saved=0; fn weight(x){x+len([1])};"
                      "weighted_score([7,8],{saved=[11];weight})+saved[0]+a61[0]",
                  "remap a newer binding", RUSTIC_OK, 89)) return 2;
    if (!run_case(62, "fn keep(xs,n){xs[0]+n}; fn weight(x){x+len([1])};"
                      "keep([5],weighted_score([7,8],weight))+a61[0]",
                  "keep an enclosing call argument", RUSTIC_OK, 83)) return 3;
    if (!run_case(62, "fn weight(x){x+len([1])};"
                      "let xs=[weighted_score([7],weight)];xs[0]+a61[0]",
                  "keep the enclosing literal's reservation", RUSTIC_OK, 69)) return 10;

    /* The callback argument clears the old input's only named reference, but
     * the while's false recheck still needs the previous body result. */
    if (!run_case(64, "fn zero(x){0}; let i=0;"
                      "sum({while !i || weighted_score(a1,{a1=0;zero}) {i=1;a1}})+a63[0]",
                  "retain an older loop result", RUSTIC_OK, 64)) return 4;
    if (!run_case(62, "fn zero(x){len([8])-1};fn pass(f,n){f};let i=0;"
                      "sum({while !i || weighted_score(a1,pass({a1=0;zero},len([7]))) {i=1;a1}})+a61[0]",
                  "retain an older loop result during below-capacity reclamation", RUSTIC_OK, 62)) return 14;
    if (!run_case(64, "fn weight(x){x+len([1])}; weighted_score(a0,weight)",
                  "genuine exhaustion", RUSTIC_ERR_TOO_MANY_BINDINGS, UNCHANGED)) return 5;
    if (!run_case(63, "fn weight(x){len([1])/(8-x)}; weighted_score([7,8],weight)",
                  "reached callback error", RUSTIC_ERR_DIVISION_BY_ZERO, UNCHANGED)) return 6;
    if (!run_case(64, "1 || weighted_score([7,8],missing())",
                  "lazy operand at capacity", RUSTIC_OK, 1)) return 7;
    if (!check("weighted_score([],missing)", "callback lookup before empty reduction",
               RUSTIC_ERR_UNDEFINED_IDENTIFIER, UNCHANGED)) return 8;
    if (!check("fn weight(x){1/0}; weighted_score([],weight)+42", "empty input and recovery",
               RUSTIC_OK, 42)) return 9;
    return 0;
}
