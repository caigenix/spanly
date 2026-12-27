// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef TESTS_UDP_ENDPOINT_HPP_
#define TESTS_UDP_ENDPOINT_HPP_
// The UDP endpoint the tests' links are given: one for them all, as its port
// takes only one.

#include "core/link/udp_video.hpp"

namespace spanly
{

inline UdpEndpoint& TestUdp()
{
  // One per process: see above.
  static UdpEndpoint& endpoint = UdpEndpoint::Open(true);
  return endpoint;
}

}  // namespace spanly

#endif  // TESTS_UDP_ENDPOINT_HPP_
