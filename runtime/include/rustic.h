#ifndef RUSTIC_H
#define RUSTIC_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum RusticStatus {
    RUSTIC_OK = 0,
    RUSTIC_ERR_EXPECTED_INTEGER = 1,
    RUSTIC_ERR_EXPECTED_OPERATOR = 2,
    RUSTIC_ERR_TRAILING_INPUT = 3,
    RUSTIC_ERR_EXPECTED_IDENTIFIER = 4,
    RUSTIC_ERR_EXPECTED_EQUALS = 5,
    RUSTIC_ERR_EXPECTED_SEMICOLON = 6,
    RUSTIC_ERR_UNDEFINED_IDENTIFIER = 7,
    RUSTIC_ERR_TOO_MANY_BINDINGS = 8,
    RUSTIC_ERR_EXPECTED_CLOSING_PAREN = 9,
    RUSTIC_ERR_EXPECTED_CLOSING_BRACE = 10,
    RUSTIC_ERR_WRONG_ARGUMENT_COUNT = 11,
    RUSTIC_ERR_STEP_LIMIT_EXCEEDED = 12,
    RUSTIC_ERR_DIVISION_BY_ZERO = 13,
    RUSTIC_ERR_LOOP_CONTROL_OUTSIDE_LOOP = 14,
    RUSTIC_ERR_NO_MATCHING_MATCH_ARM = 15,
    RUSTIC_ERR_EXPECTED_CLOSING_BRACKET = 16,
    RUSTIC_ERR_ARRAY_INDEX_OUT_OF_BOUNDS = 17,
    RUSTIC_ERR_EXPECTED_ARRAY = 18,
    RUSTIC_ERR_EMPTY_ARRAY = 19,
    RUSTIC_ERR_ARRAY_LENGTH_MISMATCH = 20,
    RUSTIC_ERR_INTEGER_OVERFLOW = 21,
    RUSTIC_ERR_IDENTIFIER_TOO_LONG = 22,
    RUSTIC_ERR_DUPLICATE_PARAMETER = 23,
    RUSTIC_ERR_DUPLICATE_MATCH_DEFAULT = 24,
    RUSTIC_ERR_DUPLICATE_MATCH_PATTERN = 25,
    RUSTIC_ERR_DUPLICATE_FUNCTION = 26,
    RUSTIC_ERR_EXPECTED_FUNCTION = 27,
    RUSTIC_ERR_INVALID_ARGUMENT = 28,
    RUSTIC_ERR_EMPTY_RANGE_PATTERN = 29, /* Inclusive range lower bound exceeds upper bound. */
} RusticStatus;

/* Nonnegative left shift (<<) checks the count and result against host long's
 * value bits before shifting; negative operands, sign-bit counts and results
 * outside LONG_MAX report INTEGER_OVERFLOW without signed-shift UB.
 * Evaluated expression +, binary -, and * report INTEGER_OVERFLOW when the
 * result is outside host long; / and % report it for LONG_MIN with divisor -1.
 * sum(array), prefix_sum(array), window_sum(array, n),
 * moving_average_sum(array, n), and chunk_sum(array, n) check each
 * intermediate addition. adjacent_diff(array) checks each subtraction.
 * variance_sum(array) checks mean accumulation, each difference and square,
 * and the sum of squares. median(array) checks the addition of the two
 * middle elements before dividing an even-length median. top_sum(array, n)
 * checks each selected addition after sorting descending, including a
 * prefix that would overflow before later selected values could cancel it.
 * weighted_score(array, fn) checks each integer callback result before
 * adding it to the running score, including a prefix that would overflow
 * before later callback results could cancel it. histogram_pairs_score(values,
 * counts) checks each pair multiplication and each left-to-right sum before
 * signed overflow, even when a later pair could cancel the excess.
 * histogram_distance_score(values, counts, expected) and
 * histogram_within_distance(values, counts, expected, limit) check each
 * count-minus-expected-frequency subtraction, LONG_MIN absolute distance,
 * left-to-right score addition, and increment for an unlisted expected
 * element before host-long overflow. Both report INTEGER_OVERFLOW for an
 * overflowing prefix, even if the distance limit would otherwise accept it.
 * outlier_score(array, min, max) checks each distance subtraction and
 * left-to-right nonnegative score addition before host-long overflow.
 * Other array/statistics arithmetic remains unchecked for overflow.
 * true and false are integer-valued expression literals (1 and 0), accepted
 * as exact match pattern atoms and in alternatives/ranges. They are not
 * declaration names. They do not add a C API value type.
 * Identifiers longer than 63 characters report IDENTIFIER_TOO_LONG rather
 * than aliasing their first 63 characters, including skipped expressions.
 * Repeated names in one function parameter list report DUPLICATE_PARAMETER;
 * different functions and outer bindings may reuse a name.
 * Repeated function declarations in one scope report DUPLICATE_FUNCTION;
 * a nested scope may shadow an outer function without replacing it.
 * Name lookup prefers the nearest active scope; bindings win same-scope ties
 * with functions. A name resolving to a function is not an assignment target.
 * Calling a bound integer or array reports EXPECTED_FUNCTION; unknown names
 * and expired function handles still report UNDEFINED_IDENTIFIER.
 * Function-value == and != compare stable declaration identity. Expired
 * handles report UNDEFINED_IDENTIFIER; other right types report
 * EXPECTED_FUNCTION when the left operand is a live function.
 * A second wildcard arm in a visited match reports DUPLICATE_MATCH_DEFAULT.
 * Repeated numeric arms in a visited match report DUPLICATE_MATCH_PATTERN;
 * signed zero and zero denote the same pattern. Skipped matches validate
 * pattern spelling but do not perform duplicate or range-semantic checks.
 * Evaluated and skipped expression-factor nesting is capped at 64 active
 * factors; exceeding it reports STEP_LIMIT_EXCEEDED (also used for the
 * independent 512-step execution budget).
 * Scanning the unreachable remainder of a loop body after break/continue
 * charges one budget step per source byte, including nested closing braces,
 * selected match/if paths and whitespace, up to but not including the
 * active loop body's closing brace. The string entry point requires a
 * NUL-terminated source. Both entry points report STEP_LIMIT_EXCEEDED for
 * source lengths above 65,536 bytes.
 * A NULL source or output pointer reports INVALID_ARGUMENT before parsing.
 * rotate(array, n) and rotate_right(array, n) accept signed counts; negative
 * counts rotate in the opposite direction using remainder normalization,
 * including when the count is LONG_MIN. Empty arrays remain empty.
 * On any error, a non-NULL *out_value is left unchanged. */
RusticStatus rustic_eval_expression(const char *source, long *out_value);

/* For a length within the limit, source must point to source_length readable
 * bytes (not including any terminator). Bytes outside the span are ignored.
 * A NUL inside the span reports INVALID_ARGUMENT, even in unevaluated text;
 * an empty span with valid pointers reports EXPECTED_INTEGER.
 * Uses a temporary stack copy of source_length + 1 bytes during evaluation. */
RusticStatus rustic_eval_expression_n(const char *source, size_t source_length, long *out_value);
const char *rustic_status_message(RusticStatus status);

#ifdef __cplusplus
}
#endif

#endif
