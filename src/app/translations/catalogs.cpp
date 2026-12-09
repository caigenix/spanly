// Copyright 2026 The Spanly Authors
// SPDX-License-Identifier: GPL-3.0-or-later

// The languages Spanly's menu and messages come in, besides English. Each
// language's file lists its translations by their English (app/i18n.hpp).
#include <vector>

#include "app/i18n.hpp"
#include "app/translations/languages.hpp"

namespace spanly {

const std::vector<Catalog>& Catalogs() {
  namespace t = translations;
  static const std::vector<Catalog> kCatalogs = {
      t::kDe, t::kEs,   t::kFr, t::kIt,      t::kJa,
      t::kKo, t::kPtBr, t::kRu, t::kZhHans, t::kZhHant};
  return kCatalogs;
}

}  // namespace spanly
