# Code style and checks

The C++ follows the [Google C++ Style Guide](https://google.github.io/styleguide/cppguide.html)
with two exceptions: braces are Allman's, each on a line of its own, with one around every body
([AGENTS.md](https://github.com/caigenix/spanly/blob/main/AGENTS.md), "Braces"), and
`std::filesystem` is used (see `CPPLINT.cfg`). CI checks it, and everything below runs the same
locally with the pinned versions:

```sh
pip install clang-format==23.1.1 clang-tidy==22.1.8 cpplint==2.0.2
FILES=$(git ls-files 'src/*.[ch]pp' 'tests/*.[ch]pp' 'fuzz/*.[ch]pp' 'bench/*.[ch]pp')
clang-format -i $FILES                 # layout (.clang-format: Google, Allman braces)
cpplint --quiet $FILES                 # the guide's other rules (CPPLINT.cfg)
cmake --preset linux-tidy && cmake --build --preset linux-tidy
clang-tidy -p out/build/linux-tidy $(git ls-files 'src/core/*.cpp' 'src/app/*.cpp' 'tests/*.cpp' 'bench/*.cpp')
cmake --build --preset linux-tidy --target cppcheck   # Cppcheck (2.19, as on Ubuntu 26.04) on the same build
```

- **clang-tidy** (`.clang-tidy`): every check, on the Linux and Mac code, except other projects'
  rule sets and the few that `.clang-tidy` lists with its reasons (style the Google guide decides
  otherwise, what the C APIs need, and measures that aren't bugs). A number without a name fails it
  ([AGENTS.md](https://github.com/caigenix/spanly/blob/main/AGENTS.md), "Numbers have names"), but in
  `tests/` and `bench/`. The audio driver (`src/driver`) isn't checked. MSVC's `/analyze` covers the
  Windows code (`windows-analyze` preset), and CodeQL scans for security issues.
- **Compiler warnings**: every one is an error in CI (`SPANLY_WERROR`). A `switch` that misses one of
  an enum's choices is among them (`-Wswitch`; C4062 with MSVC, which `/W4` leaves out). The shared
  code, the tests and the benchmarks have more of GCC's and Clang's (`spanly_strict_warnings` in
  `CMakeLists.txt`).
- **No globals** (`python3 scripts/check-globals.py`): no mutable global and no `using namespace`
  ([AGENTS.md](https://github.com/caigenix/spanly/blob/main/AGENTS.md), "No globals"). It reads all of
  the code, also what clang-tidy doesn't.
- **Cppcheck**: a second static analyzer, with every check on (`--enable=all`, inconclusive ones,
  exhaustive depth). Suppressions, each with its reason, are in `tools/cppcheck-suppressions.txt`.
- **Memory errors and leaks**: the `<os>-asan` presets build with AddressSanitizer, UBSan and
  LeakSanitizer, and their tests fail on any leak. `cmake --workflow linux-valgrind` runs the
  tests under Valgrind memcheck (suppressions in `tests/valgrind.supp`).
- **Test coverage**: CI's coverage job builds the tests with GCC's coverage instrumentation and
  shows, in its summary, how many lines, functions and branches of each file in `src/` they run
  (the line-by-line report is its `coverage` artifact). It reports only; no minimum fails it.
  Locally (`pip install gcovr`):

  ```sh
  cmake --workflow linux-coverage
  gcovr --root . --object-directory out/build/linux-coverage --filter 'src/' \
    --exclude-throw-branches --exclude-unreachable-branches --html-details coverage/index.html
  ```

## Rules from safety-critical code

Spanly takes some of its rules from the kind that standards for safety-critical C++, such as MISRA C++,
have. It isn't checked against any of those standards and doesn't claim to follow one. The rules are in
[AGENTS.md](https://github.com/caigenix/spanly/blob/main/AGENTS.md) in our own words; these checks, all
free, hold the code to them:

| Rule | Checked by |
|---|---|
| No mutable globals, no `using namespace` | `scripts/check-globals.py`; clang-tidy's `cppcoreguidelines-avoid-non-const-global-variables`, `google-build-using-namespace` |
| One variable per declaration, and it has a value | `readability-isolate-declaration`, `cppcoreguidelines-init-variables`, `cppcoreguidelines-pro-type-member-init` |
| Conditions are yes or no | `readability-implicit-bool-conversion` |
| No conversion that loses something by itself | `-Wconversion`, `-Wsign-conversion`, `-Wdouble-promotion`; `bugprone-implicit-widening-of-multiplication-result` |
| `std::array` instead of C arrays | `modernize-avoid-c-arrays` |
| No name hides another | `-Wshadow` |
| No C casts, none that takes `const` away | `-Wold-style-cast`, `-Wcast-qual`; `cppcoreguidelines-pro-type-const-cast` |
| No recursion | `misc-no-recursion` |
| Every choice of an enum in its `switch` | `-Wswitch`, C4062 |
| Braces around every body | clang-format (`InsertBraces`), `readability-braces-around-statements` |
| Numbers have names | `readability-magic-numbers` |
| No unused, unreachable or repeated code | `-Wall -Wextra`, `misc-unused-*`, `bugprone-*`, Cppcheck |

And these are left out on purpose:

- **No heap after the start.** The paths each picture, sound and touch takes allocate nothing once warm
  (`tests/alloc_test.cpp`); the rest of the app may.
- **No pointer arithmetic, `reinterpret_cast`, unions or variable arguments.** The systems' C APIs,
  sockets and SIMD need them. They stay where those are called.
- **The checks for conversions and for yes or no conditions in `src/platform`.** The C APIs' types and
  macros decide there, and many give yes or no as a number. clang-tidy's other checks are on.
- **A `default` in every `switch`.** Without one, the compiler names each place that a new choice misses.
- **One `return` per function.** Leaving early keeps the usual case unindented, as the Google guide
  has it.
- **Parentheses around every part of a sum or a condition.** `a + b * c` and `a && !b` are clear as they
  are.
- **`const` on every local variable.** Constants have it; on the rest it would be there only for the rule.
- **Limits on templates, lambdas and exceptions.** Spanly throws none itself; the standard library may.

## Leak checks while using the app

To check the whole app for leaks while you use it, run the ASan build:

```sh
cmake --preset linux-asan && cmake --build --preset linux-asan
ASAN_OPTIONS=detect_leaks=1 LSAN_OPTIONS=suppressions=tools/lsan.supp out/build/linux-asan/spanly
```

Leaks are reported when it quits. `tools/lsan.supp` only lists one-time allocations inside
system libraries.
