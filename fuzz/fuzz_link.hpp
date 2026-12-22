// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef FUZZ_FUZZ_LINK_HPP_
#define FUZZ_FUZZ_LINK_HPP_
// A Link whose every callback is set, so fuzzed messages reach every handler.

#include <cstring>
#include <vector>

#include "core/link/link.hpp"
#include "core/log.hpp"

namespace spanly::fuzz {

class FuzzLink : public Link {
 public:
  FuzzLink() {
    SetLogToStderr(false);
    on_hello = [this](const Hello& h) {
      sink_ += static_cast<size_t>(static_cast<uint32_t>(h.w)) +
               static_cast<size_t>(static_cast<uint32_t>(h.h)) +
               static_cast<size_t>(static_cast<uint32_t>(h.dpi)) + h.id.size() +
               h.name.size();
    };
    on_ack = [this](uint32_t id) { sink_ += id; };
    on_touch = [this](uint8_t a, float x, float y) { Take(a, x, y); };
    on_scroll = [this](uint8_t k, uint8_t p, bool l, float x, float y, float dx,
                       float dy) {
      Take(static_cast<unsigned>(k) + p + l, x + dx, y + dy);
    };
    on_zoom = [this](int8_t d, float x, float y) {
      Take(static_cast<uint8_t>(d), x, y);
    };
    on_pen = [this](const PenEvent& e) {
      Take(e.action + e.buttons, e.x + e.pressure, e.y + e.tilt_x + e.tilt_y);
    };
    on_mouse = [this](const MouseEvent& e) {
      Take(e.action + e.button, e.x, e.y);
    };
    on_wheel = [this](float x, float y, float dx, float dy) {
      Take(0, x + dx, y + dy);
    };
    on_key = [this](const KeyEvent& k) {
      sink_ += k.kind + k.usage + k.pressed + k.text.size();
    };
    on_touches = [this](const std::vector<Finger>& fingers) {
      for (const Finger& f : fingers) Take(f.id + f.action, f.x, f.y);
    };
    on_set_mode = [this](uint8_t m) { sink_ += m; };
    on_set_display_options = [this](uint8_t r, int t, int f) {
      sink_ += r + static_cast<size_t>(t + f);
    };
    on_viewing = [this](bool v) { sink_ += v; };
    on_share_size = [this](int w, int h) {
      sink_ += static_cast<size_t>(static_cast<uint32_t>(w)) ^
               static_cast<size_t>(static_cast<uint32_t>(h));
    };
    on_share_config = [this](const Bytes& b) { sink_ += b.size(); };
    on_share_frame = [this](const Bytes& b) { sink_ += b.size(); };
    on_share_status = [this](uint8_t s, bool c) { sink_ += s + c; };
    on_share_audio = [this](const Bytes& b) { sink_ += b.size(); };
    on_mic_audio = [this](const Bytes& b) { sink_ += b.size(); };
    on_keyframe_request = [this] { ++sink_; };
  }

  void DrainAll(Reader& reader) { Drain(reader); }

 private:
  void Take(unsigned a, float x, float y) {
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
