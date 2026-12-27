// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef FUZZ_FUZZ_LINK_HPP_
#define FUZZ_FUZZ_LINK_HPP_
// A Link whose every callback is set, so fuzzed messages reach every handler.

#include <cstring>
#include <span>
#include <utility>

#include "core/link/link.hpp"
#include "core/log.hpp"

namespace spanly::fuzz
{

class FuzzLink : public Link
{
 public:
  FuzzLink()
  {
    SetLogToStderr(false);
    on_hello = [this](const Hello& h) {
      sink_ += static_cast<size_t>(static_cast<uint32_t>(h.w)) +
               static_cast<size_t>(static_cast<uint32_t>(h.h)) +
               static_cast<size_t>(static_cast<uint32_t>(h.dpi)) + h.id.size() +
               h.name.size();
    };
    on_ack = [this](uint32_t id) { sink_ += id; };
    on_touch = [this](TouchAction a, float x, float y) {
      Take(std::to_underlying(a), x, y);
    };
    on_scroll = [this](ScrollKind k, ScrollPhase p, bool l, float x, float y,
                       float dx, float dy) {
      Take(0U + std::to_underlying(k) + std::to_underlying(p) + l, x + dx,
           y + dy);
    };
    on_zoom = [this](ZoomStep d, float x, float y) {
      Take(static_cast<uint8_t>(std::to_underlying(d)), x, y);
    };
    on_pen = [this](const PenEvent& e) {
      Take(0U + std::to_underlying(e.action) + e.buttons, e.x + e.pressure,
           e.y + e.tilt_x + e.tilt_y);
    };
    on_mouse = [this](const MouseEvent& e) {
      Take(0U + std::to_underlying(e.action) + std::to_underlying(e.button),
           e.x, e.y);
    };
    on_wheel = [this](float x, float y, float dx, float dy) {
      Take(0, x + dx, y + dy);
    };
    on_key = [this](const KeyEvent& k) {
      sink_ += std::to_underlying(k.kind) + k.usage + k.pressed + k.text.size();
    };
    on_touches = [this](std::span<const Finger> fingers) {
      for (const Finger& f : fingers)
      {
        Take(0U + f.id + std::to_underlying(f.action), f.x, f.y);
      }
    };
    on_set_mode = [this](Mode m) { sink_ += std::to_underlying(m); };
    on_set_display_options = [this](Quality r, int t, int f) {
      sink_ += std::to_underlying(r) + static_cast<size_t>(t + f);
    };
    on_viewing = [this](bool v) { sink_ += v; };
    on_share_size = [this](int w, int h) {
      sink_ += static_cast<size_t>(static_cast<uint32_t>(w)) ^
               static_cast<size_t>(static_cast<uint32_t>(h));
    };
    on_share_config = [this](ByteView b) { sink_ += b.size(); };
    on_share_frame = [this](ByteView b) { sink_ += b.size(); };
    on_share_status = [this](ShareState s, bool c) {
      sink_ += std::to_underlying(s) + c;
    };
    on_share_audio = [this](ByteView b) { sink_ += b.size(); };
    on_mic_audio = [this](ByteView b) { sink_ += b.size(); };
    on_keyframe_request = [this] { ++sink_; };
  }

  void DrainAll(Reader& reader) { Drain(reader); }

 private:
  void Take(unsigned a, float x, float y)
  {
    uint32_t bits = 0;
    std::memcpy(&bits, &x, sizeof bits);
    sink_ += a + bits;
    std::memcpy(&bits, &y, sizeof bits);
    sink_ += bits;
  }

  size_t sink_ = 0;
};

}  // namespace spanly::fuzz

#endif  // FUZZ_FUZZ_LINK_HPP_
