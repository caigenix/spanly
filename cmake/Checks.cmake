# Sanitizers and fuzzing, applied to spanly_core and everything linking it (presets: <os>-asan,
# <os>-tsan, linux-fuzz).
set(SPANLY_SANITIZE "" CACHE STRING "address (AddressSanitizer + UBSan), thread (ThreadSanitizer), or empty")
set_property(CACHE SPANLY_SANITIZE PROPERTY STRINGS "" address thread)
option(SPANLY_FUZZ "Build the libFuzzer targets in fuzz/ (clang; implies address)" OFF)

set(sanitizers "")
if(SPANLY_FUZZ OR SPANLY_SANITIZE STREQUAL "address" OR SPANLY_SANITIZE STREQUAL "ON")
  set(sanitizers address,undefined)
elseif(SPANLY_SANITIZE STREQUAL "thread")
  set(sanitizers thread)
elseif(SPANLY_SANITIZE)
  message(FATAL_ERROR "SPANLY_SANITIZE must be address, thread or empty, not \"${SPANLY_SANITIZE}\"")
endif()

if(sanitizers)
  set(instrument ${sanitizers})
  if(SPANLY_FUZZ)
    string(APPEND instrument ",fuzzer-no-link") # coverage for the fuzzers
  endif()
  target_compile_options(spanly_core PUBLIC -fsanitize=${instrument} -fno-omit-frame-pointer)
  if(sanitizers MATCHES "undefined")
    target_compile_options(spanly_core PUBLIC -fno-sanitize-recover=undefined) # UB fails the run
  endif()
  target_link_options(spanly_core PUBLIC -fsanitize=${sanitizers})
endif()

# Test coverage (the linux-coverage preset, GCC): spanly_core and everything linking it record which
# lines and branches run, for gcovr (CI's coverage job sums it up).
option(SPANLY_COVERAGE "Build with GCC's coverage instrumentation (gcov), for gcovr" OFF)
if(SPANLY_COVERAGE)
  target_compile_options(spanly_core PUBLIC --coverage)
  target_link_options(spanly_core PUBLIC --coverage)
endif()

# MSVC's code analysis (/analyze, the windows-analyze preset): its warnings (C6xxx, C26xxx) fail
# the build like any other. Headers included with <...> (Windows SDK, dependencies) are skipped.
# Fixed buffers go on the stack (AGENTS.md): a function may take 64 KB of it, a sixteenth of the
# smallest stack Spanly's threads have there, before it warns (C6262; 16 KB by default).
option(SPANLY_MSVC_ANALYZE "Run MSVC code analysis while compiling" OFF)
if(MSVC AND SPANLY_MSVC_ANALYZE)
  target_compile_options(spanly_core PUBLIC /analyze /analyze:stacksize65536 /analyze:external- /external:anglebrackets /external:W0)
endif()

# Cppcheck, a second static analyzer, on the code this build compiles (its compile_commands.json),
# with every check on (unusedFunction, which needs the whole program, keeps it in a build folder):
# cmake --build --preset linux-tidy --target cppcheck. CI pins Cppcheck 2.19 (Ubuntu 26.04).
# Suppressions, each with its reason: tools/cppcheck-suppressions.txt (and inline ones).
find_program(SPANLY_CPPCHECK cppcheck)
if(SPANLY_CPPCHECK AND CMAKE_GENERATOR MATCHES "Ninja|Makefiles")
  cmake_host_system_information(RESULT cores QUERY NUMBER_OF_LOGICAL_CORES)
  # The project as an absolute path: with a relative one, Cppcheck 2.19 loses include paths such as
  # the project root.
  add_custom_target(cppcheck
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${PROJECT_BINARY_DIR}/cppcheck"
    COMMAND "${SPANLY_CPPCHECK}" "--project=${PROJECT_BINARY_DIR}/compile_commands.json"
            "--file-filter=*/src/*" "--file-filter=*/tests/*" "--file-filter=*/bench/*"
            --enable=all --inconclusive --check-level=exhaustive
            "--cppcheck-build-dir=${PROJECT_BINARY_DIR}/cppcheck" --std=c++23 --library=gtk --library=posix
            --library=googletest --inline-suppr --suppressions-list=tools/cppcheck-suppressions.txt
            --suppress=missingIncludeSystem --suppress=checkersReport --error-exitcode=1 -j ${cores} --quiet
            "--template={file}:{line}: {severity}: {message} [{id}]"
    WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}" USES_TERMINAL VERBATIM)
endif()
