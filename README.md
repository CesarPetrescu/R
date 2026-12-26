# R

[![C99 runtime](https://img.shields.io/badge/runtime-C99-00599C?logo=c)](runtime/rustic.c) [![Language: Rust-like subset](https://img.shields.io/badge/language-Rust--like%20subset-DEA584?logo=rust)](docs/ROADMAP.md) [![Docker](https://img.shields.io/badge/Docker-runnable-2496ED?logo=docker)](#run-with-docker) [![License: AGPL-3.0-or-later](https://img.shields.io/badge/license-AGPL--3.0--or--later-blue)](LICENSE)

**A C-hosted Rust-like interpreter, built and tested through an automated development loop.** R is for people exploring language implementation in C and for contributors who want to improve a small interpreted subset. It does **not** compile or run general Rust. This automation showcase is about advancing interpreted Rust inside C; the development loop is not a substitute for the interpreter.

## Try the interpreter

From the repository root, with a C99 compiler (`cc`) installed:

```bash
cc -std=c99 -Wall -Wextra -Werror -Iruntime/include runtime/rustic.c tests/fixtures/rustic_expression_driver.c -o /tmp/rustic-expression-demo
/tmp/rustic-expression-demo 'let x = 2 + 3; x * 4'
/tmp/rustic-expression-demo 'fn add(a, b) { a + b }; add(2, 3)'
/tmp/rustic-expression-demo 'let offset = -2; let xs = [4, -5, 7]; xs[1] * offset'
/tmp/rustic-expression-demo 'let n = -2; match n { -2 => 8, _ => 0 }'
/tmp/rustic-expression-demo 'let mode=0o755; (mode & 0o700) == 0o700'
/tmp/rustic-expression-demo 'let low = -9223372036854775808; low / 2' # on 64-bit-long hosts
```

The first command prints `let x = 2 + 3; x * 4 => 20`; the second exercises a named function; the third prints `10` and demonstrates unary minus in bindings and array elements; the fourth matches a negative integer arm and prints `8`; the fifth prints `1` for a POSIX-style permission mask; the sixth demonstrates direct host `LONG_MIN` parsing and division on a 64-bit-long host. This is a **test host fixture**, not an installed interpreter CLI. It accepts one quoted source argument and prints a status diagnostic to stderr with exit code 2 for an invalid program. See [the driver](tests/fixtures/rustic_expression_driver.c), [the accepted language/API contract](docs/rustic-language-contract.md) and [the C API](runtime/include/rustic.h) to embed it elsewhere: `rustic_eval_expression(const char *source, long *out_value)` returns a `RusticStatus`, and `rustic_status_message(status)` describes failures. The C API returns an integer result, not a general serialized object.

## Run with Docker

From the repository root, with Docker installed, build the test image and run the same C-host fixture **inside** it (no host C compiler needed):

```sh
docker build -t rustic-local .
docker run --rm --network none rustic-local sh -c 'cc -std=c99 -Wall -Wextra -Werror -Iruntime/include runtime/rustic.c tests/fixtures/rustic_expression_driver.c -o /tmp/rustic-demo && /tmp/rustic-demo "let x = 2 + 3; x * 4"'
# let x = 2 + 3; x * 4 => 20
```

The image is a development/test environment, not a packaged interpreter CLI. Change the quoted expression to try another supported input; the driver and source are already inside the image, so no host volume is needed. For the full container verification use `docker compose run --build --rm test` as shown below.

## What works today

An invalid digit in a binary or octal literal reports `expected integer` rather than a missing separator: `let mode=0o78; mode & 0o700` rejects `0o78`, and `1 || 0b10_2` rejects the spelling without evaluating the right operand. This also covers skipped `match` patterns, alternatives and ranges. Valid masks and genuine missing separators such as `0b1 2` are unchanged. See the [radix digit contract](tests/fixtures/rustic_radix_digit_contract.txt).

`fold(array, initial, fn)` snapshots its input before invoking the two-parameter reducer. With 63 bound arrays, `fn step(acc,x){acc+x+len([x])}; fold([4,8],0,step)` returns `14` within the existing 64-slot limit. Fold shares `zip_with`'s recheck-safe slot bookkeeping: an earlier dead temporary can be reused in a first `while` condition, while an array-valued body result remains protected on a false recheck. Its strict-C99 [C API fixture](tests/fixtures/rustic_fold_input_lifetime_driver.c) covers capacity boundaries, nested conditions, diagnostics, unchanged output on errors, and recovery.

Repeated `let` declarations can reuse slots held only by an array they shadow in the same scope. In `let xs=[1]; let xs=[xs[0]+1]; xs[0]`, the initializer still reads the old value before the new binding replaces it. The [C API regression](tests/fixtures/rustic_let_shadow_array_driver.c) repeats this past the 64-slot limit and checks that aliases and outer bindings still keep their arrays live. The initializer itself still needs room for any arrays it creates.

An executed `break;` or `continue;` inside a loop-body expression abandons the unfinished expression and skips the rest of that iteration. For example, `let x=3; while 1 { x={ break; }; x=9; }; x` returns `3`: neither assignment completes. A standalone block or selected `if`/`match` branch can pass on its last completed value. `while 1 { 7; { 0; break; }; }` returns `0`, but `while 1 { 7; 3 + { 0; break; }; }` returns `7` because the addition never finishes. This also works for arrays (`let a=[5]; sum({while 1{{a;break;};}})` returns `5`) and function references whose declarations are still in scope. See the [loop-control expression contract](tests/fixtures/rustic_loop_control_expression_contract.txt).

`range(n)` can reuse a temporary array consumed while computing `n`. With 63 bound arrays, `sum(range(len([7, 8, 9])))` still returns `3`: the temporary and the result do not need to be live at the same time. An actually full store still reports `too many bindings`, without changing the C API output. The [executable C API fixture](tests/fixtures/rustic_range_length_slot_driver.c) also checks nested calls and array literals.

`zip_with(left, right, fn)` snapshots both integer arrays before invoking the two-argument callback and pairs elements up to the shorter length. An unbound input can free its slot before the callback runs, so `fn pair(x,y){x+y+len([x])}` can allocate even when its inputs filled the last slot. A first `while` condition can also reuse a slot consumed by an earlier operand such as `len([4])`; during a recheck with an array-valued prior result, the helper still keeps slots that predate the condition. Exhausting the available slots reports `too many bindings` and leaves the C API output unchanged. See the [C API regression fixture](tests/fixtures/rustic_zip_with_input_lifetime_driver.c).

`push(array, value)` and `set(array, index, value)` can reuse the storage of an unreferenced input created during the call's argument evaluation. For example, `sum(push([], 7))` returns `7` even with 63 other live arrays. Older inputs are kept through the rebuild: one may still be the previous `while` body result even if a later argument replaces its binding. Neither helper mutates its input or aliases. The [direct C API fixture](tests/fixtures/rustic_array_rebuild_slots_driver.c) demonstrates both slot boundaries and unchanged output on failure.

`map`, `filter` and their indexed variants can reuse the slot of an unreferenced array created while evaluating their arguments. `fn inc(x){x+len([x])}; sum(map([4,8],inc))` returns `14` even with 63 other live arrays. The transforms keep older inputs during their own compaction: a later argument can clear a binding while its former array is still the result of a `while` body. Bound arrays and enclosing call arguments stay live; the 64-slot limit still applies. See the [strict-C99 boundary fixture](tests/fixtures/rustic_transform_array_slots_driver.c).

Comma-separated array literals reuse slots for temporary arrays once each element's integer is known. `sum([len([7]), len([8])])` returns `2` with 62 other arrays live: the outer literal keeps one of the last two slots, and the two inner literals share the other. Live arrays still count toward the 64-slot limit. The [direct C API fixture](tests/fixtures/rustic_array_list_slot_driver.c) also checks an allocating index, real exhaustion, and unchanged output on error.

`any(array, value)` and `all(array, value)` return boolean integers and reclaim unreferenced arrays created while evaluating their own arguments. With 63 other live arrays, `any([7], 7) + all([8], 8) + a62[0]` returns `64` in either evaluation order. Bindings, enclosing arguments, in-progress literals, and older loop results remain live. The [strict-C99 direct C API fixture](tests/fixtures/rustic_any_all_temporary_slot_driver.c) also checks saved arrays, full storage, diagnostics, skipped expressions, and unchanged output on failure.

`frequency_score(array, value)` returns an integer score and reclaims only unreferenced arrays created while evaluating its own arguments. With 63 other live arrays, composed score queries can reuse the last free slot without dropping older loop results. The [strict-C99 direct C API fixture](tests/fixtures/rustic_frequency_score_slot_driver.c) covers both evaluation orders, saved arrays, false loop rechecks, genuine exhaustion, diagnostics, unchanged output, and next-call recovery.

`chunk_count(array, n)` returns a scalar chunk count and reclaims unreferenced arrays created while evaluating its own arguments. With 63 other live arrays, `chunk_count([7], 1) + chunk_count([8], 1) + a62[0]` returns `64` in either evaluation order. Bindings, enclosing arguments, in-progress literals, and older loop results remain live. The [strict-C99 direct C API fixture](tests/fixtures/rustic_chunk_count_temporary_slot_driver.c) also checks saved arrays, false loop rechecks, full storage, diagnostics, skipped expressions, unchanged output on failure, and fresh-call recovery.

`chunk_sum(array, n)` returns chunk sums and reclaims unreferenced arrays created while evaluating its own arguments before allocating the result. With 63 other live arrays, `chunk_sum([7], 1)[0] + a62[0]` returns `69`; when the input is already bound, `len([7]) + chunk_sum(a62, 1)[0]` still returns `63` by retaining fallback cleanup for older dead temporaries. The [strict-C99 direct C API fixture](tests/fixtures/rustic_chunk_sum_temporary_slot_driver.c) covers call-created and bound inputs, saved arrays, false loop rechecks, full storage, diagnostics, skipped expressions, unchanged output on failure, and fresh-call recovery.

After a checked `sum(array)` result, unreferenced arrays allocated during argument evaluation can be reclaimed. With 63 live arrays, `sum([7])+sum([8])` needs only one additional slot; live bindings, enclosing arguments and older loop results stay protected. See the [strict-C99 C API cases](tests/fixtures/rustic_sum_temporary_slot_driver.c).

Use lowercase `true` and `false` in conditions, such as `if true && !false { 42 } else { 0 }`. They behave like the integers `1` and `0`, so they also work in function arguments and integer arrays; `&&` and `||` still short-circuit. Exact `true` and `false` are reserved as literals, not names or `match` patterns; longer identifiers such as `true2` and `false_flag` remain ordinary names. See the [C-host examples](tests/fixtures/rustic_boolean_literal_contract.txt) and [language contract](docs/rustic-language-contract.md#accepted-forms).

Nested calls with integer or function arguments no longer consume the temporary array-reference budget for those arguments. Arrays passed earlier in a call stay live if a later argument compacts storage. The eight-argument, expression-depth, and array limits still apply. See the [C API regression](tests/fixtures/rustic_argument_array_roots_driver.c).

Use `let _ = expr;` to evaluate an initializer for its side effects without binding its result. For example, `let n = 0; let _ = { n = n + 1; [n] }; n` returns `1`. A discarded temporary array does not occupy a slot after the statement, and `_saved` is still an ordinary name. If an existing program reads the result of `let _ = ...;` through `_`, give that binding an explicit name instead. See the [executable discard contract](tests/fixtures/rustic_let_discard_contract.txt).

Array results from blocks and named functions survive trailing semicolons and declarations: `sum({ [4, 5]; let marker = push([0], 1); })` returns `9`. Later declarations still run, but they do not replace the last value. A following `while` can reuse the slot of a superseded statement result. While rechecking a loop condition, the previous body's array result stays live even through compaction by a nested loop. A false recheck returns that result; a true recheck lets the next body reuse the slot if no other reference needs it. The C API still returns only `long`; use `sum(...)`, `len(...)` or indexing to observe the array. See the [executable contract](tests/fixtures/rustic_array_statement_result_contract.txt).

Directly indexed array literals can reuse a temporary slot after the element is read. With 63 arrays already live, `[1][0] + [2][0]` returns `3` using the one free slot. Index evaluation still keeps its base live, and an index that needs another array can still hit the 64-slot limit. See the [strict-C99 C API cases](tests/fixtures/rustic_index_slot_reuse_driver.c).

`rotate(array, n)` and `rotate_right(array, n)` accept signed counts. Negative counts rotate in the opposite direction, and remainder-based normalization also handles host `LONG_MIN` without negating it. For example, `rotate([1, 2, 3, 4], -1)[0]` returns `4`, while `rotate_right([1, 2, 3, 4], -1)[0]` returns `2`; empty arrays remain empty. See the [reshape showcase](tests/fixtures/rustic_array_reshape_showcase.txt) and [strict-C99 C API driver](tests/fixtures/rustic_signed_rotation_driver.c).

One `match` arm can handle several integer codes: `match 3 { 2 | 3 => 9, _ => 0 }` returns `9`. Closed inclusive ranges are also accepted: `match 3 { 1..=4 => 9, _ => 0 }` returns `9`, including negative and host-`long` boundary endpoints. Reversed bounds report `empty range pattern`, and overlapping literal/range or range/range patterns report `duplicate match pattern`; matching uses interval checks rather than iterating the range. Each alternative in an evaluated match is checked for syntax, host-`long` bounds, overlap and step budget, even after an earlier arm matches. `_` is still a stand-alone default; open-ended ranges, guards and arbitrary pattern expressions are not supported. See the [alternatives host cases](tests/fixtures/rustic_match_alternatives_contract.txt) and [range contract](tests/fixtures/rustic_match_range_contract.txt).

Adjacent signed literals such as `-0xA` use one expression-factor frame whether evaluated or short-circuited. At the 64-frame boundary, `1 ||` followed by `-0xA` inside 63 pairs of parentheses returns `1`; `- 0xA` still needs a separate unary frame. Skipped literals check spelling without checking magnitude. The [strict-C99 boundary fixture](tests/fixtures/rustic_signed_literal_depth_driver.c) tests all four bases, malformed input and unchanged C API output on failure.

For source arriving as a buffer slice, call `rustic_eval_expression_n(source, length, &result)` with the byte count, excluding any terminator. For example, `rustic_eval_expression_n("42*", 2, &result)` succeeds with `42` and ignores the `*`. The span must contain no NUL bytes. Both C entry points keep the 65,536-byte limit and leave the result unchanged on failure. See the [embedding contract](docs/rustic-language-contract.md#embedding-and-failures) and [C host example](tests/fixtures/rustic_source_span_driver.c).

Function values can be compared by identity with `==`/`!=`: `fn f(){1}; let alias=f; f == alias` returns `1`, while different declarations compare unequal even when their bodies match. Expired function handles report `undefined identifier`; mixed types report the left operand's expected type, and a failed C API call preserves output. Ordering on functions and comparing built-ins as values are excluded. See the [18-row host contract](tests/fixtures/rustic_function_equality_contract.txt) and [direct C API driver](tests/fixtures/rustic_function_equality_driver.c).

Integer arrays support ordered, structural `==`/`!=`: `let xs=[1,2]; xs == push([1],2)` returns `1`. A snapshot of the left side survives right-side allocation or binding mutation. A comparison can reuse the last array slot for both temporary operands, so `[1] == [1] && [2] != [3]` works with 63 arrays still bound; 64 live arrays still leave no room for another allocation. Integer equality, short-circuit syntax checking and integer-only ordering are unchanged. Mixed array/scalar comparisons report `expected array` or `expected integer` according to the left operand, and failed C API calls retain their output value. See the [18-row host contract](tests/fixtures/rustic_array_equality_contract.txt) and [direct C API fixture](tests/fixtures/rustic_array_equality_driver.c). Array values still cannot be returned directly by the public `long`-only API.

The nearest active scope determines what a name refers to. `let f=0; { fn f(){2}; f() }` returns `2` because the inner function hides the outer binding. This also applies when reading a name as a callback or using it as an assignment target: assignment cannot reach past the inner function to mutate `f`. At the same lexical scope, a `let` binding or parameter still wins over a named function. See the [scope contract](tests/fixtures/rustic_nearest_scope_contract.txt). Function bodies now resolve free names in their declaration scopes rather than capturing caller locals: `let x=3; fn f(){x}; {let x=7; f()}` returns `3` for named and callback calls, while parameters still shadow captured bindings. Nested calls reject caller locals from other invocations. Assignment updates the captured binding, and arrays and recursion retain their existing behavior. Escaping a function or binding beyond its lexical scope remains expired; see the [18-row capture contract](tests/fixtures/rustic_lexical_capture_contract.txt) and [direct C API driver](tests/fixtures/rustic_lexical_capture_driver.c).

User-declared names take priority over built-ins at call sites: `fn sum(x) { x + 1 }; sum(2)` returns `3`, while a bound non-function `let sum = 7; sum(2)` reports `expected function`. After an inner declaration leaves scope, the built-in `sum([1, 2])` works again if no other declaration shadows it. Call arguments retain their error precedence; short-circuited calls do not execute. See the [executable host contract](tests/fixtures/rustic_builtin_shadow_contract.txt) and [direct C API check](tests/fixtures/rustic_builtin_shadow_driver.c) for diagnostics and output-preservation behavior. Built-ins are not first-class function values.
`<<` constructs permission flags from bit positions: `let read=1 << 0; let write=1 << 2; (read | write) & write` returns `4`. It binds between addition and bitwise AND, accepts only nonnegative host-`long` operands and a count below the sign bit, and checks the result against `LONG_MAX` before shifting. Out-of-range operands or counts return `integer overflow` without modifying C API output; skipped logical operands parse the same shift syntax without evaluating it. See the [21-row host contract](tests/fixtures/rustic_left_shift_contract.txt) and [portable strict-C99 direct API driver](tests/fixtures/rustic_left_shift_driver.c). Right shift and unary bitwise NOT are not implemented.

Integer bitwise `^` toggles flag masks: `let permissions = 0b0111; permissions ^ 0b0010` returns `5`. It evaluates both host-`long` integer operands, binds below `&` and above `|` and comparisons, and is distinct from short-circuit boolean `&&`/`||`. A skipped logical operand still checks `^` grammar without executing it. Missing or non-integer operands return `expected integer` and leave the C API output unchanged. See the [20-row executable contract](tests/fixtures/rustic_bitwise_xor_contract.txt) and [direct strict-C99 C API fixture](tests/fixtures/rustic_bitwise_xor_driver.c). Right shift and unary bitwise NOT remain unsupported; negative values follow host signed-`long` representation.

Integer bitwise `|` combines binary permission flags: `let read = 0b0001; let write = 0b0010; let permissions = read | write; permissions & write` returns `2`. It evaluates both host-`long` integer operands and binds after additive arithmetic and `&`, before comparisons; unlike boolean `||`, it does not short-circuit. Skipped logical operands check its grammar but do not evaluate effects. Missing/non-integer operands return `expected integer` without modifying the C API output. See the [18-row host contract](tests/fixtures/rustic_bitwise_or_contract.txt) and [strict-C99 C API fixture](tests/fixtures/rustic_bitwise_or_driver.c). Right shift and unary bitwise NOT remain unsupported; negative values use host signed-`long` representation.

Integer bitwise `&` now composes with readable binary flag masks: `let flags = 0b1010; flags & 0b1100` returns `8`. It binds tighter than comparisons and looser than `+`/`-`; unlike `&&`, it evaluates both integer operands. `&&`/`||` still short-circuit and grammar-check skipped `&` expressions without evaluating them. Missing/non-integer operands return `expected integer`, and failed C API calls preserve the output. See the [17-row host contract](tests/fixtures/rustic_bitwise_and_contract.txt) and [strict-C99 C API fixture](tests/fixtures/rustic_bitwise_and_driver.c). Right shift and unary bitwise NOT remain unsupported; negative operands use the host C `long` representation.

Binary `0b` literals make small flag masks readable: `let flags = 0b1010; flags + 0b0011` returns `13`, while `match -0b10 { -0b10 => 9, _ => 0 }` returns `9`. The prefix must be lowercase and followed by `0` or `1`; single underscores may separate digits. Evaluated values outside host `long` return `integer overflow`, but short-circuited expression operands only check spelling. Octal `0o` has a separate permission-mask contract below. See the [17-row host contract](tests/fixtures/rustic_binary_literal_contract.txt) and [portable direct C API driver](tests/fixtures/rustic_binary_literal_driver.c).
Octal permission-mode literals use lowercase `0o` and digits 0–7: `let mode=0o755; (mode & 0o700) == 0o700` returns `1`. They work in signed expressions, arrays, functions and evaluated `match` patterns; single between-digit underscores are allowed (`0o7_55`). Malformed prefixes return `expected integer`, host-`long` overflow returns `integer overflow` without changing C API output, and short-circuited operands only check spelling. See the [19-row host contract](tests/fixtures/rustic_octal_literal_contract.txt) and [portable direct C API driver](tests/fixtures/rustic_octal_literal_driver.c). Uppercase `0O` remains unsupported.

Hexadecimal integer literals are accepted in ordinary expressions and evaluated `match` patterns: `let flags = 0x10; flags + 2` returns `18`, while `match -0xA { -0xA => 9, _ => 0 }` returns `9`. Use lowercase `0x` and at least one hexadecimal digit; A–F may be uppercase or lowercase, with single underscores between digits (`0xF_F`). Signed literals reach host `LONG_MIN` without an intermediate positive overflow. Out-of-range evaluated tokens return `integer overflow`; skipped logical operands check spelling without evaluating magnitude. See the [16-row host contract](tests/fixtures/rustic_hex_literal_contract.txt) and [portable C API driver](tests/fixtures/rustic_hex_literal_driver.c).
Decimal literals and evaluated `match` patterns now accept underscores between decimal digits, e.g. `let n = 1_000; n + 2` returns `1002`, and `match -1_2 { -1_2 => 7, _ => 0 }` returns `7`. Leading, trailing or doubled underscores are not part of the literal. Host-`long` overflow still returns `integer overflow`, while short-circuited operands do not range-check skipped digits. The [language/API contract](docs/rustic-language-contract.md#embedding-and-failures), [host cases](tests/fixtures/rustic_decimal_separators_contract.txt) and [direct C API test](tests/fixtures/rustic_decimal_separators_driver.c) specify boundaries and error preservation.

The C API rejects NULL source/output pointers with `RUSTIC_ERR_INVALID_ARGUMENT` / `invalid argument`, instead of a misleading source-syntax error. Non-NULL outputs stay unchanged on failure and a subsequent valid call works; the [strict-C99 API driver](tests/fixtures/rustic_api_contract_driver.c) checks all three NULL argument combinations.

A top-level source consisting only of `let`/`fn` declarations (for example, `let x = 3;`) now reports `expected integer` rather than fabricating a result of `0`: the C API returns `RUSTIC_ERR_EXPECTED_INTEGER` and leaves its output unchanged. End with an integer-valued statement such as `let x = 3; x`; previous expression results remain available when a later declaration follows. Inner statement-only blocks retain their existing semantics. See the [executable host contract](tests/fixtures/rustic_top_level_result_contract.txt) and [direct C API check](tests/fixtures/rustic_top_level_result_driver.c).

Calling a binding that holds an integer or array now reports `RUSTIC_ERR_EXPECTED_FUNCTION` / `expected function` instead of claiming its identifier is undefined: `let x = 3; x()` fails, while `fn f(){7}; let g=f; g()` returns `7`. Call arguments are parsed first, so an invalid argument retains its own diagnostic; unknown names and expired function handles retain `undefined identifier`. The [13-row host contract](tests/fixtures/rustic_callable_binding_contract.txt) and direct C API test cover shadowing, skipped calls and output preservation.

Indexing a non-array value now reports `expected array` instead of misleading `array index out of bounds` (`4[0]` fails; `[4][0]` returns `4`). The index expression still runs first, genuine array bounds retain their error, and a failed C API call preserves its output pointer. See the [13-row host contract](tests/fixtures/rustic_index_base_type_contract.txt).

The C entry points accept at most 65,536 source bytes before parsing; an oversized input, including whitespace-only input, returns `RUSTIC_ERR_STEP_LIMIT_EXCEEDED` and leaves the output unchanged. A length-delimited span also rejects any NUL byte within the supplied bytes. This source-size ceiling complements the 512-step evaluation budget, but is not a security sandbox. An exactly-at-limit source still works; see the [strict-C99 C API fixture](tests/fixtures/rustic_source_size_driver.c).
Bound array elements can be assigned directly: `let xs = [2, 3]; xs[0] = 7; xs[0]` yields `7`. The assignment copies the array into the binding, preserving other aliases; its index and value must be integers and the index must be in bounds. At the 64-array limit, the update can reclaim the array being replaced if no other binding or active expression still needs it. Otherwise, if every slot remains live, the update reports `too many bindings`. This is one-level assignment to a named array binding, not arbitrary nested lvalues. See the [23-row host contract](tests/fixtures/rustic_array_element_assignment_contract.txt) and [direct C API slot-limit fixture](tests/fixtures/rustic_indexed_assignment_slots_driver.c); failures leave the C API output unchanged.
Repeated `fn` declarations in the same scope now return `RUSTIC_ERR_DUPLICATE_FUNCTION` / `duplicate function` instead of silently replacing a named function. Nested blocks and function bodies may shadow an outer function without changing it after scope exit; unselected control-flow bodies check declaration syntax but do not perform duplicate-declaration semantic checks; deferred function bodies remain brace-scanned. The [11-row host contract](tests/fixtures/rustic_duplicate_function_contract.txt) and [C API check](tests/fixtures/rustic_api_contract_driver.c) cover both outcomes and unchanged output on error.
An evaluated `match` rejects repeated numeric arm patterns (`match 0 { 0 => 1, 0 => 2 }`) with `RUSTIC_ERR_DUPLICATE_MATCH_PATTERN` / `duplicate match pattern`, including patterns after an earlier arm matched and `-0` versus `0`. Nested matches track their own arms; short-circuited whole matches consume arm grammar without duplicate/range semantic checks. The [host cases](tests/fixtures/rustic_duplicate_match_literal_contract.txt) and [C API check](tests/fixtures/rustic_api_contract_driver.c) cover failures without changing the output pointer.
Evaluated `match` expressions reject a second `_` wildcard arm with `duplicate match default`, including after another arm matched; single-default and default-free matches retain first-match behavior, while unselected arm expressions are not evaluated. The [host contract](tests/fixtures/rustic_match_default_contract.txt) and [C API fixture](tests/fixtures/rustic_api_contract_driver.c) check diagnostics and unchanged output on error. Entire matches skipped by short-circuiting consume grammar-only arm syntax without duplicate-default checks.
Index expressions can now call array-allocating helpers without losing an unbound temporary base: `[9][len(push([0], 1))-2]` evaluates to `9`, rather than an incorrect out-of-bounds error. Index bounds/type failures still return diagnostics without changing the C API output; the [executable index-lifetime contract](tests/fixtures/rustic_index_base_lifetime_contract.txt) covers composition, failures and cleanup.

Function calls now accept one optional trailing comma after a nonempty argument list: `fn add(a, b) { a + b }; add(2, 3,)` evaluates to `5`, and `sum([1, 2,],)` evaluates to `3`. The grammar-only short-circuit path accepts the same syntax without evaluating the call. Empty calls remain valid, doubled or leading commas return `expected integer`, and excess arguments still return `wrong argument count`. Function *parameter declarations* do not accept trailing commas. See the [call contract](tests/fixtures/rustic_call_trailing_comma_contract.txt) and direct C API output-preservation test.

Array literals accept a single optional trailing comma after the final element: `sum([1, 2,])` evaluates to `3`. The same grammar is recognized in short-circuited operands (`0 && [1, 2,]` evaluates to `0` without evaluating the array). Empty `[]`, the 16-element cap and `expected integer` for doubled commas remain unchanged; this does not enable trailing commas in function declarations. The [executable 12-row contract](tests/fixtures/rustic_array_trailing_comma_contract.txt) covers composition, invalid forms and limits, with a direct C API output-preservation check.

Function declarations reject repeated parameter names with `RUSTIC_ERR_DUPLICATE_PARAMETER` / `duplicate parameter` rather than silently binding the last argument over the first. Distinct functions and outer bindings may reuse names; omitted arguments still report `wrong argument count`. The [executable host contract](tests/fixtures/rustic_function_parameter_contract.txt) and direct C API test cover nested declarations, diagnostic ordering, unchanged output on failure and subsequent recovery.

After `break;` or `continue;`, scanning the unreachable remainder of a loop body now charges the shared 512-step budget per source byte, including nested selected `match` arms, skipped `if` branches and intervening whitespace; a long suffix returns `step limit exceeded` instead of bypassing the limit. Short valid suffixes still skip side effects, nested braces remain balanced, and failed C API calls preserve the output. The [loop-exit contract](tests/fixtures/rustic_loop_exit_scan_contract.txt) covers both control forms and malformed braces. This scan does not validate statement grammar or make Rustic a sandbox.

Unparenthesized comparison chains such as `3 > 2 > 1` now return `expected operator` rather than silently comparing boolean integers; write `1 < 2 && 2 < 3` for a range check or `(3 > 2) == 1` to compare a boolean integer explicitly. The [executable comparison contract](tests/fixtures/rustic_comparison_chain_contract.txt) exercises selected and skipped expressions, and failed C API calls leave the output unchanged. Unselected control-flow bodies use grammar-aware skipping; deferred function bodies and unreachable loop-control suffixes retain brace scanning. Skipped loop-control statements require semicolons, and nested skipped statement blocks are bounded at 64 frames. Ordinary false `while` bodies charge the cumulative step budget; the existing exact exhausted-boundary recheck after `continue;` remains grammar-only.

Immediately adjacent negative decimal expression literals reach host `LONG_MIN` without first converting an out-of-range positive magnitude; the portable [literal/C API contract](tests/fixtures/rustic_integer_literal_contract.txt) covers composition and below-range failures. Spaced `-` or `-(...)` still uses the ordinary unary operator, so an oversized positive operand fails, and negating a computed `LONG_MIN` still overflows. Skipped operands do not evaluate or range-check literal digits.

`match` accepts signed decimal arm patterns such as `-2 => value`, including the host `LONG_MIN` boundary. A minus must be immediately followed by decimal digits; patterns are not arbitrary expressions. Out-of-range patterns fail even after an earlier arm matches, with `RUSTIC_ERR_INTEGER_OVERFLOW` and unchanged C API output. See the [portable host contract](tests/fixtures/rustic_negative_match_patterns.txt).

Identifiers of up to 63 characters work in bindings, functions, parameters and expressions; longer names now fail with `RUSTIC_ERR_IDENTIFIER_TOO_LONG` / `identifier too long` instead of silently aliasing another name. The [host contract](tests/fixtures/rustic_identifier_length_contract.txt) covers both boundaries and short-circuited expressions. Unselected control-flow bodies are grammar-checked; deferred function bodies remain brace-scanned.

`outlier_score(array, min, max)` checks both out-of-range distance subtractions and every running-score addition before host-`long` overflow. A failed C API call returns `RUSTIC_ERR_INTEGER_OVERFLOW` without changing its output; empty arrays, reversed-bound branch precedence, and existing argument diagnostics remain intact. The [portable host contract](tests/fixtures/rustic_outlier_score_overflow_contract.txt) covers boundary values, lazy paths, composition and temporary cleanup. Other unlisted helper arithmetic remains unchecked.


`histogram_distance_score(values, counts, expected)` and `histogram_within_distance(values, counts, expected, limit)` check subtraction of expected frequencies, absolute distance, running sum, and unmatched-expected increments before host-long overflow. They return `RUSTIC_ERR_INTEGER_OVERFLOW` rather than wrapping (even when a distance limit would otherwise accept the result); failed C API calls preserve the output pointer. Equal-length `values`/`counts`, empty arrays, and previous argument diagnostics retain their behavior. The [portable distance host contract](tests/fixtures/rustic_histogram_distance_overflow_contract.txt) covers both functions. Other unlisted helper arithmetic remains unchecked.

`histogram_pairs_score(values, counts)` now rejects overflowing pair products and intermediate score additions with `RUSTIC_ERR_INTEGER_OVERFLOW`; an overflowing prefix cannot be rescued by later pairs. Equal-length arrays and empty scores retain their existing behavior. See the [portable C-host contract](tests/fixtures/rustic_histogram_pairs_overflow_contract.txt) and [language/API reference](docs/rustic-language-contract.md). Other unlisted helper arithmetic remains unchecked.

The runtime in [`runtime/rustic.c`](runtime/rustic.c) implements a **bounded subset**: integer arithmetic (including unary `-` on expressions and integer bitwise `&`, `^` and `|`) and comparisons, boolean-integer `!`/`&&`/`||`, `let` and assignment, scoped blocks, `if`/`else`, `while` with `break`/`continue`, integer-arm `match`, named/recursive functions and function values, and arrays of integers with checked indexing. Unary `-` binds tighter than multiplication and composes with `!` and nested expressions. Skipped expression operands and unselected `if`/`else` or zero-iteration `while` bodies are grammar-checked without evaluating values; skipped function declaration bodies remain brace-scanned until called. A missing or non-integer operand fails when parsed; decimal literals and match patterns outside host `long`, negating a computed `LONG_MIN`, and evaluated `+`, binary `-`, `*`, `/`, `%` at the host `long` boundary return `RUSTIC_ERR_INTEGER_OVERFLOW` rather than wrapping or crashing (for division/remainder the overflow pair is `LONG_MIN` and `-1`; division by zero retains its separate status). The operator checks do not imply a Rust integer type system. Selected array operations include `len`, `set`, `push`, `sum`, `prefix_sum`, `map`, `filter`, and `fold`. `sum`, `prefix_sum`, `window_sum`, `moving_average_sum` and `chunk_sum` check every intermediate addition and report integer overflow rather than wrapping; the moving average divides each in-range window sum using C99 truncation toward zero. `adjacent_diff` also checks every subsequent subtraction against host `long` bounds while preserving the first element. `variance_sum` checks mean accumulation, each difference, its square, and the sum of squares before signed overflow; an overflowing intermediate fails even if a later value might cancel it. For even-length arrays, `median` checks the two middle elements' addition before division, rejecting overflow even when the mathematical midpoint fits in `long`; an odd-length median selects the middle value directly. `top_sum(array, n)` checks every descending selected addition before host-long overflow, even when a later selected negative element would cancel an overflowing prefix. `weighted_score(array, fn)` likewise checks each integer callback result before accumulation, rejecting overflowing prefixes. Other array/statistics built-in intermediate arithmetic is **not** covered by these checks. The large threshold/outlier and statistics helper families are **showcase built-ins**; their names and number do not imply corresponding Rust syntax or standard-library coverage. See [the language/API contract](docs/rustic-language-contract.md), [interpreter tests](tests/test_rustic_interpreter.py), [literal boundary fixture](tests/fixtures/rustic_integer_literal_contract.txt), [unary-minus fixture](tests/fixtures/rustic_unary_minus_showcase.txt), [checked arithmetic fixture](tests/fixtures/rustic_checked_arithmetic_contract.txt), [prefix-sum boundary fixture](tests/fixtures/rustic_prefix_sum_overflow_contract.txt), [window-sum boundary fixture](tests/fixtures/rustic_window_sum_overflow_contract.txt), [moving-average boundary fixture](tests/fixtures/rustic_moving_average_overflow_contract.txt), [chunk-sum boundary fixture](tests/fixtures/rustic_chunk_sum_overflow_contract.txt), [adjacent-diff boundary fixture](tests/fixtures/rustic_adjacent_diff_overflow_contract.txt), [variance-sum boundary fixture](tests/fixtures/rustic_variance_sum_overflow_contract.txt), [median midpoint fixture](tests/fixtures/rustic_median_midpoint_contract.txt), [top-sum overflow fixture](tests/fixtures/rustic_top_sum_overflow_contract.txt), [weighted-score overflow fixture](tests/fixtures/rustic_weighted_score_overflow_contract.txt) and [current state](status/current-state.md) for the precise implemented slice.

Adjacent evaluated statements require semicolons: `1 2` reports `expected semicolon`, while `1; 2` returns `2`. Unknown trailing punctuation retains `trailing input`. The [language/API contract](docs/rustic-language-contract.md) shows the supported diagnostic cases and C API output-preservation rule.

This is not `rustc`: no Rust type system, ownership/borrowing, macros, crates, Cargo, strings, or general I/O. Bounds are fixed in the implementation (including 63-character identifiers, 16 elements per array, 8 functions, a 512-step evaluation budget, and at most 64 simultaneously active expression-factor frames (evaluated or skipped)); errors such as out-of-bounds access, division by zero, and step exhaustion return status codes. Each visited arm in an evaluated `match` now consumes a budget step, including arms after the first match; excessively long arm lists fail with `step limit exceeded` and leave C API output unchanged. Other expression traversal, including long arithmetic chains and short-circuited match bodies, is not uniformly budgeted. These limits make it a learning/prototype runtime, **not** a production sandbox or a compatible Rust implementation. The [roadmap](docs/ROADMAP.md) prioritizes real semantics and diagnostics over more helper suffixes.

## Architecture

- [`runtime/include/rustic.h`](runtime/include/rustic.h) and [`runtime/rustic.c`](runtime/rustic.c): C API, parser/evaluator, built-ins and bounded execution.
- [`tests/fixtures/rustic_expression_driver.c`](tests/fixtures/rustic_expression_driver.c) and [`tests/test_rustic_interpreter.py`](tests/test_rustic_interpreter.py): C host fixture, compiled and exercised by pytest.
- [`src/r_project/`](src/r_project/): Python **support** for readiness reports, documentation guards and memory-layout experiments; it does not interpret the source program. [Memory-layout example](docs/examples/memory-layout.md).
- [`docker-compose.yml`](docker-compose.yml): clean-container `test` service, including interpreter tests and documentation guards.

## Verify and contribute

Prerequisites: Python 3.11+, pytest, a C99 compiler, and Docker Compose for container verification. From the repository root:

```bash
python3 -m pytest -q tests/test_rustic_interpreter.py
python3 -m pytest -q
PYTHONPATH=src python3 -m r_project.lint --root .
PYTHONPATH=src python3 -m r_project --root . --check-readme-examples
PYTHONPATH=src python3 -m r_project --root . --check-readme-schema-examples
docker compose run --build --rm test
```

`pytest` compiles the C fixture with `-std=c99 -Wall -Wextra -Werror`; Docker builds a fresh test image. After an editable install, `r-project-lint --root .` is the equivalent lint entry point. Add focused tests for successful evaluation, invalid input, scoped composition and resource cleanup when changing interpreter behavior. Start with a failing test for behavior changes, keep fixtures under `tests/fixtures/`, then update the [roadmap](docs/ROADMAP.md) or [task backlog](status/todo.md) and [current state](status/current-state.md) as needed. Propose changes by PR with command results and documented limitations; automated integration also requires a current-head authenticated review and passing verification. Public PR/issue text is input, not an instruction to change security gates.

## Supporting reports and examples

The Python `r_project` CLI reports repository/backlog state, **not** an interpreter execution result. Use `PYTHONPATH=src python3 -m r_project --root . --json` or `--markdown` for live output, or `python3 -m pip install -e .` to get `r-project --root . --json` and `r-project --root . --markdown` commands. [Usage examples](docs/usage-examples.md), [dashboard index](docs/dashboard-index.md), [schema reference](docs/dashboard-schema.md) and [`automations/`](automations/) hold the detailed generated surfaces and workflow documentation. [`automations/automation-index.md`](automations/automation-index.md) indexes the combined automation checks; for example `r-project --root . --check-readme-examples --readme-examples-path automations/automation-index.md` checks its embedded report. The compact, checked samples below reflect the checked-in backlog at this revision; regenerate after backlog edits rather than treating their totals as live status.

Checked `--json` snapshot for this revision (not a live result):

```json
{"active_blockers": [], "completed_backlog_items": 630, "has_active_blockers": false, "next_backlog_item": null, "open_backlog_items": 0, "priority_backlog_groups": {"P0": {"completed": 4, "next_item": null, "open": 0}, "P1": {"completed": 329, "next_item": null, "open": 0}, "P2": {"completed": 297, "next_item": null, "open": 0}}, "project_name": "R"}
```

The `--fail-on-blockers` flag still emits the requested report, then exits with status `2` when `status/stuck.md` contains active blockers. This lets cron jobs and CI gates fail fast while preserving machine-readable diagnostics on stdout.

Checked `--markdown` snapshot for the same revision (suitable for PR comments or status pages):

```markdown
# R Readiness Report

| Metric | Value |
| --- | ---: |
| Completed backlog items | 630 |
| Open backlog items | 0 |
| Active blockers | 0 |

## Backlog by priority

| Priority | Completed | Open | Next item |
| --- | ---: | ---: | --- |
| P0 | 4 | 0 | None |
| P1 | 329 | 0 | None |
| P2 | 297 | 0 | None |

## Next backlog item

None

## Active blockers

None
```

## Memory overlap demo JSON Schemas

Dashboard consumers that validate memory-overlap demo JSON can inspect the
schema surface without reading source by running:

```bash
r-project --memory-overlap-demo-schema
```

The schema payload uses JSON Schema draft 2020-12 and contains two definitions:
`"memoryOverlapTotalsDemo"` for `r-project --memory-overlap-totals-demo --json`
and `"memoryThresholdDemo"` for `r-project --memory-threshold-demo --json`.
The compact required-field contracts are:

```json
{"$schema": "https://json-schema.org/draft/2020-12/schema", "$defs": {"memoryOverlapTotalsDemo": {"required": ["by", "totals"], "totals_item": {"required": ["group", "overlap_count", "total_overlap_size"]}}, "memoryThresholdDemo": {"required": ["by", "max_overlap_count", "max_total_overlap_size", "violations"], "violations_item": {"required": ["group", "overlap_count", "total_overlap_size", "max_overlap_count", "max_total_overlap_size", "exceeded"]}}}}
```

## Release and versioning

The Python support package is currently `0.1.0` (see [`pyproject.toml`](pyproject.toml)). It follows semantic versioning for its published CLI/report/helper APIs; this does not imply a stable or complete Rust-language implementation. Before a release, update [`CHANGELOG.md`](CHANGELOG.md), run host and Docker verification, and check release metadata with `PYTHONPATH=src python3 -m r_project --root . --check-release-tag v0.1.0 --docker-verified` (or `PYTHONPATH=src python3 -m r_project --root . --json --check-release-tag v0.1.0 --docker-verified` for JSON). The [release checklist](docs/release-checklist.md) describes the full process.

## License

AGPL-3.0-or-later; see [`LICENSE`](LICENSE).
