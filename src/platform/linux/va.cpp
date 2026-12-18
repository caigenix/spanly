// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#include "platform/linux/va.hpp"

#include <algorithm>
#include <array>
#include <cstdlib>
#include <mutex>

#include "core/env.hpp"

namespace spanly::platform::va {

namespace {
// The VA display, shared by the capture and encoder pipelines.
// NOLINTNEXTLINE(cppcoreguidelines-avoid-non-const-global-variables)
std::mutex g_lock;
// NOLINTNEXTLINE(cppcoreguidelines-avoid-non-const-global-variables)
GstContext* g_context = nullptr;

/// Made, not just listed: the registry can list an element whose plugin no
/// longer loads.
bool Has(const char* element) {
  GstElement* e = gst_element_factory_make(element, nullptr);
  if (e) gst_object_unref(e);
  return e != nullptr;
}
}  // namespace

bool Available() {
  gst_init(nullptr, nullptr);
  return !Env("SPANLY_NO_VA") && Has("vapostproc") && EncoderName() != nullptr;
}

const char* EncoderName(bool hevc) {
  static constexpr std::array kH264 = {"vah264lpenc", "vah264enc"};
  static constexpr std::array kHevc = {"vah265lpenc", "vah265enc"};
  const auto& names = hevc ? kHevc : kH264;
  const auto* it = std::ranges::find_if(names, Has);
  return it == names.end() ? nullptr : *it;
}

void SetDisplayContext(GstContext* context) {
  std::scoped_lock l(g_lock);
  if (g_context) gst_context_unref(g_context);
  g_context = context ? gst_context_ref(context) : nullptr;
}

GstContext* DisplayContext() {
  std::scoped_lock l(g_lock);
  return g_context ? gst_context_ref(g_context) : nullptr;
}

}  // namespace spanly::platform::va
