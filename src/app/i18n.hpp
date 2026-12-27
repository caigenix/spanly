// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef APP_I18N_HPP_
#define APP_I18N_HPP_
// The menu and messages in the user's language. Each text is looked up by its
// English, which is also what shows when there is no translation. Translators
// edit po/<language>.po, which the build makes into tables of Translation, and
// cmake -P cmake/Translations.cmake update adds new English to the .po files.
// Texts with {} placeholders go through Trf, which fills them in after
// translating (a translation keeps the same placeholders, in any order it
// needs: {0}, {1}). When the same English means two things, TrC tells them
// apart by a context. A comment starting TRANSLATORS: on the lines just above
// a call goes to translators with its text. Logs stay in English.

#include <format>
#include <string>
#include <string_view>
#include <vector>

namespace spanly
{

/// One translated text: the English, its translation, and the context it is
/// for (empty but for TrC's texts).
struct Translation
{
  std::string_view english;
  std::string_view text;
  // Not redundant: with it, the tables' two-field entries leave it out without
  // a -Wmissing-field-initializers warning (GCC and Clang).
  // NOLINTNEXTLINE(readability-redundant-member-init)
  std::string_view context = {};
};

/// A language's translations, by its code ("de", "pt-BR", "zh-Hans", ...).
struct Catalog
{
  const char* language;  // not string_view: made before main(), can't throw
  const Translation* entries;
  size_t count;
};

/// Every language Spanly has: one per po/*.po (made by the build).
const std::vector<Catalog>& Catalogs();

/// The catalog that best matches a list of preferred languages (BCP 47, e.g.
/// "pt-BR", "zh-Hant-TW", "de_DE.UTF-8"), or none: English.
const Catalog* BestCatalog(const std::vector<std::string>& preferred);

/// The language Spanly's texts are in: App picks it once and hands it to
/// whatever shows a text. A pointer in size, so each keeps its own copy.
class Language
{
 public:
  /// English, or `catalog`'s language.
  explicit Language(const Catalog* catalog = nullptr) : catalog_(catalog) {}

  /// `english` in this language, or as it is.
  std::string Tr(std::string_view english) const { return TrC({}, english); }

  /// Tr for one of several uses of the same English, which translators see
  /// apart: `context` says which (e.g. resolution or text size for Automatic,
  /// so each can agree with its own noun). The literals stay at the call, where
  /// cmake/Translations.cmake finds them.
  std::string TrC(std::string_view context, std::string_view english) const;

  /// Tr, then the placeholders filled in.
  template <class... Args>
  std::string Trf(std::string_view english, const Args&... args) const
  {
    return std::vformat(Tr(english), std::make_format_args(args...));
  }

 private:
  const Catalog* catalog_;  // one of Catalogs(), which are always there
};

}  // namespace spanly

#endif  // APP_I18N_HPP_
