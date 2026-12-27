#!/usr/bin/env python3
"""Find mutable globals and using-directives (AGENTS.md, "No globals").

clang-tidy finds most of them, but not a mutable `static` inside a function, and it doesn't see the
Windows code or the Mac audio driver. This reads the text of all of it, so it goes by how
clang-format lays code out: what starts a line at its very beginning is outside every function and
class.

A global that has to be there says why, in a comment above it with the words "One per process:" (or
"One per thread").

Usage: python3 scripts/check-globals.py   (exits with 1 if it finds any)
"""
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
REASON = re.compile(r"One per (process|thread)\b")
# `static int n = 0;`, `thread_local State s;` or `extern int n;`, in a function or outside.
STATIC = re.compile(r"\s*(?:static|thread_local|extern)\s(?!_)")
# `std::atomic<bool> g_ready{false};` or `int count = 0;` outside every function and class.
VARIABLE = re.compile(r"(?:(?:inline|const|volatile|unsigned|signed|long|short) )*(?:[A-Za-z_][\w:]*(?:<.*>)?)"
                      r"(?: ?[*&]+ ?| )\w+(?:\[.*\])?(?: = .*| ?\{.*|;)$")
NOT_VARIABLE = re.compile(r"(?:using|typedef|namespace|class|struct|enum|union|template|return|case|goto|else"
                          r"|public|private|protected|friend|static_assert|concept|requires|constexpr)\b")


def constant(declaration):
    """Whether it can't change: constexpr, or const right before the name or with no pointer after it."""
    if re.search(r"\bconstexpr\b", declaration):
        return True
    head = re.split(r"[={;\[]", declaration, maxsplit=1)[0]
    last = max(head.rfind("*"), head.rfind("&"))
    return re.search(r"\bconst\b", head[last + 1:]) is not None


def function(declaration):
    """Whether it declares a function: a parenthesis comes before any value."""
    return "(" in re.split(r"[={;]", declaration, maxsplit=1)[0]


def explained(lines, at):
    """Whether the comment right above line `at` gives a global's reason."""
    comment = []
    while at > 0 and lines[at - 1].lstrip().startswith("//"):
        at -= 1
        comment.append(lines[at])
    return REASON.search(" ".join(reversed(comment))) is not None


def check(path):
    """The findings in one file, as (line number, what is wrong)."""
    lines = path.read_text(encoding="utf-8").splitlines()
    for i, line in enumerate(lines):
        code = line.split("//")[0].rstrip()
        if re.match(r"\s*using namespace\b", code):
            yield i + 1, "a using-directive: name what you use (using std::chrono_literals::operator\"\"ms;)"
            continue
        if not STATIC.match(code) and not (VARIABLE.match(code) and not NOT_VARIABLE.match(code)):
            continue
        # The whole declaration, up to its value or its end.
        whole = code
        for following in lines[i + 1:i + 6]:
            if re.search(r"[={;]", whole):
                break
            whole += " " + following.split("//")[0].strip()
        if not constant(whole) and not function(whole) and not explained(lines, i):
            yield i + 1, "a mutable global: hand it over instead, or say above it why it is \"One per process:\""


def main():
    found = 0
    for folder in ("src", "tests", "fuzz", "bench"):
        for path in sorted((ROOT / folder).rglob("*.[ch]pp")):
            for line, wrong in check(path):
                print(f"{path.relative_to(ROOT)}:{line}: {wrong}")
                found += 1
    return 1 if found else 0


if __name__ == "__main__":
    sys.exit(main())
