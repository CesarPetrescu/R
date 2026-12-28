# Changelog

All notable user-visible changes to R are tracked here. Releases should follow the semantic versioning policy documented in `README.md` and use tags that match `pyproject.toml`.

## Unreleased

- Reuse unreferenced array slots created while computing an integer `if` condition or `match` scrutinee before evaluating the selected branch, preserving live arrays and existing C API diagnostics.
- Rustic `match` arms now accept lowercase `true` and `false` as integer-valued pattern atoms, including alternatives and closed ranges, with numeric duplicate detection and grammar-only skipped-pattern coverage.
- Reclaim unreferenced arrays allocated during `sum(array)` argument evaluation after its checked scalar result, allowing sequential reductions to share one free slot without dropping live or older loop-result arrays.
- Fixed false array-slot exhaustion in `fold` by reclaiming dead slots after snapshotting the input and after reduction. Fold and `zip_with` share the same recheck-safe reclamation bookkeeping, so a first `while` condition can reuse an earlier temporary without dropping an array-valued body result.
- Fixed false array-slot exhaustion from repeated same-scope `let` shadowing when the earlier local array is no longer needed.
- Fixed false array-slot exhaustion in `zip_with` by reclaiming dead slots after snapshotting both inputs. During a `while` recheck, the helper preserves slots that predate the condition if the previous body returned an array; a first condition can still reuse an earlier operand's dead slot without restoring a stale slot count.
- Fixed false array-slot exhaustion in `range(n)` when computing `n` creates a temporary array that is no longer live. Live bindings and enclosing expression values still count toward the limit.
- Fix array element assignment at the 64-slot limit when the overwritten binding is the only remaining reference to its array. Aliases and arrays still needed by enclosing expressions remain live.
- Fixed false array-slot exhaustion in `chunk_count` and `chunk_sum` calls by reclaiming unreferenced arrays created during argument evaluation. `chunk_sum` also preserves fallback cleanup for bound inputs when argument evaluation allocates no arrays, so an older dead temporary cannot block its result.
- Fixed Rustic's grammar-only parser charging adjacent signed integer literals an extra nesting frame in short-circuited operands and unselected match arms.
- Reclaim call-created temporary array inputs after taking a snapshot in `map`, `filter`, `map_indexed` and `filter_indexed`, so callbacks and their result can reuse slots. The transforms retain older inputs during compaction because they may still be the result of a `while` body.
- Fixed Rustic `push` and `set` rejecting copies that can reuse a temporary input created during argument evaluation. Older inputs remain live through the rebuild, including an input whose binding is replaced during a loop recheck but which is still the last body result.
- Fixed false array-slot exhaustion when sequential elements of a comma-separated literal use temporary arrays. Bindings and other live arrays still count toward the slot limit.
- Reclaim unreferenced array arguments in `min(array)` and `max(array)` after selecting the result, allowing composed extrema to reuse temporary slots at the 64-array limit while preserving bindings, enclosing roots and older loop results.
- Fixed spurious array-slot exhaustion in snapshot-based transforms such as `reverse`, `sort`, and `take` by reclaiming temporary inputs created during the call after taking their snapshots, while preserving older inputs, live bindings, enclosing roots and existing diagnostics.
- Added lowercase `true` and `false` expression literals, represented by the integers `1` and `0`. The exact spellings are no longer valid Rustic declaration names; longer identifiers such as `false_flag` still work.
- Fixed nested calls counting integer and function arguments against the array-reference limit. Earlier array arguments still survive compaction during later argument evaluation.
- `let _ = expr;` now evaluates and discards the initializer without creating a binding or retaining an unreferenced temporary array. Rename any binding whose result was read through `_` (for example, to `_saved`).
- Rustic now resolves names to the nearest active binding or function. A nested function can hide an outer binding in a call or callback expression, and assignments cannot accidentally write through the shadowing function to the outer binding.
- Reuse a directly indexed array literal's tail slot after reading its integer element, so consecutive literal reads can share one free slot.
- Added `rustic_eval_expression_n` so C hosts can evaluate a bounded source buffer without a terminator. It rejects NUL bytes inside the span and preserves the output on error; the existing string API is unchanged.
- Rustic `match` arms now accept closed inclusive `a..=b` integer ranges, with reversed-bound and overlap diagnostics, host-long endpoint coverage and non-iterating step-budget checks.
- Rustic `match` arms can now group integer literals with `|`, sharing one arm body while preserving lazy evaluation, duplicate-pattern diagnostics and bounded traversal.
- Added `threshold_run_signal_density_ratio(array, min, max)` and `outlier_run_signal_density_ratio(array, min, max)` normalized threshold-run contrast helpers to the C-hosted Rustic interpreter, with direct, composed, diagnostic, and looped cleanup fixture coverage.
- Added `threshold_run_signal_density_delta(array, min, max)` and `outlier_run_signal_density_delta(array, min, max)` normalized threshold-run balance helpers to the C-hosted Rustic interpreter, with direct, composed, diagnostic, and looped cleanup fixture coverage.
- Added `count(array, value)` value-frequency helper support to the C-hosted Rustic interpreter, with loop-built, rebuilt, and function-returned collection showcase fixtures plus non-array, non-integer, and wrong-argument diagnostics.
- Added `sum(array)` compact array summary support to the C-hosted Rustic interpreter, with loop-built, rebuilt, and function-returned collection showcase fixtures plus non-array and wrong-argument diagnostics.
- Added `push(array, value)` bounded append-style construction to the C-hosted Rustic interpreter, with loop-built collection showcase fixtures and diagnostics for non-array, non-integer, and full-array cases.
- Added `match`-style expression dispatch to the C-hosted Rustic interpreter, with fixture coverage for selected integer arms, default arms, skipped unselected arms, and loop-control inside matched arms.
- Added `break`/`continue` loop-control semantics to the C-hosted Rustic interpreter, with fixture coverage for early loop exits and skipped iterations.
- Added release/versioning policy notes for the current `0.1.0` package.
- Switched Project R from MIT to GNU Affero General Public License v3.0 or later (`AGPL-3.0-or-later`) so distributed and network-served modified versions remain open-source.
- Added `r-project-lint` and `python -m r_project.lint` syntax-check commands for source/test files.
- Documented and enforced memory-layout validation for non-power-of-two alignments.
- Added `layout_field(...)` for embedding computed struct/vector layouts into larger composite runtime structures.
- Added `render_layout(...)` for stable named memory-map debugging of struct and vector layouts.
- Added optional symbolic field tags/provenance metadata to struct memory-map rendering.
- Added recursive flattened byte spans for fully qualified nested memory range diagnostics.
- Added `find_overlapping_byte_spans(...)` for pairwise runtime memory-range overlap diagnostics.
- Added `render_byte_span_overlaps(...)` for stable Markdown overlap diagnostics with an explicit empty state.
- Added `leaf_byte_spans(...)` for suppressing parent container ranges in leaf-only overlap diagnostics.
- Added grouped byte-span overlap helpers and Markdown renderers for shared provenance tags and qualified-name prefix pairs.
- Added Markdown threshold violation tables for grouped byte-span overlap dashboard budgets.
- Added memory-threshold demo CLI flags for custom overlap-count and intersecting-byte dashboard budgets.
- Added `--check-changelog-version` so release automation can catch README/CHANGELOG version drift against `pyproject.toml` before tagging.
- Added `--check-release-tag` so release automation can verify candidate tag names, Docker verification evidence, and clean git state before publishing.
- Added JSON output for `--check-release-tag` so release automation can consume machine-readable checklist summaries before publishing.
- Added `--check-release-tag-fixture` and `tests/fixtures/release-tag-checklist.json` so release automation can detect frozen checklist JSON drift.
- Added `--write-release-tag-fixture` and `--dry-run-release-tag-fixture` so release automation can refresh or preview frozen release checklist JSON fixtures without manual copying.
- Added `docs/release-index.md` as a release readiness entry point linking fixture docs, checked JSON, and version/tag guard commands.
- Added `--check-release-examples`/`--write-release-examples` plus `docs/release-examples.md` so release dashboards can verify and refresh README-style release checklist JSON snippets.
- Added `--release-examples-version` so release docs can preview future README-style checklist snippets before `pyproject.toml` changes.
- Added `docs/release-example-fixtures.md` and Docker dry-run coverage so release-example smoke fixtures are auditable from one index.
