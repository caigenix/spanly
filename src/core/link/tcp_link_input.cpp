// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

// The device's input over Wi-Fi comes twice: over TCP, where every input
// message counts as the next one, and in UDP datagrams numbered the same way,
// each with the input before it as well, so one that is lost comes with the
// next. Whichever brings an input first delivers it; TCP still brings
// everything, in order, when UDP loses more than that.

#include <cstdint>
#include <numeric>
#include <optional>
#include <utility>

#include "core/link/tcp_link.hpp"

namespace spanly {

namespace {

constexpr size_t kInputHead = 5;    // first input u32, count u8
constexpr size_t kMessageHead = 3;  // type u8, length u16
constexpr size_t kMaxEarly = 64;

}  // namespace

/// UDP receive thread.
void TcpLink::InputDatagram(ByteView datagram) {
  if (datagram.size() < 8 + crypto::kTagSize + kInputHead) return;
  uint64_t seq =
      std::accumulate(datagram.begin(), datagram.begin() + 8, uint64_t{0},
                      [](uint64_t v, uint8_t b) { return (v << 8U) | b; });
  std::optional<Bytes> plain =
      crypto::Open(datagram.subspan(8), input_key_, seq);
  if (!plain || plain->size() < kInputHead) return;
  const Bytes& p = *plain;
  std::scoped_lock l(input_m_);
  if (seq <= input_seq_) return;  // a late one: its input came again since
  input_seq_ = seq;
  uint32_t first = U32At(p, 0);
  size_t count = p[4];
  size_t off = kInputHead;
  for (size_t i = 0; i < count; ++i) {
    if (off + kMessageHead > p.size()) return;
    uint8_t type = p[off];
    size_t length = (static_cast<size_t>(p[off + 1]) << 8U) | p[off + 2];
    off += kMessageHead;
    if (off + length > p.size() || !IsInput(type) || !Plausible(type, length)) {
      return;
    }
    Message m{type, Bytes(p.begin() + static_cast<ptrdiff_t>(off),
                          p.begin() + static_cast<ptrdiff_t>(off + length))};
    off += length;
    Input(first + static_cast<uint32_t>(i), m);
  }
}

/// Delivers input `index` if it is the next one, then any that came early
/// and now follow it; drops what was already delivered.
void TcpLink::Input(uint32_t index, const Message& m) {
  auto ahead = static_cast<int32_t>(index - next_input_);
  if (ahead < 0) return;
  if (ahead > 0) {
    if (early_.size() < kMaxEarly) early_.emplace(index, m);
    return;
  }
  Link::HandleMessage(m);
  early_.erase(index);  // if it also came early by the other path
  ++next_input_;
  for (auto it = early_.find(next_input_); it != early_.end();
       it = early_.find(next_input_)) {
    Link::HandleMessage(it->second);
    early_.erase(it);
    ++next_input_;
  }
}

}  // namespace spanly
