#include "rustic.h"

#include <stdio.h>
#include <string.h>

static int check_zip(size_t bound_count, const char *program,
                     RusticStatus expected_status, long expected_output) {
    char source[2048];
    size_t used = 0;
    size_t i;
    long output = -123;
    RusticStatus status;

    for (i = 0; i < bound_count; i++) {
        int written = snprintf(source + used, sizeof(source) - used,
                               "let a%zu=[%zu]; ", i, i);
        if (written < 0 || (size_t)written >= sizeof(source) - used) {
            return 0;
        }
        used += (size_t)written;
    }
    if (strlen(program) >= sizeof(source) - used) {
        return 0;
    }
    strcpy(source + used, program);

    status = rustic_eval_expression(source, &output);
    if (status != expected_status || output != expected_output) {
        fprintf(stderr, "%zu bound arrays, %s: got %s (%ld), expected %s (%ld)\n",
                bound_count, program, rustic_status_message(status), output,
                rustic_status_message(expected_status), expected_output);
        return 0;
    }
    return 1;
}

int main(void) {
    const char *older_left = "let a=[3]; let i=0; fn pair(x,y){x+y+len([x])}; "
                             "sum({while if i {len(zip_with(a,a0,{a=0;pair}))-1} "
                             "else {1} {i=1;a};})";
    const char *older_right = "let a=[3]; let i=0; fn pair(x,y){x+y+len([x])}; "
                              "sum({while if i {len(zip_with(a0,a,{a=0;pair}))-1} "
                              "else {1} {i=1;a};})";
    int ok = 1;

    /* Either temporary input can relinquish the last slot to the callback. */
    ok &= check_zip(63, "fn pair(x,y){x+y+len([x])}; sum(zip_with(a0,[4],pair))",
                    RUSTIC_OK, 5);
    ok &= check_zip(63, "fn pair(x,y){x+y+len([x])}; sum(zip_with([4],a0,pair))",
                    RUSTIC_OK, 5);
    /* Both snapshots are needed, but neither input slot is; stop at the shorter side. */
    ok &= check_zip(62, "fn pair(x,y){x*10+y+len([x])+len([y])}; "
                        "sum(zip_with([1,2],[3,4,5],pair)) + a61[0]",
                    RUSTIC_OK, 102);
    /* Keep the earlier argument and the partially built literal live. */
    ok &= check_zip(62, "fn pair(x,y){x+y+len([x])}; "
                        "sum(concat([50],zip_with(a1,[4],pair)))",
                    RUSTIC_OK, 56);
    ok &= check_zip(62, "fn pair(x,y){x+y+len([x])}; "
                        "sum([7,zip_with(a1,[4],pair)[0]])",
                    RUSTIC_OK, 13);
    /* The callback may update a bound source without changing later pairs. */
    ok &= check_zip(63, "a0=push(a0,2); fn pair(x,y){a0=[99]; x+y}; "
                        "sum(zip_with(a0,[4,8],pair)) + a0[0]",
                    RUSTIC_OK, 113);

    ok &= check_zip(64, "fn pair(x,y){x+y+len([x])}; sum(zip_with(a0,a1,pair))",
                    RUSTIC_ERR_TOO_MANY_BINDINGS, -123);
    ok &= check_zip(64, "fn pair(x,y){x+y}; sum(zip_with(a0,a1,pair))",
                    RUSTIC_ERR_TOO_MANY_BINDINGS, -123);
    ok &= check_zip(63, "fn pair(x,y){x/(y-y)}; sum(zip_with(a0,[4],pair))",
                    RUSTIC_ERR_DIVISION_BY_ZERO, -123);
    ok &= check_zip(63, "fn pair(x,y){[x+y]}; sum(zip_with(a0,[4],pair))",
                    RUSTIC_ERR_EXPECTED_INTEGER, -123);
    ok &= check_zip(63, "fn pair(x,y){x/(y-y)}; len(zip_with(a0,[],pair))",
                    RUSTIC_OK, 0);
    ok &= check_zip(0, "fn pair(x,y){x+y}; zip_with([3],[4],pair)[0]",
                    RUSTIC_OK, 7);

    /* A false recheck still needs the previous body result after a later
     * argument clears its binding. The callback needs one more slot. */
    ok &= check_zip(62, older_left, RUSTIC_OK, 3);
    ok &= check_zip(62, older_right, RUSTIC_OK, 3);
    ok &= check_zip(63, older_left, RUSTIC_ERR_TOO_MANY_BINDINGS, -123);
    ok &= check_zip(63, older_right, RUSTIC_ERR_TOO_MANY_BINDINGS, -123);

    /* Without a callback allocation, exhaustion must still be detected when
     * building the result. For an empty input only the final cleanup runs. */
    ok &= check_zip(63, "let a=[3]; let i=0; fn pair(x,y){x+y}; "
                        "sum({while if i {len(zip_with(a,a0,{a=0;pair}))-1} "
                        "else {1} {i=1;a};})", RUSTIC_ERR_TOO_MANY_BINDINGS, -123);
    ok &= check_zip(63, "let a=[]; let i=0; fn pair(x,y){1/0}; "
                        "len({while if i {len(zip_with(a,a0,{a=0;pair}))} "
                        "else {1} {i=1;a};})", RUSTIC_ERR_TOO_MANY_BINDINGS, -123);

    /* The previous body result need not be one of the inputs. */
    ok &= check_zip(62, "let i=0; fn pair(x,y){x+y+len([x])}; "
                        "sum({while if i {len(zip_with(a0,[4],pair))-1} "
                        "else {1} {i=1;[3]};}) + a61[0]", RUSTIC_OK, 64);

    /* Older but consumed temporaries remain reusable outside a condition.
     * Inside a condition, a temporary created before zip is also reusable. */
    ok &= check_zip(63, "fn pair(x,y){x+y}; len([4])+sum(zip_with(a0,a1,pair))",
                    RUSTIC_OK, 2);
    ok &= check_zip(62, "let i=0; fn pair(x,y){x+y}; "
                        "sum({while if i {len([4])+len(zip_with(a0,a1,pair))-2} "
                        "else {1} {i=1;[3]};})", RUSTIC_OK, 3);
    /* A first check can reclaim an earlier operand's consumed literal. A
     * stale slot count would keep the zip result in that slot on recheck. */
    ok &= check_zip(63, "let i=0; fn pair(x,y){x+y}; len([4])+"
                        "sum({while len(zip_with(a0,a1,pair))-(if i {1} else {i=1;0}) {a1};})",
                    RUSTIC_OK, 2);
    ok &= check_zip(63, "fn pair(x,y){x+y}; len([4])+"
                        "{while len(zip_with(a0,a1,pair)) {[8][0];break;}}",
                    RUSTIC_OK, 9);
    /* The empty path only compacts once; never invoke the callback. */
    ok &= check_zip(63, "a0=[]; fn bad(x,y){1/0}; len([4])+"
                        "{while len(zip_with(a0,a1,bad)) {0}; len([7])}",
                    RUSTIC_OK, 2);
    /* Preserve and remap a newer binding when the consumed literal moves. */
    ok &= check_zip(62, "let saved=0; fn pair(x,y){x+y}; len([{saved=[8];0}])+"
                        "{while len(zip_with(a0,a1,pair))-1 {0}}+saved[0]+len([7])+a61[0]",
                    RUSTIC_OK, 71);
    /* An inner first check must still protect its enclosing loop's result. */
    ok &= check_zip(62, "let i=0; fn pair(x,y){x+y}; "
                        "sum({while i==0 || len([4])+{while len(zip_with(a0,a1,pair))-1 {0}}"
                        "+len([7])==0 {i=1;[3]};})+a61[0]",
                    RUSTIC_OK, 64);
    ok &= check_zip(64, "fn pair(x,y){x+y}; len(a0)+{while len(zip_with(a0,a1,pair)) {0}}",
                    RUSTIC_ERR_TOO_MANY_BINDINGS, -123);
    /* The condition's protection must end before evaluating the loop body. */
    ok &= check_zip(63, "fn pair(x,y){x+y}; let i=0; "
                        "sum({while i<2 {if i {sum(zip_with(a0,a1,pair))} else {0}; "
                        "i=i+1; [3]};})", RUSTIC_OK, 3);
    ok &= check_zip(0, "6 * 7", RUSTIC_OK, 42);
    return ok ? 0 : 1;
}
