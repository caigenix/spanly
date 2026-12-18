// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#include "core/fec.hpp"

#include <algorithm>
#include <cmath>
#include <utility>

namespace spanly::fec {
namespace {

struct Tables {
  std::array<uint8_t, 512> exp{};
  std::array<uint8_t, 256> log{};
  /// mul[a][b] = a * b: one lookup per byte when making parity.
  std::array<std::array<uint8_t, 256>, 256> mul{};
  Tables() {
    unsigned x = 1;
    for (unsigned i = 0; i < 255; ++i) {
      exp[i] = static_cast<uint8_t>(x);
      exp[i + 255] = static_cast<uint8_t>(x);
      log[x] = static_cast<uint8_t>(i);
      x <<= 1U;
      if ((x & 0x100U) != 0) x ^= 0x11DU;
    }
    for (unsigned a = 1; a < 256; ++a) {
      for (unsigned b = 1; b < 256; ++b) {
        mul[a][b] = exp[log[a] + log[b]];
      }
    }
  }
};

const Tables& T() {
  static const Tables kTables;
  return kTables;
}

}  // namespace

uint8_t Mul(uint8_t a, uint8_t b) { return T().mul[a][b]; }

uint8_t Inv(uint8_t a) {
  const Tables& t = T();
  return t.exp[255 - t.log[a]];
}

uint8_t Coefficient(size_t k, size_t j, size_t i) {
  return Inv(static_cast<uint8_t>(i ^ (k + j)));
}

void MulAdd(uint8_t* dst, const uint8_t* src, size_t n, uint8_t c) {
  if (c == 0) return;
  if (c == 1) {
    for (size_t x = 0; x < n; ++x) dst[x] ^= src[x];
    return;
  }
  const auto& row = T().mul[c];
  for (size_t x = 0; x < n; ++x) dst[x] ^= row[src[x]];
}

void MulTo(uint8_t* dst, const uint8_t* src, size_t n, uint8_t c) {
  const auto& row = T().mul[c];
  std::transform(src, src + n, dst, [&row](uint8_t v) { return row[v]; });
}

Layout::Layout(size_t length, size_t shard)
    : length(length),
      shard(shard),
      shards(std::max<size_t>(1, (length + shard - 1) / shard)),
      blocks((shards + kMaxBlockData - 1) / kMaxBlockData) {}

size_t Layout::BlockStart(size_t b) const {
  size_t base = shards / blocks, extra = shards % blocks;
  return (b * base) + std::min(b, extra);
}

size_t Layout::BlockData(size_t b) const {
  size_t base = shards / blocks, extra = shards % blocks;
  return base + (b < extra ? 1 : 0);
}

size_t Layout::ShardLength(size_t g) const {
  size_t off = g * shard;
  return off >= length ? 0 : std::min(shard, length - off);
}

size_t ParityCount(size_t k, double overhead) {
  // The small allowance keeps 20 * 0.15 at 3, not 4 from rounding.
  auto m = static_cast<size_t>(
      std::ceil((static_cast<double>(k) * overhead) - 1e-9));
  return std::clamp<size_t>(m, 1, std::min(kMaxParity, 256 - k));
}

bool Recover(std::span<uint8_t* const> shards, std::span<const bool> present,
             size_t k, size_t length) {
  size_t m = shards.size() - k;
  std::array<uint8_t, kMaxBlockData> lost{}, used{};
  size_t e = 0;
  for (size_t i = 0; i < k; ++i) {
    if (!present[i]) lost[e++] = static_cast<uint8_t>(i);
  }
  if (e == 0) return true;
  size_t found = 0;
  for (size_t j = 0; j < m && found < e; ++j) {
    if (present[k + j]) used[found++] = static_cast<uint8_t>(j);
  }
  if (found < e) return false;

  // What each parity used holds of the lost shards alone: take out the rest.
  for (size_t r = 0; r < e; ++r) {
    uint8_t* s = shards[k + used[r]];
    for (size_t i = 0; i < k; ++i) {
      if (present[i]) MulAdd(s, shards[i], length, Coefficient(k, used[r], i));
    }
  }

  // Invert the e x e part of the matrix that maps lost shards to those sums.
  uint8_t a[kMaxBlockData][2 * kMaxBlockData];
  for (size_t r = 0; r < e; ++r) {
    for (size_t c = 0; c < e; ++c) {
      a[r][c] = Coefficient(k, used[r], lost[c]);
      a[r][e + c] = r == c ? 1 : 0;
    }
  }
  for (size_t c = 0; c < e; ++c) {
    size_t p = c;
    while (p < e && a[p][c] == 0) ++p;
    if (p == e) return false;  // can't happen: Cauchy parts invert
    if (p != c) {
      for (size_t x = 0; x < 2 * e; ++x) std::swap(a[p][x], a[c][x]);
    }
    uint8_t inv = Inv(a[c][c]);
    for (size_t x = 0; x < 2 * e; ++x) a[c][x] = Mul(a[c][x], inv);
    for (size_t r = 0; r < e; ++r) {
      uint8_t f = a[r][c];
      if (r == c || f == 0) continue;
      for (size_t x = 0; x < 2 * e; ++x) a[r][x] ^= Mul(f, a[c][x]);
    }
  }

  for (size_t r = 0; r < e; ++r) {
    uint8_t* d = shards[lost[r]];
    std::fill_n(d, length, uint8_t{0});
    for (size_t c = 0; c < e; ++c) {
      MulAdd(d, shards[k + used[c]], length, a[r][e + c]);
    }
  }
  return true;
}

void FecOverhead::OnLoss(Clock::time_point now) {
  Current(now);
  overhead_ = std::min(kMaxOverhead, overhead_ + kLossStep);
  since_ = now;
}

double FecOverhead::Current(Clock::time_point now) {
  if (overhead_ <= kBaseOverhead) {
    since_ = now;
    return overhead_;
  }
  auto steps = (now - since_) / kCalmStep;
  if (steps > 0) {
    overhead_ = std::max(kBaseOverhead,
                         overhead_ - (kCalmDrop * static_cast<double>(steps)));
    since_ += steps * kCalmStep;
  }
  return overhead_;
}

}  // namespace spanly::fec
