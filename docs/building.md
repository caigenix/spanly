# Building Spanly

C++23 with CMake 4.4 or later (presets format 12), and git. The presets for each OS are in
`cmake/presets/`; `cmake --list-presets` shows the ones for your computer.

## Libraries

The third-party libraries (mbedTLS, libusb, GoogleTest and Google Benchmark) come from
[vcpkg](https://vcpkg.io) in manifest mode, as static libraries except libusb (LGPL-2.1): that one is
a shared library that ships beside the app (in its folder on Windows, in `Contents/Frameworks` on
the Mac, in `lib/spanly` on Linux), so it can be replaced on its own. `vcpkg.json` lists them and pins
their versions (`builtin-baseline`, a vcpkg commit), and `vcpkg-configuration.json` adds Spanly's
own triplets and ports from `cmake/vcpkg/` (libusb shared; macOS 14 and later; mbedTLS
3.6.7, newer than vcpkg's; libusb's CMake build, which needs no autotools). Running vcpkg directly
(`vcpkg install` here) reads the same files.

Nothing has to be installed for them. If `VCPKG_ROOT` names a vcpkg that has the baseline commit
(`git pull` it if it is older), the build uses it; otherwise the first configure fetches vcpkg at
that commit into `out/vcpkg`, with its telemetry off. Either way the libraries are built once
and later builds take them from vcpkg's binary cache. To update them, set `builtin-baseline` to a
newer vcpkg commit.

Linux also needs `libgstreamer1.0-dev libgstreamer-plugins-base1.0-dev libglib2.0-dev
libgtk-3-dev libx11-dev libxrandr-dev libxtst-dev`, and `dpkg-dev rpm` to make the packages
(`linux-release`).

## Build, test and package

```sh
cmake --workflow linux-release        # configure, build, test (CTest), package (CPack) -> out/package/
cmake --workflow windows-release      # configure, build, test on Windows (Visual Studio); downloads:
                                      # scripts/windows (see Releasing)
cmake --workflow windows-arm64-release  # Windows on ARM (experimental), cross-compiled; no tests;
                                      # downloads: the same scripts with -Arch arm64
cmake --workflow macos-release        # configure, build, test on the Mac (Spanly.app, this Mac's architecture)
cmake --workflow macos-universal      # Apple silicon + Intel, and package -> out/package/Spanly-mac.dmg

# or step by step, e.g. a debug build:
cmake --preset linux-debug && cmake --build --preset linux-debug && ctest --preset linux-debug
# more: <os>-asan (AddressSanitizer + UBSan), <os>-tsan (ThreadSanitizer), linux-tidy (clang,
# for clang-tidy), windows-debug

cmake --install out/build/linux-release   # -> out/install/linux-release; --prefix to install elsewhere
cmake --install out/build/windows --config Release

cmake --workflow linux-fuzz           # libFuzzer on the parsers (fuzz/), 30 s each; macos-fuzz
                                      # needs Homebrew llvm
cmake --workflow linux-bench          # the benchmarks (bench/), then measure:
out/build/linux-bench/spanly_benchmarks   # bytes per second for framing, encryption, sending, parsing
                                      # (each commit on main: caigenix.github.io/spanly/benchmarks)
cmake --workflow docs                 # the API documentation (Doxygen), below
scripts/install-linux.sh              # after linux-release: install for this user and start
python3 scripts/make-icons.py         # regenerate the icon from assets/icon-source.jpeg
```

Everything the build makes is in `out/`: the build folders in `out/build/<preset>`, what
`cmake --install` installs in `out/install/<preset>` (unless `--prefix` says where), the
downloads in `out/package`, and vcpkg in `out/vcpkg`. What gets installed is what the downloads
contain (`cmake/Packaging.cmake`):

- **Mac**: `Spanly.app` (`packaging/macos/Info.plist.in`, with the microphone driver from
  `src/driver` in its Resources). Installing signs it (`cmake/MacSign.cmake`) with
  `$SPANLY_SIGN_IDENTITY` if set, else an "Apple Development" identity from your keychain (Xcode ›
  Settings › Accounts › Manage Certificates; a free Apple ID will do), else a self-signed "Spanly
  Local Signing" one, else ad-hoc. With the first two, Screen Recording and Accessibility stay
  granted from one install to the next. Only the ones with a Team ID (Developer ID, Apple
  Development) keep *Open at Login* working: for the others, macOS ties the login item to that
  exact build, and it no longer opens Spanly once you install another.
- **Linux**: the program, menu entry, icon, udev rule and docs, as the `.deb` lays them out under
  `/usr`. udev only reads rules from `/usr/lib/udev/rules.d` and `/etc/udev/rules.d`, so with
  another prefix USB needs the rule put there (`install-linux.sh` does that for you).
- **Windows**: `spanly.exe`, `README.md` and `LICENSE`, as in the `.zip`.

## Tests

The tests (`tests/`) use GoogleTest, and CTest runs each one on its own (`ctest --preset <preset>
-R Crypto` picks some). CI builds and tests on all three systems, runs the tests under
AddressSanitizer + UBSan (with LeakSanitizer), ThreadSanitizer and Valgrind, and fuzzes everything
that reads bytes from another device (`fuzz/`) for a few minutes, keeping the corpus between runs.
Compiler warnings are errors. Style and static analysis: [Code style and checks](checks.md).

CI's workflows use only actions published by GitHub (`actions/*`, `github/codeql-action`) or by
the company behind the tool (Mozilla's `mozilla-actions/sccache-action`, Microsoft's `azure/login`
and `Azure/artifact-signing-action`), and our own: the repository's in `.github/actions` (the
vcpkg cache, the Windows downloads) and the shared ones in
[caigenix/actions](https://github.com/caigenix/actions) (CMake and Ninja, the benchmark results).
Each is pinned to a full commit SHA with its version beside it, and the `actions-check` job fails on
any other. Dependabot opens a pull request each week for newer versions (`.github/dependabot.yml`):
one for the minor and patch updates, and one for each major version. CMake and Ninja come from their
makers' releases at pinned versions, each checked against its SHA-256.

CI also runs the benchmarks: <https://caigenix.github.io/spanly/benchmarks/> charts every
benchmark across the commits on `main`, each point the median of five runs on CI's Linux x86-64
runner. GitHub Pages serves the charts from the `gh-pages` branch (`benchmarks/data.js` holds every
result; a fork turns Pages on once, under Settings › Pages › Deploy from a branch › `gh-pages`). A
pull request's job summary compares it with the latest results from `main`, and a commit that makes
a benchmark twice as slow gets a comment. `caigenix/actions/benchmark` does the comparing and
keeps `data.js` and the charts' page. The runners vary from run to run, so read the charts as trends.

## API documentation

**Online:** <https://caigenix.github.io/spanly/docs/>, made by CI from each commit on `main`.

[Doxygen](https://www.doxygen.nl) makes HTML from the `///` comments in `src/` and the pages in
`docs/` (with `README.md` as the front page), Mermaid diagrams included. It needs Doxygen 1.17 or
later (the first with Mermaid; older ones show the diagrams as code), and uses Graphviz's `dot` for
class and include graphs if it is installed. On a Mac, `brew install doxygen graphviz`; on Windows,
`winget install DimitriVanHeesch.Doxygen`; on Linux, Doxygen's own build from
[its download page](https://www.doxygen.nl/download.html), since the distributions' are older.

```sh
cmake --workflow docs                          # -> out/build/docs/docs/html/index.html
cmake --build --preset macos-release --target docs   # the same from any build folder
```

The `docs` preset configures nothing but the documentation (`SPANLY_DOCS_ONLY`), so it needs no
compiler or libraries. Every other build has the `docs` target too when CMake finds Doxygen
(`cmake/Docs.cmake`, where the Doxygen settings are). The pages show the version from the git tag,
or what `-DSPANLY_DOCS_VERSION=...` says; `-DSPANLY_DOCS_WERROR=ON` makes Doxygen's warnings
errors, as in CI. The diagrams are drawn in the browser by Mermaid's script, which the pages load
from jsDelivr.

Doxygen 1.18.0 has a bug that crashes it at random on a Mac ("Bus error: 10",
[doxygen#12326](https://github.com/doxygen/doxygen/issues/12326); fixed for the next version), as
often as nine runs in ten. The `docs` target runs 1.18.0 again when it crashes, up to 20 times, and
says so each time. `brew install --HEAD doxygen` builds one with the fix instead.

### How CI publishes it

The `docs` job (`.github/workflows/ci.yml`) makes the documentation for every change, with warnings
as errors, and keeps it with the run (`docs-html`). For each commit on `main`, `docs-pages` puts it
in `docs/` on the `gh-pages` branch, beside the benchmark charts, and GitHub Pages serves it.

```mermaid
flowchart LR
    change["A pull request,<br/>or a push"] --> docs["docs job: Doxygen 1.18.0,<br/>warnings are errors"]
    docs --> artifact["docs-html,<br/>kept with the run"]
    artifact -- "on main" --> pages["docs-pages job:<br/>docs/ on gh-pages"]
    bench["benchmark-pages job"] --> branch["gh-pages branch:<br/>docs/ and benchmarks/"]
    pages --> branch
    branch --> site["caigenix.github.io/spanly"]
```

The pages say `main` instead of the version, so a commit adds to the branch only the pages it
changed, or nothing. The site's front page leads to the documentation.
