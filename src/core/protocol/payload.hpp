// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef CORE_PROTOCOL_PAYLOAD_HPP_
#define CORE_PROTOCOL_PAYLOAD_HPP_
// A message's payload, field by field (docs/PROTOCOL.md): FixedBytes puts one
// together on the stack, FieldReader reads one where it lies. A layout is the
// order of the calls, so no field's offset is written anywhere.

#include <algorithm>
#include <bit>
#include <cmath>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <type_traits>

#include "core/big_endian.hpp"
#include "core/inplace_vector.hpp"

namespace spanly
{

/// Largest magnitude of a float in a device's input. Positions are fractions
/// of its screen, deltas a few screens or wheel notches, tilt in degrees:
/// anything past this is a broken or hostile device.
constexpr float kMaxInputValue = 1000;

/// An enum class that travels as one byte.
template <class E>
concept ByteEnum = std::is_enum_v<E> && sizeof(E) == 1;
/// One read from the network too: its Known(E) says whether a value is one of
/// its enumerators. That is a switch over all of them with no default, so the
/// compiler points at it when one is added.
template <class E>
concept WireChoice = ByteEnum<E> && requires(E e) {
  { Known(e) } -> std::same_as<bool>;
};

/// At most `kCapacity` bytes, in the object itself. Each call adds one field,
/// big-endian.
template <size_t kCapacity>
class FixedBytes : public InplaceVector<uint8_t, kCapacity>
{
 public:
  FixedBytes& U8(uint8_t v)
  {
    this->push_back(v);
    return *this;
  }
  template <ByteEnum E>
  FixedBytes& U8(E v)
  {
    return U8(static_cast<uint8_t>(v));
  }
  FixedBytes& U16(uint16_t v) { return Number(v); }
  FixedBytes& U32(uint32_t v) { return Number(v); }
  FixedBytes& F32(float v) { return Number(std::bit_cast<uint32_t>(v)); }
  /// Bytes as they are: an ID, a name, a nonce.
  FixedBytes& Raw(std::span<const uint8_t> bytes)
  {
    this->Append(bytes);
    return *this;
  }

 private:
  template <class T>
  FixedBytes& Number(T v)
  {
    StoreBig(this->Extend(sizeof v), v);
    return *this;
  }
};

/// Reads a payload's fields in order. The caller has checked that it is long
/// enough for them (Plausible, or Left).
class FieldReader
{
 public:
  explicit FieldReader(std::span<const uint8_t> payload)
      : at_(payload.data()), end_(payload.data() + payload.size())
  {}

  uint8_t U8() { return *at_++; }
  /// The choice that the next byte stands for; none if it is none of E's: what
  /// comes over the network is looked at before it becomes an enum.
  template <WireChoice E>
  std::optional<E> Choice()
  {
    auto value = static_cast<E>(U8());
    return Known(value) ? std::optional(value) : std::nullopt;
  }
  uint16_t U16() { return Number<uint16_t>(); }
  uint32_t U32() { return Number<uint32_t>(); }
  /// A float in a device's input: NaN as 0 and the rest within
  /// ±kMaxInputValue, so that each system can turn it into pixels and wheel
  /// steps without overflowing an integer.
  float Input()
  {
    auto f = std::bit_cast<float>(U32());
    if (std::isnan(f))
    {
      return 0;
    }
    return std::clamp(f, -kMaxInputValue, kMaxInputValue);
  }
  std::span<const uint8_t> Raw(size_t n)
  {
    std::span<const uint8_t> bytes(at_, n);
    at_ += n;
    return bytes;
  }
  /// The bytes not read yet, and all of them at once.
  size_t Left() const { return static_cast<size_t>(end_ - at_); }
  std::span<const uint8_t> Rest() { return Raw(Left()); }

 private:
  template <class T>
  T Number()
  {
    T v = LoadBig<T>(at_);
    at_ += sizeof v;
    return v;
  }

  const uint8_t* at_;
  const uint8_t* end_;
};

}  // namespace spanly

#endif  // CORE_PROTOCOL_PAYLOAD_HPP_
