// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

// The device's input over Wi-Fi comes twice: over TCP, where every input
// message counts as the next one, and in UDP datagrams numbered the same way,
// each with the input before it as well, so one that is lost comes with the
// next. Whichever brings an input first delivers it; TCP still brings
// everything, in order, when UDP loses more than that.

#include <array>
#include <cstdint>
#include <utility>

#include "core/link/tcp_link.hpp"

namespace spanly
{

namespace
{

constexpr size_t kInputHead = sizeof(uint32_t) + 1;    // first input, count
constexpr size_t kMessageHead = 1 + sizeof(uint16_t);  // type, length

}  // namespace

/// UDP receive thread.
void TcpLink::OnDatagram(ByteView datagram)
{
  constexpr size_t kAround = kUdpSeqSize + crypto::kTagSize;
  if (datagram.size() < kAround + kInputHead ||
      datagram.size() > kMaxUdpReceive)
  {
    return;
  }
  auto seq = LoadBig<uint64_t>(datagram.data());
  std::array<uint8_t, kMaxUdpReceive> plain{};
  size_t length = datagram.size() - kAround;
  if (!input_aead_ || !input_aead_->Open(datagram.data() + kUdpSeqSize, length,
                                         plain.data(), seq))
  {
    return;
  }
  std::scoped_lock l(input_m_);
  if (seq <= input_seq_)
  {
    return;  // a late one: its input came again since
  }
  input_seq_ = seq;
  FieldReader in(ByteView(plain.data(), length));
  uint32_t first = in.U32();
  uint32_t count = in.U8();
  for (uint32_t i = 0; i < count; ++i)
  {
    if (in.Left() < kMessageHead)
    {
      return;
    }
    uint8_t said = in.U8();
    size_t size = in.U16();
    auto type = static_cast<Msg>(said);
    if (size > in.Left() || !IsInput(type) || !Plausible(said, size))
    {
      return;
    }
    Input(first + i, {type, in.Raw(size)});
  }
}

/// Delivers input `index` if it is the next one, then any that came early
/// and now follow it; drops what was already delivered.
void TcpLink::Input(uint32_t index, const Message& m)
{
  auto ahead = static_cast<int32_t>(index - next_input_);
  if (ahead < 0)
  {
    return;
  }
  if (ahead > 0)
  {
    if (std::cmp_greater_equal(ahead, kMaxEarly))
    {
      return;  // TCP brings it
    }
    EarlyInput& early = early_[index % kMaxEarly];
    if (early.waiting)
    {
      return;
    }
    early.waiting = true;
    early.type = m.type;
    early.payload.clear();
    early.payload.Append(m.payload);
    return;
  }
  Link::HandleMessage(m);
  early_[index % kMaxEarly].waiting = false;  // if it also came early
  ++next_input_;
  for (;;)
  {
    EarlyInput& next = early_[next_input_ % kMaxEarly];
    if (!next.waiting)
    {
      return;
    }
    Link::HandleMessage({next.type, next.payload});
    next.waiting = false;
    ++next_input_;
  }
}

}  // namespace spanly
