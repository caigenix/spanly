// Copyright 2026 The Spanly Authors
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef SRC_APP_TRANSLATIONS_LANGUAGES_HPP_
#define SRC_APP_TRANSLATIONS_LANGUAGES_HPP_
// Each language's translations, one file each in this folder, by its English
// (app/i18n.hpp). Each file is made from a list of translations by
// scripts/make-translation.py, so the English matches the code exactly.

#include "app/i18n.hpp"

namespace spanly::translations {

extern const Catalog kDe;      // German
extern const Catalog kEs;      // Spanish
extern const Catalog kFr;      // French
extern const Catalog kIt;      // Italian
extern const Catalog kJa;      // Japanese
extern const Catalog kKo;      // Korean
extern const Catalog kPtBr;    // Portuguese (Brazil)
extern const Catalog kRu;      // Russian
extern const Catalog kZhHans;  // Chinese (Simplified)
extern const Catalog kZhHant;  // Chinese (Traditional)

}  // namespace spanly::translations

#endif  // SRC_APP_TRANSLATIONS_LANGUAGES_HPP_
