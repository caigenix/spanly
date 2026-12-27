// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef CORE_ENV_HPP_
#define CORE_ENV_HPP_
// Environment variables. Spanly never changes its own environment, so reading
// it from any thread is safe (getenv is only unsafe next to setenv/putenv).

#include <cstdlib>
#include <optional>
#include <string>

namespace spanly
{

/// The variable's value, or nothing if it isn't set or is empty.
inline std::optional<std::string> Env(const char* name)
{
#ifdef _WIN32
  char* v = nullptr;
  size_t size = 0;
  if (_dupenv_s(&v, &size, name) != 0 || !v)
  {
    return std::nullopt;
  }
  std::string value(v);
  // _dupenv_s allocates with malloc.
  // NOLINTNEXTLINE(cppcoreguidelines-no-malloc)
  std::free(v);
  if (value.empty())
  {
    return std::nullopt;
  }
  return value;
#else
  // Safe: see above.
  // NOLINTNEXTLINE(concurrency-mt-unsafe)
  const char* v = std::getenv(name);
  if (!v || *v == '\0')
  {
    return std::nullopt;
  }
  return std::string(v);
#endif
}

}  // namespace spanly

#endif  // CORE_ENV_HPP_
