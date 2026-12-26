# Code style and checks

The C++ follows the [Google C++ Style Guide](https://google.github.io/styleguide/cppguide.html)
(one exception: `std::filesystem` is used, see `CPPLINT.cfg`). CI checks it, and everything
below runs the same locally with the pinned versions:

```sh
pip install clang-format==23.1.1 clang-tidy==22.1.8 cpplint==2.0.2
FILES=$(git ls-files 'src/*.[ch]pp' 'tests/*.[ch]pp' 'fuzz/*.[ch]pp' 'bench/*.[ch]pp')
clang-format -i $FILES                 # layout (.clang-format: Google)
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
  an enum's choices is among them (`-Wswitch`; C4062 with MSVC, which `/W4` leaves out).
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

## Leak checks while using the app

To check the whole app for leaks while you use it, run the ASan build:

```sh
cmake --preset linux-asan && cmake --build --preset linux-asan
ASAN_OPTIONS=detect_leaks=1 LSAN_OPTIONS=suppressions=tools/lsan.supp out/build/linux-asan/spanly
```

Leaks are reported when it quits. `tools/lsan.supp` only lists one-time allocations inside
system libraries.
