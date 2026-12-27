// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#include "app/i18n.hpp"

#include <algorithm>
#include <cctype>
#include <string>
#include <vector>

namespace spanly
{

namespace
{

/// "pt_BR.UTF-8" -> "pt-br": lower case, '-' between parts, no encoding or
/// modifier.
std::string Normalize(std::string_view tag)
{
  std::string out;
  for (char c : tag)
  {
    if (c == '.' || c == '@')
    {
      break;
    }
    out += c == '_'
               ? '-'
               : static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  }
  return out;
}

const Catalog* Find(std::string_view code)
{
  const auto& all = Catalogs();
  auto c = std::ranges::find_if(
      all, [&](const Catalog& one) { return Normalize(one.language) == code; });
  return c != all.end() ? &*c : nullptr;
}

/// The catalog for one preferred language: exact, then Chinese by script,
/// then by language alone (de-AT -> de, pt-PT -> pt-BR).
const Catalog* Match(const std::string& tag)
{
  std::string t = Normalize(tag);
  if (t.empty())
  {
    return nullptr;
  }
  if (const Catalog* c = Find(t))
  {
    return c;
  }
  std::string language = t.substr(0, t.find('-'));
  if (language == "zh")
  {
    bool traditional = t.contains("hant") || t.ends_with("-tw") ||
                       t.ends_with("-hk") || t.ends_with("-mo");
    return Find(traditional ? "zh-hant" : "zh-hans");
  }
  if (language == "en")
  {
    return nullptr;  // English: as it is, and stop here
  }
  for (const Catalog& c : Catalogs())
  {
    std::string own = Normalize(c.language);
    if (own.substr(0, own.find('-')) == language)
    {
      return &c;
    }
  }
  return nullptr;
}

}  // namespace

const Catalog* BestCatalog(const std::vector<std::string>& preferred)
{
  for (const auto& tag : preferred)
  {
    if (Normalize(tag).starts_with("en"))
    {
      return nullptr;
    }
    if (const Catalog* c = Match(tag))
    {
      return c;
    }
  }
  return nullptr;
}

std::string Language::TrC(std::string_view context,
                          std::string_view english) const
{
  if (!catalog_)
  {
    return std::string(english);
  }
  const Translation* end = catalog_->entries + catalog_->count;
  const Translation* it = std::find_if(
      catalog_->entries, end, [context, english](const Translation& t) {
        return t.english == english && t.context == context;
      });
  return std::string(it == end || it->text.empty() ? english : it->text);
}

}  // namespace spanly
