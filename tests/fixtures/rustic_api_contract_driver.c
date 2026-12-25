#include "rustic.h"

#include <limits.h>
#include <stdio.h>
#include <string.h>

static int append_text(char *buffer, size_t capacity, const char *text) {
    size_t used = strlen(buffer);
    size_t length = strlen(text);
    if (used + length + 1 > capacity) {
        return 0;
    }
    memcpy(buffer + used, text, length + 1);
    return 1;
}

static int append_repeated(char *buffer, size_t capacity, const char *text, int count) {
    while (count-- > 0) {
        if (!append_text(buffer, capacity, text)) {
            return 0;
        }
    }
    return 1;
}

int main(void) {
    long out = 123;
    char source[128];

    if (rustic_eval_expression("let x = 2 + 3; x * 4", &out) != RUSTIC_OK || out != 20) {
        return 1;
    }
    if (rustic_eval_expression("999999999999999999999999999999999999999", &out) !=
            RUSTIC_ERR_INTEGER_OVERFLOW || out != 20) {
        return 2;
    }
    if (strcmp(rustic_status_message(RUSTIC_ERR_INTEGER_OVERFLOW), "integer overflow") != 0) {
        return 3;
    }
    if (snprintf(source, sizeof(source), "let x = %ld; x + 1", LONG_MAX) < 0 ||
            rustic_eval_expression(source, &out) != RUSTIC_ERR_INTEGER_OVERFLOW || out != 20) {
        return 6;
    }
    if (snprintf(source, sizeof(source), "let x = 0 - %ld - 1; x / -1", LONG_MAX) < 0 ||
            rustic_eval_expression(source, &out) != RUSTIC_ERR_INTEGER_OVERFLOW || out != 20) {
        return 7;
    }
    if (snprintf(source, sizeof(source), "sum([%ld, 1])", LONG_MAX) < 0 ||
            rustic_eval_expression(source, &out) != RUSTIC_ERR_INTEGER_OVERFLOW || out != 20) {
        return 8;
    }
    if (snprintf(source, sizeof(source), "prefix_sum([%ld, 1])[1]", LONG_MAX) < 0 ||
            rustic_eval_expression(source, &out) != RUSTIC_ERR_INTEGER_OVERFLOW || out != 20) {
        return 9;
    }
    if (snprintf(source, sizeof(source), "window_sum([%ld, 1], 2)[0]", LONG_MAX) < 0 ||
            rustic_eval_expression(source, &out) != RUSTIC_ERR_INTEGER_OVERFLOW || out != 20) {
        return 10;
    }
    if (snprintf(source, sizeof(source), "moving_average_sum([%ld, 1], 2)[0]", LONG_MAX) < 0 ||
            rustic_eval_expression(source, &out) != RUSTIC_ERR_INTEGER_OVERFLOW || out != 20) {
        return 11;
    }
    if (snprintf(source, sizeof(source), "chunk_sum([%ld, 1], 2)[0]", LONG_MAX) < 0 ||
            rustic_eval_expression(source, &out) != RUSTIC_ERR_INTEGER_OVERFLOW || out != 20) {
        return 12;
    }
    if (snprintf(source, sizeof(source), "adjacent_diff([-1, %ld])[1]", LONG_MAX) < 0 ||
            rustic_eval_expression(source, &out) != RUSTIC_ERR_INTEGER_OVERFLOW || out != 20) {
        return 13;
    }
    if (snprintf(source, sizeof(source), "variance_sum([%ld, 1])", LONG_MAX) < 0 ||
            rustic_eval_expression(source, &out) != RUSTIC_ERR_INTEGER_OVERFLOW || out != 20) {
        return 14;
    }
    if (snprintf(source, sizeof(source), "median([%ld, %ld])", LONG_MAX, LONG_MAX) < 0 ||
            rustic_eval_expression(source, &out) != RUSTIC_ERR_INTEGER_OVERFLOW || out != 20) {
        return 15;
    }
    if (snprintf(source, sizeof(source), "top_sum([%ld, 1], 2)", LONG_MAX) < 0 ||
            rustic_eval_expression(source, &out) != RUSTIC_ERR_INTEGER_OVERFLOW || out != 20) {
        return 16;
    }
    if (snprintf(source, sizeof(source), "fn id(x) { x }; weighted_score([%ld, 1], id)", LONG_MAX) < 0 ||
            rustic_eval_expression(source, &out) != RUSTIC_ERR_INTEGER_OVERFLOW || out != 20) {
        return 17;
    }
    if (snprintf(source, sizeof(source), "histogram_pairs_score([%ld], [2])", LONG_MAX) < 0 ||
            rustic_eval_expression(source, &out) != RUSTIC_ERR_INTEGER_OVERFLOW || out != 20) {
        return 18;
    }
    if (snprintf(source, sizeof(source), "histogram_pairs_score([%ld, 1], [1, 1])", LONG_MAX) < 0 ||
            rustic_eval_expression(source, &out) != RUSTIC_ERR_INTEGER_OVERFLOW || out != 20) {
        return 19;
    }
    if (snprintf(source, sizeof(source), "histogram_distance_score([1], [0 - %ld - 1], [])", LONG_MAX) < 0 ||
            rustic_eval_expression(source, &out) != RUSTIC_ERR_INTEGER_OVERFLOW || out != 20) {
        return 20;
    }
    if (snprintf(source, sizeof(source), "histogram_within_distance([1], [%ld], [2], %ld)", LONG_MAX, LONG_MAX) < 0 ||
            rustic_eval_expression(source, &out) != RUSTIC_ERR_INTEGER_OVERFLOW || out != 20) {
        return 21;
    }
    if (snprintf(source, sizeof(source), "outlier_score([-1], %ld, %ld)", LONG_MAX, LONG_MAX) < 0 ||
            rustic_eval_expression(source, &out) != RUSTIC_ERR_INTEGER_OVERFLOW || out != 20) {
        return 22;
    }
    if (snprintf(source, sizeof(source), "outlier_score([0, 0], %ld, %ld)", LONG_MAX, LONG_MAX) < 0 ||
            rustic_eval_expression(source, &out) != RUSTIC_ERR_INTEGER_OVERFLOW || out != 20) {
        return 23;
    }
    {
        char nested[2050];
        size_t i;
        for (i = 0; i < 1024; i++) {
            nested[i] = '(';
            nested[1025 + i] = ')';
        }
        nested[1024] = '1';
        nested[2049] = '\0';
        if (rustic_eval_expression(nested, &out) != RUSTIC_ERR_STEP_LIMIT_EXCEEDED || out != 20) {
            return 24;
        }
        if (rustic_eval_expression("2 + 3", &out) != RUSTIC_OK || out != 5) {
            return 25;
        }
        out = 20;
    }
    {
        char name[65];
        memset(name, 'a', 64);
        name[64] = '\0';
        if (snprintf(source, sizeof(source), "let %s = 5; 1", name) < 0 ||
                rustic_eval_expression(source, &out) != RUSTIC_ERR_IDENTIFIER_TOO_LONG || out != 20) {
            return 26;
        }
    }
    if (strcmp(rustic_status_message(RUSTIC_ERR_IDENTIFIER_TOO_LONG), "identifier too long") != 0) {
        return 27;
    }
    if (rustic_eval_expression("2 + 3", &out) != RUSTIC_OK || out != 5) {
        return 28;
    }
    out = 20;
    if (snprintf(source, sizeof(source), "match 1 { 1 => 9, -%lu => 0 }",
                 (unsigned long)LONG_MAX + 2UL) < 0 ||
            rustic_eval_expression(source, &out) != RUSTIC_ERR_INTEGER_OVERFLOW || out != 20) {
        return 29;
    }
    if (snprintf(source, sizeof(source), "let low = 0 - %ld - 1; match low { -%lu => 31, _ => 0 }",
                 LONG_MAX, (unsigned long)LONG_MAX + 1UL) < 0 ||
            rustic_eval_expression(source, &out) != RUSTIC_OK || out != 31) {
        return 30;
    }
    if (snprintf(source, sizeof(source), "let low = -%lu; low / 2", (unsigned long)LONG_MAX + 1UL) < 0 ||
            rustic_eval_expression(source, &out) != RUSTIC_OK || out != LONG_MIN / 2) {
        return 31;
    }
    out = 20;
    if (snprintf(source, sizeof(source), "-%lu", (unsigned long)LONG_MAX + 2UL) < 0 ||
            rustic_eval_expression(source, &out) != RUSTIC_ERR_INTEGER_OVERFLOW || out != 20) {
        return 32;
    }
    if (snprintf(source, sizeof(source), "--%lu", (unsigned long)LONG_MAX + 1UL) < 0 ||
            rustic_eval_expression(source, &out) != RUSTIC_ERR_INTEGER_OVERFLOW || out != 20) {
        return 33;
    }
    if (rustic_eval_expression("2 + 3", &out) != RUSTIC_OK || out != 5) {
        return 34;
    }
    out = 20;
    if (rustic_eval_expression("3 > 2 > 1", &out) != RUSTIC_ERR_EXPECTED_OPERATOR || out != 20 ||
            strcmp(rustic_status_message(RUSTIC_ERR_EXPECTED_OPERATOR), "expected operator") != 0) {
        return 35;
    }
    if (rustic_eval_expression("0 && 1 < 2 < 3", &out) != RUSTIC_ERR_EXPECTED_OPERATOR || out != 20) {
        return 36;
    }
    if (rustic_eval_expression("(3 > 2) == 1", &out) != RUSTIC_OK || out != 1) {
        return 37;
    }
    out = 20;
    {
        char match_source[8192];
        size_t used;
        size_t i;
        int written = snprintf(match_source, sizeof(match_source), "match 0 { ");
        if (written < 0 || (size_t)written >= sizeof(match_source)) {
            return 38;
        }
        used = (size_t)written;
        for (i = 0; i < 520; i++) {
            written = snprintf(match_source + used, sizeof(match_source) - used, "%zu => 1, ", i + 1);
            if (written < 0 || (size_t)written >= sizeof(match_source) - used) {
                return 39;
            }
            used += (size_t)written;
        }
        written = snprintf(match_source + used, sizeof(match_source) - used, "_ => 7 }");
        if (written < 0 || (size_t)written >= sizeof(match_source) - used ||
                rustic_eval_expression(match_source, &out) != RUSTIC_ERR_STEP_LIMIT_EXCEEDED || out != 20) {
            return 40;
        }
    }
    out = 20;
    if (rustic_eval_expression("while 0 { 1 } !0", &out) != RUSTIC_ERR_EXPECTED_SEMICOLON || out != 20) {
        return 43;
    }
    if (rustic_eval_expression("while 0 { 1 } -2", &out) != RUSTIC_ERR_EXPECTED_SEMICOLON || out != 20) {
        return 44;
    }
    if (rustic_eval_expression("while 0 { 1 } [2][0]", &out) != RUSTIC_ERR_EXPECTED_SEMICOLON || out != 20) {
        return 45;
    }
    if (rustic_eval_expression("1 (2)", &out) != RUSTIC_ERR_EXPECTED_SEMICOLON || out != 20 ||
            strcmp(rustic_status_message(RUSTIC_ERR_EXPECTED_SEMICOLON), "expected semicolon") != 0) {
        return 42;
    }
    if (rustic_eval_expression("match 0 { 0 => 7, _ => 8 }", &out) != RUSTIC_OK || out != 7) {
        return 41;
    }
    out = 20;
    if (rustic_eval_expression("fn choose(x, y, x) { x }; choose(1, 2, 3)", &out) !=
            RUSTIC_ERR_DUPLICATE_PARAMETER || out != 20 ||
            strcmp(rustic_status_message(RUSTIC_ERR_DUPLICATE_PARAMETER), "duplicate parameter") != 0) {
        return 48;
    }
    if (rustic_eval_expression("fn choose(x, y) { y }; choose(1, 2)", &out) != RUSTIC_OK || out != 2) {
        return 49;
    }
    out = 20;
    {
        char skipped[2048];
        size_t used;
        size_t i;
        int written = snprintf(skipped, sizeof(skipped), "while 1 { break; ");
        if (written < 0 || (size_t)written >= sizeof(skipped)) {
            return 48;
        }
        used = (size_t)written;
        for (i = 0; i < 600; i++) {
            written = snprintf(skipped + used, sizeof(skipped) - used, "0; ");
            if (written < 0 || (size_t)written >= sizeof(skipped) - used) {
                return 49;
            }
            used += (size_t)written;
        }
        written = snprintf(skipped + used, sizeof(skipped) - used, "}; 9");
        if (written < 0 || (size_t)written >= sizeof(skipped) - used ||
                rustic_eval_expression(skipped, &out) != RUSTIC_ERR_STEP_LIMIT_EXCEEDED || out != 20) {
            return 50;
        }
    }
    if (rustic_eval_expression("while 1 { break; { 3 }; 9 }; 7", &out) != RUSTIC_OK || out != 7) {
        return 51;
    }
    if (rustic_eval_expression("sum([1, 2,])", &out) != RUSTIC_OK || out != 3) {
        return 54;
    }
    if (rustic_eval_expression("[1,,][0]", &out) != RUSTIC_ERR_EXPECTED_INTEGER || out != 3) {
        return 55;
    }
    if (rustic_eval_expression("0 && [1, 2,]", &out) != RUSTIC_OK || out != 0) {
        return 56;
    }
    out = 20;
    {
        char skipped[2048];
        size_t used;
        int written = snprintf(skipped, sizeof(skipped), "while 1 { if 1 { break; } else { ");
        if (written < 0 || (size_t)written + 1024 + 16 >= sizeof(skipped)) {
            return 52;
        }
        used = (size_t)written;
        memset(skipped + used, ' ', 1024);
        used += 1024;
        written = snprintf(skipped + used, sizeof(skipped) - used, "0 }; 7 }; 9");
        if (written < 0 || (size_t)written >= sizeof(skipped) - used ||
                rustic_eval_expression(skipped, &out) != RUSTIC_ERR_STEP_LIMIT_EXCEEDED || out != 20) {
            return 53;
        }
    }
    if (rustic_eval_expression("0 && missing(1,,)", &out) != RUSTIC_ERR_EXPECTED_INTEGER || out != 20) {
        return 58;
    }
    if (rustic_eval_expression("fn add(a, b) { a + b }; add(2, 3,)", &out) != RUSTIC_OK || out != 5) {
        return 59;
    }
    out = 20;
    if (rustic_eval_expression("sum([1],,)", &out) != RUSTIC_ERR_EXPECTED_INTEGER || out != 20) {
        return 60;
    }
    if (rustic_eval_expression("[9][len(push([0], 1))-2]", &out) != RUSTIC_OK || out != 9) {
        return 61;
    }
    if (rustic_eval_expression("[9][len(push([0], 1))-1]", &out) !=
            RUSTIC_ERR_ARRAY_INDEX_OUT_OF_BOUNDS || out != 9) {
        return 62;
    }
    if (rustic_eval_expression("[9][len(push([0], 1))-2]", &out) != RUSTIC_OK || out != 9) {
        return 63;
    }
    out = 20;
    if (rustic_eval_expression("match 0 { 0 => 7, _ => 8, _ => 9 }", &out) !=
            RUSTIC_ERR_DUPLICATE_MATCH_DEFAULT || out != 20 ||
            strcmp(rustic_status_message(RUSTIC_ERR_DUPLICATE_MATCH_DEFAULT), "duplicate match default") != 0) {
        return 64;
    }
    if (rustic_eval_expression("match 0 { 0 => 7, 0 => 8 }", &out) !=
            RUSTIC_ERR_DUPLICATE_MATCH_PATTERN || out != 20 ||
            strcmp(rustic_status_message(RUSTIC_ERR_DUPLICATE_MATCH_PATTERN), "duplicate match pattern") != 0) {
        return 66;
    }
    if (rustic_eval_expression("match 0 { _ => 6 }", &out) != RUSTIC_OK || out != 6) {
        return 65;
    }
    out = 20;
    if (rustic_eval_expression("fn f() { 1 }; fn f() { 2 }; f()", &out) !=
            RUSTIC_ERR_DUPLICATE_FUNCTION || out != 20 ||
            strcmp(rustic_status_message(RUSTIC_ERR_DUPLICATE_FUNCTION), "duplicate function") != 0) {
        return 67;
    }
    if (rustic_eval_expression("fn f() { 1 }; { fn f() { 2 }; f() } + f()", &out) != RUSTIC_OK || out != 3) {
        return 68;
    }
    out = 20;
    if (rustic_eval_expression("let xs = [1]; xs[1] = 9; xs[0]", &out) !=
            RUSTIC_ERR_ARRAY_INDEX_OUT_OF_BOUNDS || out != 20) {
        return 69;
    }
    if (rustic_eval_expression("let xs = [1]; xs[0] = [2]", &out) !=
            RUSTIC_ERR_EXPECTED_INTEGER || out != 20) {
        return 70;
    }
    if (rustic_eval_expression("let xs = [1]; xs[0] = 9; xs[0]", &out) != RUSTIC_OK || out != 9) {
        return 71;
    }
    out = 20;
    if (rustic_eval_expression("let n = 4; n[0]", &out) != RUSTIC_ERR_EXPECTED_ARRAY || out != 20 ||
            strcmp(rustic_status_message(RUSTIC_ERR_EXPECTED_ARRAY), "expected array") != 0) {
        return 72;
    }
    if (rustic_eval_expression("4[1 / 0]", &out) != RUSTIC_ERR_DIVISION_BY_ZERO || out != 20) {
        return 73;
    }
    if (rustic_eval_expression("[9][1]", &out) != RUSTIC_ERR_ARRAY_INDEX_OUT_OF_BOUNDS || out != 20) {
        return 74;
    }
    if (rustic_eval_expression("[9][0]", &out) != RUSTIC_OK || out != 9) {
        return 75;
    }
    out = 20;
    if (rustic_eval_expression("let n = 3; n()", &out) != RUSTIC_ERR_EXPECTED_FUNCTION || out != 20 ||
            strcmp(rustic_status_message(RUSTIC_ERR_EXPECTED_FUNCTION), "expected function") != 0) {
        return 76;
    }
    if (rustic_eval_expression("let xs = [1]; xs(0)", &out) != RUSTIC_ERR_EXPECTED_FUNCTION || out != 20) {
        return 77;
    }
    if (rustic_eval_expression("missing()", &out) != RUSTIC_ERR_UNDEFINED_IDENTIFIER || out != 20) {
        return 78;
    }
    if (rustic_eval_expression("fn f() { 7 }; let g = f; g()", &out) != RUSTIC_OK || out != 7) {
        return 79;
    }
    out = 20;
    if (rustic_eval_expression(NULL, &out) != RUSTIC_ERR_INVALID_ARGUMENT || out != 20) {
        return 80;
    }
    if (rustic_eval_expression("1", NULL) != RUSTIC_ERR_INVALID_ARGUMENT) {
        return 81;
    }
    if (rustic_eval_expression(NULL, NULL) != RUSTIC_ERR_INVALID_ARGUMENT) {
        return 82;
    }
    if (strcmp(rustic_status_message(RUSTIC_ERR_INVALID_ARGUMENT), "invalid argument") != 0) {
        return 83;
    }
    if (rustic_eval_expression("6 * 7", &out) != RUSTIC_OK || out != 42) {
        return 84;
    }
    if (rustic_eval_expression("sum({ [5]; let marker = push([0], 1); }) / 0", &out) !=
            RUSTIC_ERR_DIVISION_BY_ZERO || out != 42) {
        return 100;
    }
    if (rustic_eval_expression("{ [5]; let marker = push([0], 1); }[0]", &out) !=
            RUSTIC_OK || out != 5) {
        return 101;
    }
    if (rustic_eval_expression(
            "let a=[5]; let i=0; sum({while !i || {let j=0; "
            "while !j || len(push(a,{a=0;1})) {if j {break;} else {j=1;[2]}}; "
            "len([8])-1} {i=1;a}}) / 0", &out) != RUSTIC_ERR_DIVISION_BY_ZERO || out != 5) {
        return 102;
    }
    if (rustic_eval_expression("6 * 7", &out) != RUSTIC_OK || out != 42) {
        return 103;
    }
    {
        char patterns[4096];
        size_t i;
        size_t used;
        int written;
        /* One statement step leaves 511 slots for the arm's literals. */
        written = snprintf(patterns, sizeof(patterns), "match 510 { 0");
        if (written < 0 || (size_t)written >= sizeof(patterns)) {
            return 85;
        }
        used = (size_t)written;
        for (i = 1; i <= 510; i++) {
            written = snprintf(patterns + used, sizeof(patterns) - used, "|%zu", i);
            if (written < 0 || (size_t)written >= sizeof(patterns) - used) {
                return 86;
            }
            used += (size_t)written;
        }
        written = snprintf(patterns + used, sizeof(patterns) - used, " => 7 }");
        if (written < 0 || (size_t)written >= sizeof(patterns) - used ||
                rustic_eval_expression(patterns, &out) != RUSTIC_OK || out != 7) {
            return 87;
        }
        written = snprintf(patterns + used, sizeof(patterns) - used, "|511 => 6 }");
        if (written < 0 || (size_t)written >= sizeof(patterns) - used ||
                rustic_eval_expression(patterns, &out) != RUSTIC_ERR_STEP_LIMIT_EXCEEDED || out != 7) {
            return 88;
        }
    }
    if (rustic_eval_expression("match 2 { 1 | 2 => 9, 0x2 | 3 => 8 }", &out) !=
            RUSTIC_ERR_DUPLICATE_MATCH_PATTERN || out != 7) {
        return 89;
    }
    if (rustic_eval_expression("match 2 { 1 | 2 => 9, 3 | => 8 }", &out) !=
            RUSTIC_ERR_EXPECTED_INTEGER || out != 7) {
        return 90;
    }
    if (snprintf(source, sizeof(source), "match 2 { 1 | 2 => 9, 3 | %ld0 => 8 }", LONG_MAX) < 0 ||
            rustic_eval_expression(source, &out) != RUSTIC_ERR_INTEGER_OVERFLOW || out != 7) {
        return 91;
    }
    if (rustic_eval_expression("match 2 { 1 | 2 => 9 }", &out) != RUSTIC_OK || out != 9) {
        return 92;
    }
    out = 20;
    if (rustic_eval_expression("match 2 { 3..=1 => 9, _ => 0 }", &out) != RUSTIC_ERR_EMPTY_RANGE_PATTERN ||
            out != 20 || strcmp(rustic_status_message(RUSTIC_ERR_EMPTY_RANGE_PATTERN), "empty range pattern") != 0) {
        return 93;
    }
    out = 20;
    if (rustic_eval_expression("match 2 { 1..=3 | 2 => 9, _ => 0 }", &out) !=
            RUSTIC_ERR_DUPLICATE_MATCH_PATTERN || out != 20) {
        return 94;
    }
    if (rustic_eval_expression("match 3 { 2..=4 => 9, _ => 0 }", &out) != RUSTIC_OK || out != 9) {
        return 95;
    }
    out = 20;
    {
        char patterns[8192];
        size_t i;
        size_t used;
        int written;
        /* One statement step leaves 511 slots for the arm's closed ranges. */
        written = snprintf(patterns, sizeof(patterns), "match 510 { 0..=0");
        if (written < 0 || (size_t)written >= sizeof(patterns)) {
            return 96;
        }
        used = (size_t)written;
        for (i = 1; i <= 510; i++) {
            written = snprintf(patterns + used, sizeof(patterns) - used, "|%zu..=%zu", i, i);
            if (written < 0 || (size_t)written >= sizeof(patterns) - used) {
                return 97;
            }
            used += (size_t)written;
        }
        written = snprintf(patterns + used, sizeof(patterns) - used, " => 7 }");
        if (written < 0 || (size_t)written >= sizeof(patterns) - used ||
                rustic_eval_expression(patterns, &out) != RUSTIC_OK || out != 7) {
            return 98;
        }
        written = snprintf(patterns + used, sizeof(patterns) - used, "|511..=511 => 6 }");
        if (written < 0 || (size_t)written >= sizeof(patterns) - used ||
                rustic_eval_expression(patterns, &out) != RUSTIC_ERR_STEP_LIMIT_EXCEEDED || out != 7) {
            return 99;
        }
    }
    out = 42;
    if (rustic_eval_expression("let _ = [7]; _[0]", &out) !=
            RUSTIC_ERR_UNDEFINED_IDENTIFIER || out != 42) {
        return 104;
    }
    if (rustic_eval_expression("let _ = 1 / 0; 7", &out) !=
            RUSTIC_ERR_DIVISION_BY_ZERO || out != 42) {
        return 105;
    }
    if (rustic_eval_expression("let n = 0; let _ = { n = n + 1; [n] }; n", &out) !=
            RUSTIC_OK || out != 1) {
        return 106;
    }
    out = 42;
    {
        char skipped[640];
        int written = snprintf(skipped, sizeof(skipped), "let x=3; while 1 { x=({ break; });%512s9; }; x", "");
        if (written < 0 || (size_t)written >= sizeof(skipped) ||
                rustic_eval_expression(skipped, &out) != RUSTIC_ERR_STEP_LIMIT_EXCEEDED || out != 42) {
            return 113;
        }
    }
    if (rustic_eval_expression("let x=3; while 1 { x=({ break; }); 9; }; x", &out) != RUSTIC_OK || out != 3) {
        return 114;
    }
    {
        char skipped[640];
        /* Four reached statements plus the 508-byte remainder "} else { ...0};"
         * use exactly 512 steps. Only the loop body's closing brace is free. */
        int written = snprintf(skipped, sizeof(skipped), "while 1 {7; if 1 {break;} else {%497s0};}", "");
        if (written < 0 || (size_t)written >= sizeof(skipped) ||
                rustic_eval_expression(skipped, &out) != RUSTIC_OK || out != 7) {
            fputs("skipped else must fit at exactly 512 steps\n", stderr);
            return 115;
        }
        written = snprintf(skipped, sizeof(skipped), "while 1 {7; if 1 {break;} else {%498s0};}", "");
        out = 42;
        if (written < 0 || (size_t)written >= sizeof(skipped) ||
                rustic_eval_expression(skipped, &out) != RUSTIC_ERR_STEP_LIMIT_EXCEEDED || out != 42) {
            fputs("skipped else must charge its keyword and preserve output on exhaustion\n", stderr);
            return 116;
        }
    }
    if (rustic_eval_expression("if 1 {7} else {1/0}", &out) != RUSTIC_OK || out != 7) {
        return 117;
    }
    {
        char skipped[640];
        /* Four reached statements, padding, the inner '}' and its ';'. */
        int written = snprintf(skipped, sizeof(skipped), "while 1 {7;{break;%506s};}", "");
        if (written < 0 || (size_t)written >= sizeof(skipped) ||
                rustic_eval_expression(skipped, &out) != RUSTIC_OK || out != 7) {
            fputs("nested break suffix must fit at exactly 512 steps\n", stderr);
            return 118;
        }
        written = snprintf(skipped, sizeof(skipped), "while 1 {7;{break;%507s};}", "");
        out = 42;
        if (written < 0 || (size_t)written >= sizeof(skipped) ||
                rustic_eval_expression(skipped, &out) != RUSTIC_ERR_STEP_LIMIT_EXCEEDED || out != 42) {
            fputs("nested closing brace must charge a step after break\n", stderr);
            return 119;
        }
    }
    {
        char skipped[640];
        /* Five reached statements, padding, the inner '}' and its ';'.
         * The next condition is false and the skipped body adds no steps. */
        int written = snprintf(skipped, sizeof(skipped),
                "let i=0;while !i{i=1;{continue;%505s};}", "");
        if (written < 0 || (size_t)written >= sizeof(skipped) ||
                rustic_eval_expression(skipped, &out) != RUSTIC_OK || out != 1) {
            fputs("nested continue suffix must fit at exactly 512 steps\n", stderr);
            return 120;
        }
        written = snprintf(skipped, sizeof(skipped),
                "let i=0;while !i{i=1;{continue;%506s};}", "");
        out = 42;
        if (written < 0 || (size_t)written >= sizeof(skipped) ||
                rustic_eval_expression(skipped, &out) != RUSTIC_ERR_STEP_LIMIT_EXCEEDED || out != 42) {
            fputs("nested closing brace must charge a step after continue\n", stderr);
            return 121;
        }
    }
    {
        char skipped[640];
        /* Three reached statements; the direct loop-body terminator is not charged. */
        int written = snprintf(skipped, sizeof(skipped), "while 1 {7;break;%509s}", "");
        if (written < 0 || (size_t)written >= sizeof(skipped) ||
                rustic_eval_expression(skipped, &out) != RUSTIC_OK || out != 7) {
            fputs("a direct break must not charge the loop-body terminator\n", stderr);
            return 122;
        }
    }
    if (rustic_eval_expression("6 * 7", &out) != RUSTIC_OK || out != 42) {
        return 123;
    }
    {
        char skipped[640];
        /* Five reached statements, the inner '}', and the suffix " ) );". */
        int written = snprintf(skipped, sizeof(skipped), "while 1 {7;(({5;break;}%501s ) );}", "");
        if (written < 0 || (size_t)written >= sizeof(skipped) ||
                rustic_eval_expression(skipped, &out) != RUSTIC_OK || out != 5) {
            fputs("grouped loop result must survive at exactly 512 steps\n", stderr);
            return 124;
        }
        written = snprintf(skipped, sizeof(skipped), "while 1 {7;(({5;break;}%502s ) );}", "");
        if (written < 0 || (size_t)written >= sizeof(skipped) ||
                rustic_eval_expression(skipped, &out) != RUSTIC_ERR_STEP_LIMIT_EXCEEDED || out != 5) {
            fputs("grouping delimiters and spaces must charge the suffix budget\n", stderr);
            return 125;
        }
    }
    if (rustic_eval_expression("6 * 7", &out) != RUSTIC_OK || out != 42) {
        return 126;
    }
    {
        char skipped[640];
        /* Seven reached steps, the inner '}', and the suffix " ) );". */
        const char *grouped = "sum({while 1{7;(({let a=[5];a;break;}%*s ) );}})";
        int written = snprintf(skipped, sizeof(skipped), grouped, 499, "");
        if (written < 0 || (size_t)written >= sizeof(skipped) ||
                rustic_eval_expression(skipped, &out) != RUSTIC_OK || out != 5) {
            fputs("grouped array loop result must survive at exactly 512 steps\n", stderr);
            return 127;
        }
        written = snprintf(skipped, sizeof(skipped), grouped, 500, "");
        if (written < 0 || (size_t)written >= sizeof(skipped) ||
                rustic_eval_expression(skipped, &out) != RUSTIC_ERR_STEP_LIMIT_EXCEEDED || out != 5) {
            fputs("grouped array loop result must charge the full suffix\n", stderr);
            return 128;
        }
    }
    if (rustic_eval_expression("let g={while 1{{fn f(){5};f;break;};}}; fn h(){9}; g()", &out) !=
            RUSTIC_ERR_UNDEFINED_IDENTIFIER || out != 5) {
        fputs("forwarding a function must not revive an expired handle or write output\n", stderr);
        return 129;
    }
    if (rustic_eval_expression("6 * 7", &out) != RUSTIC_OK || out != 42) {
        return 130;
    }
    out = 20;
    if (rustic_eval_expression("if 0 { 1 + * } else { 7 }", &out) !=
            RUSTIC_ERR_EXPECTED_INTEGER || out != 20) {
        return 131;
    }
    if (rustic_eval_expression("while 0 { let x = ; }; 9", &out) !=
            RUSTIC_ERR_EXPECTED_INTEGER || out != 20) {
        return 132;
    }
    if (rustic_eval_expression("2 + 3", &out) != RUSTIC_OK || out != 5) {
        return 133;
    }
    {
        char cumulative[32768];
        char exhausted[8192];
        int i;
        cumulative[0] = '\0';
        for (i = 0; i < 20; ++i) {
            if (!append_text(cumulative, sizeof(cumulative), "while 0 { ") ||
                    !append_repeated(cumulative, sizeof(cumulative), "1; ", 400) ||
                    !append_text(cumulative, sizeof(cumulative), "}; ")) {
                return 134;
            }
        }
        if (!append_text(cumulative, sizeof(cumulative), "9")) {
            return 134;
        }
        out = 5;
        if (rustic_eval_expression(cumulative, &out) != RUSTIC_ERR_STEP_LIMIT_EXCEEDED || out != 5) {
            fputs("cumulative false while bodies must share the step budget\n", stderr);
            return 134;
        }
        exhausted[0] = '\0';
        if (!append_repeated(exhausted, sizeof(exhausted), "1; ", 511) ||
                !append_text(exhausted, sizeof(exhausted), "while 0 { ") ||
                !append_repeated(exhausted, sizeof(exhausted), "1; ", 1000) ||
                !append_text(exhausted, sizeof(exhausted), "}")) {
            return 135;
        }
        out = 5;
        if (rustic_eval_expression(exhausted, &out) != RUSTIC_ERR_STEP_LIMIT_EXCEEDED || out != 5) {
            fputs("false while bodies must reject traversal after budget exhaustion\n", stderr);
            return 135;
        }
    }
    puts("C API success, overflow, output preservation and NULL diagnostics: ok");
    return 0;
}
