# Translations

The menu and messages come in English and in each language in `po/`, one gettext `.po` file
each; Spanly uses the first of the computer's preferred languages that it has. Translators edit
the `.po` files with any PO editor (e.g. Poedit), or as text. A text left empty or marked fuzzy
shows in English. The build reads the `.po` files itself (`cmake/Translations.cmake` makes them
into C++ in the build folder), so a changed translation needs nothing more than a build.
Changing texts in the code needs one more step, with the same CMake:

```sh
cmake -P cmake/Translations.cmake update   # after changing texts in src/app
cmake -P cmake/Translations.cmake add nl   # a new language (add it to spanly_languages there first)
```

`update` collects the English from `Tr`, `Trf` and `TrC` calls in `src/app` into `po/spanly.pot`.
Each text carries the files it is in, and the `// TRANSLATORS:` comment just above it, if any.
It then merges the `.pot` into every `.po`: a new text starts empty, and when the English of a
text changes, its old translation stays but is marked fuzzy until a translator checks it.
`TrC` gives one English text separate entries by context (e.g. `resolution` and `text size` for
Automatic, so each can agree with its own noun). Texts with `{}` are marked
`python-brace-format`, which PO editors and `msgfmt -c` check the way `std::format` reads them
(`{1} {0}` may reorder). The `translations_up_to_date` test (CTest) fails when `update` would
change anything, and the `I18nTest` tests check that every translation formats.
