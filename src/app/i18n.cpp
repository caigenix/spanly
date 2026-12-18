// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#include "app/i18n.hpp"

#include <algorithm>
#include <atomic>
#include <cctype>
#include <string>
#include <vector>

namespace spanly {

namespace {

// English until main() sets the user's language.
// NOLINTNEXTLINE(cppcoreguidelines-avoid-non-const-global-variables)
std::atomic<const Catalog*> g_catalog{nullptr};

/// "pt_BR.UTF-8" -> "pt-br": lower case, '-' between parts, no encoding or
/// modifier.
std::string Normalize(std::string_view tag) {
  std::string out;
  for (char c : tag) {
    if (c == '.' || c == '@') break;
    out += c == '_'
               ? '-'
               : static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  }
  return out;
}

const Catalog* Find(std::string_view code) {
  const auto& all = Catalogs();
  auto c = std::ranges::find_if(
      all, [&](const Catalog& c) { return Normalize(c.language) == code; });
  return c != all.end() ? &*c : nullptr;
}

/// The catalog for one preferred language: exact, then Chinese by script,
/// then by language alone (de-AT -> de, pt-PT -> pt-BR).
const Catalog* Match(const std::string& tag) {
  std::string t = Normalize(tag);
  if (t.empty()) return nullptr;
  if (const Catalog* c = Find(t)) return c;
  std::string language = t.substr(0, t.find('-'));
  if (language == "zh") {
    bool traditional = t.contains("hant") || t.ends_with("-tw") ||
                       t.ends_with("-hk") || t.ends_with("-mo");
    return Find(traditional ? "zh-hant" : "zh-hans");
  }
  if (language == "en") return nullptr;  // English: as it is, and stop here
  for (const Catalog& c : Catalogs()) {
    std::string own = Normalize(c.language);
    if (own.substr(0, own.find('-')) == language) return &c;
  }
  return nullptr;
}

}  // namespace

const Catalog* BestCatalog(const std::vector<std::string>& preferred) {
  for (const auto& tag : preferred) {
    if (Normalize(tag).starts_with("en")) return nullptr;
    if (const Catalog* c = Match(tag)) return c;
  }
  return nullptr;
}

void SetLanguage(std::string_view code) {
  g_catalog = code.empty() ? nullptr : Match(std::string(code));
}

void SetLanguages(const std::vector<std::string>& preferred) {
  g_catalog = BestCatalog(preferred);
}

std::string Tr(std::string_view english) { return TrC({}, english); }

std::string TrC(std::string_view context, std::string_view english) {
  const Catalog* c = g_catalog.load();
  if (!c) return std::string(english);
  const Translation* end = c->entries + c->count;
  const Translation* it =
      std::find_if(c->entries, end, [context, english](const Translation& t) {
        return t.english == english && t.context == context;
      });
  return std::string(it == end || it->text.empty() ? english : it->text);
}

}  // namespace spanly
