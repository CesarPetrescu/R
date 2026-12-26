#include "rustic.h"

#include <stdio.h>
#include <string.h>

static int check(unsigned int live_arrays, const char *body,
                 RusticStatus expected_status, long expected_output) {
    char source[2048];
    size_t used = 0;
    unsigned int i;
    long output = -123;
    RusticStatus status;

    for (i = 0; i < live_arrays; i++) {
        int written = snprintf(source + used, sizeof(source) - used,
                               "let a%u=[%u]; ", i, i);
        if (written < 0 || (size_t)written >= sizeof(source) - used) {
            return 0;
        }
        used += (size_t)written;
    }
    if (strlen(body) >= sizeof(source) - used) {
        return 0;
    }
    strcpy(source + used, body);
    status = rustic_eval_expression(source, &output);
    if (status != expected_status || output != expected_output) {
        fprintf(stderr, "%u bound arrays, %s: got %s (%ld), expected %s (%ld)\n",
                live_arrays, body, rustic_status_message(status), output,
                rustic_status_message(expected_status), expected_output);
        return 0;
    }
    return 1;
}

int main(void) {
    /* After reading the input, both callbacks can reuse the remaining slot. */
    if (!check(63, "fn step(acc,x){acc+x+len([x])}; fold([4,8],0,step)",
               RUSTIC_OK, 14)) return 1;
    /* An enclosing argument and the outer literal each count as live roots. */
    if (!check(62, "fn step(acc,x){acc+x+len([x])}; fn add(xs,n){xs[0]+n}; "
                   "add([50],fold([4,8],0,step)) + a61[0]",
               RUSTIC_OK, 125)) return 2;
    if (!check(62, "fn step(acc,x){acc+x+len([x])}; [fold([4,8],0,step)][0]",
               RUSTIC_OK, 14)) return 3;
    if (!check(63, "fn step(acc,x){acc+x+len([x])}; let i=0; let total=0; "
                   "while i<65 { total=total+fold([1],0,step); i=i+1; }; total",
               RUSTIC_OK, 130)) return 4;
    /* All 64 slots really are in use when the fold input is still bound. */
    if (!check(64, "fn step(acc,x){acc+x+len([x])}; fold(a0,0,step)",
               RUSTIC_ERR_TOO_MANY_BINDINGS, -123)) return 5;
    if (!check(63, "fn bad(acc,x){[x]}; fold([4],0,bad)",
               RUSTIC_ERR_EXPECTED_INTEGER, -123)) return 6;
    if (!check(0, "fn bad(acc,x){1/0}; fold([],7,bad)",
               RUSTIC_OK, 7)) return 7;
    /* The prior body result still owns xs on the false condition recheck,
     * even though the second argument clears the binding before the reducer. */
    if (!check(0, "let xs=[3]; let i=0; fn add(a,b){a+b+len([b])}; "
                  "sum({while fold(xs,{if i {xs=0;0} else {0}},add)-4*i {i=1;xs};})",
               RUSTIC_OK, 3)) return 8;
    /* A different, unbound previous result also survives; the reducer can
     * still allocate after reclaiming its input from the last free slot. */
    if (!check(62, "let i=0; fn add(a,b){a+b+len([b])}; "
                   "sum({while fold([1],0,add)-2*i {i=1;[3]};})+a61[0]",
               RUSTIC_OK, 64)) return 9;
    if (!check(63, "let i=0; fn add(a,b){a+b+len([b])}; "
                   "sum({while fold([1],0,add)-2*i {i=1;[3]};})",
               RUSTIC_ERR_TOO_MANY_BINDINGS, -123)) return 10;
    if (!check(63, "fn bad(a,b){len([b])+1/0}; fold([4],0,bad)",
               RUSTIC_ERR_DIVISION_BY_ZERO, -123)) return 11;
    /* A fold must not regress a later allocation after a consumed sibling. */
    if (!check(63, "fn add(a,b){a+b}; len([4])+fold(a0,0,add)+len([7])",
               RUSTIC_OK, 2)) return 12;
    /* The reducer itself can also use that slot before the call finishes. */
    if (!check(63, "fn step(a,b){a+b+len([b])}; len([4])+fold(a0,0,step)",
               RUSTIC_OK, 2)) return 13;
    /* An empty source skips the reducer and still reclaims the dead slot. */
    if (!check(63, "a0=[]; fn bad(a,b){1/0}; len([4])+fold(a0,0,bad)+len([7])",
               RUSTIC_OK, 2)) return 14;
    /* On a recheck, free temporaries made in this condition, not its prior result. */
    if (!check(62, "let i=0; fn step(a,b){a+b+len([b])}; "
                   "sum({while len([4])+fold(a0,0,step)-2*i {i=1;[3]};})+a61[0]",
               RUSTIC_OK, 64)) return 15;
    /* Before the first body, fold can reclaim an earlier operand's dead slot.
     * The empty input also exercises cleanup without any reducer calls. */
    if (!check(63, "fn add(a,b){a+b}; len([4])+{while fold(a0,0,add)+len([7])-1 {0}}+a62[0]",
               RUSTIC_OK, 63)) return 16;
    if (!check(63, "a0=[]; fn bad(a,b){1/0}; len([4])+{while fold(a0,0,bad)+len([7])-1 {0}}+a62[0]",
               RUSTIC_OK, 63)) return 17;
    if (!check(63, "fn step(a,b){a+b+len([b])}; len([4])+{while fold(a0,0,step)-1 {0}}+a62[0]",
               RUSTIC_OK, 63)) return 18;
    /* A true first check must also leave room for the first body allocation. */
    if (!check(63, "fn add(a,b){a+b}; len([4])+{while fold(a0,0,add)+len([7]) {[8][0];break;}}+a62[0]",
               RUSTIC_OK, 71)) return 19;
    /* An inner first check can free a temporary made by the enclosing recheck,
     * but must retain the enclosing loop's previous unbound result. */
    if (!check(62, "fn step(a,b){a+b+len([b])}; let i=0; "
                   "sum({while i==0 || len([4])+{while fold(a0,0,step)-1 {0}}==0 {i=1;[3]};})+a61[0]",
               RUSTIC_OK, 64)) return 20;
    /* Freeing the earlier literal must remap the newer live binding. */
    if (!check(62, "let saved=0; fn add(a,b){a+b}; "
                   "len([{saved=[8];0}])+{while fold(a0,0,add)+len([7])-1 {0}}+saved[0]+a61[0]",
               RUSTIC_OK, 70)) return 21;
    if (!check(64, "fn step(a,b){a+b+len([b])}; len(a0)+{while fold(a0,0,step)-1 {0}}",
               RUSTIC_ERR_TOO_MANY_BINDINGS, -123)) return 22;
    /* The false check must not bring the reclaimed outer literal back. */
    if (!check(63, "fn step(a,b){a+b+len([b])}; len([4])+{while fold(a0,0,step)-1 {0}}+len([7])",
               RUSTIC_OK, 2)) return 23;
    if (!check(0, "6*7", RUSTIC_OK, 42)) return 24;
    return 0;
}
