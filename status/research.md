# R Research Log

## Research rules

- Prefer official documentation.
- Use local `man` pages when command syntax, system behavior, C/POSIX/libc details, or unavailable external docs make them useful.
- Record date, URL or `man <page>`, and concise finding.

## Findings
- 2026-12-15: `man git-worktree` documents `worktree add --detach <path> <commit-ish>` for pinning a read-only verification checkout without switching or stashing the occupied shared checkout.

- 2026-12-21: The official [Rust Reference boolean literal expressions](https://doc.rust-lang.org/reference/expressions/literal-expr.html#boolean-literal-expressions) section defines a boolean literal as one of the keywords `true` or `false`, with the primitive boolean type. Rustic remains intentionally Rust-like rather than a separate boolean type: it maps the keywords to host `long` values `1` and `0` and preserves the existing integer, array and C ABI contracts.
- 2026-11-21: The [Rust Reference on or-patterns](https://doc.rust-lang.org/reference/patterns.html#or-patterns) defines `A | B | C` as matching any alternative. Rustic adopts only signed integer literals in a `match` arm, retains its own numeric duplicate rule, and does not adopt general Rust pattern semantics.
- 2026-05-04: No product-specific external research yet; repository is initially empty and needs a concrete product scaffold.
- 2026-07-31: The cron shell's default `python3` resolves to the Hermes runtime venv without pytest; `/usr/bin/python3` provides pytest 9.0.3. Host verification used `PATH=/usr/bin:$PATH python3 ...` without changing project files or Docker verification behavior.
