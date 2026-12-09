// Copyright 2026 The Spanly Authors
// SPDX-License-Identifier: GPL-3.0-or-later

// The languages Spanly's menu and messages come in, besides English. Each
// language's file lists its translations by their English (app/i18n.hpp).
#include <vector>

#include "app/i18n.hpp"
#include "app/translations/languages.hpp"

namespace spanly {

const std::vector<Catalog>& Catalogs() {
  using namespace translations;  // NOLINT(build/namespaces): the list only
  static const std::vector<Catalog> kCatalogs = {
      kDe, kEs, kFr, kIt, kJa, kKo, kPtBr, kRu, kZhHans, kZhHant};
  return kCatalogs;
}

}  // namespace spanly
