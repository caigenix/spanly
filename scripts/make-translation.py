#!/usr/bin/env python3
# Copyright 2026 The Spanly Authors
# SPDX-License-Identifier: GPL-3.0-or-later
"""Writes a language's table for the menu and messages (src/app/translations).

  scripts/make-translation.py strings     > english.json   # every text to translate
  scripts/make-translation.py table de German kDe de.json  # -> src/app/translations/de.cpp

`strings` lists the English of every Tr("...") and Trf("...") in src/app, and
the titles of Translated({{value, title}, ...}) lists. `table` reads a JSON
object {english: translation} and writes the C++ table, in the order of
`strings`; a text it lacks is left out (it shows in English) and named on
stderr, and so is a translation of a text that is no longer in the code.
"""

import glob
import json
import os
import re
import sys

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
LIT = r'"((?:[^"\\]|\\.)*)"'


def unescape(s):
    """The C++ escapes the texts use: \\n, \\" and \\\\."""
    return re.sub(r"\\(.)", lambda m: "\n" if m.group(1) == "n" else m.group(1), s)


def strings():
    found = []
    def add(text):
        if text not in found:
            found.append(text)
    files = sorted(glob.glob(os.path.join(ROOT, "src/app/**/*.[ch]pp"), recursive=True))
    for path in files:
        if "/translations/" in path:
            continue
        s = open(path, encoding="utf-8").read()
        for m in re.finditer(r"\bTrf?\(\s*((?:" + LIT + r"\s*)+)", s):
            add(unescape("".join(re.findall(LIT, m.group(1)))))
        for m in re.finditer(r"Translated\(\s*\{(.*?)\}\s*\)", s, re.S):
            for pair in re.finditer(r"\{\s*" + LIT + r"\s*,\s*((?:" + LIT + r"\s*)+)\}", m.group(1)):
                add(unescape("".join(re.findall(LIT, pair.group(2)))))
        for m in re.finditer(r"kModes = \{(.*?)\};", s, re.S):
            for pair in re.finditer(r"\{\s*" + LIT + r"\s*,\s*" + LIT + r"\s*\}", m.group(1)):
                add(unescape(pair.group(2)))
    return found


def literal(text):
    return '"' + text.replace("\\", "\\\\").replace('"', '\\"').replace("\n", "\\n") + '"'


def table(code, language, name, translations):
    english = strings()
    for extra in sorted(set(translations) - set(english)):
        print(f"not in the code any more: {extra!r}", file=sys.stderr)
    lines = []
    for text in english:
        if text not in translations or not translations[text].strip():
            print(f"{code}: no translation for {text!r}", file=sys.stderr)
            continue
        lines.append(f"    {{{literal(text)}, {literal(translations[text])}}},")
    out = (
        "// Copyright 2026 The Spanly Authors\n"
        "// SPDX-License-Identifier: GPL-3.0-or-later\n\n"
        f"// {language}: the menu and messages (app/i18n.hpp). Made by\n"
        "// scripts/make-translation.py: one entry a line, English first.\n"
        "#include <iterator>\n\n"
        '#include "app/translations/languages.hpp"\n\n'
        "namespace spanly::translations {\n\n"
        "namespace {\n\n"
        "constexpr Translation kEntries[] = {\n" + "\n".join(lines) + "\n};\n\n"
        "}  // namespace\n\n"
        f'const Catalog {name}{{"{code}", kEntries, std::size(kEntries)}};\n\n'
        "}  // namespace spanly::translations\n"
    )
    path = os.path.join(ROOT, "src/app/translations", code + ".cpp")
    open(path, "w", encoding="utf-8").write(out)
    print(f"{path}: {len(lines)} of {len(english)}", file=sys.stderr)


if __name__ == "__main__":
    if len(sys.argv) == 2 and sys.argv[1] == "strings":
        json.dump(strings(), sys.stdout, ensure_ascii=False, indent=1)
        print()
    elif len(sys.argv) == 6 and sys.argv[1] == "table":
        _, _, code, language, name, src = sys.argv
        table(code, language, name, json.load(open(src, encoding="utf-8")))
    else:
        print(__doc__, file=sys.stderr)
        sys.exit(2)
