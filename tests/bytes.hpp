// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef TESTS_BYTES_HPP_
#define TESTS_BYTES_HPP_
// What the tests keep of bytes that lie in someone else's memory.

#include "core/protocol/protocol.hpp"

namespace spanly
{

inline Bytes ToBytes(ByteView v)
{
  return {v.begin(), v.end()};
}

/// A message received, kept past its reader's next Push.
struct KeptMessage
{
  Msg type = Msg::kNop;
  Bytes payload;
};
inline KeptMessage Keep(const Message& m)
{
  return {m.type, ToBytes(m.payload)};
}

}  // namespace spanly

#endif  // TESTS_BYTES_HPP_
