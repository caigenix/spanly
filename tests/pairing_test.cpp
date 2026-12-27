// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

// Pairing: P-256 key agreement as Java does it, the code both screens show,
// the host's side of pairing by code against the device's (played here), and
// the list of paired devices.
#include <gtest/gtest.h>

#include <array>
#include <future>
#include <string>
#include <thread>
#include <utility>

#include "core/discovery/beacon.hpp"
#include "core/security/code_pairing.hpp"
#include "core/security/paired.hpp"
#include "tests/bytes.hpp"

namespace spanly
{
namespace
{

// The same vectors are checked by the Android app (CodePairingTest); the keys
// and their shared secret came from OpenSSL.
constexpr const char* kKey1 =
    "3059301306072a8648ce3d020106082a8648ce3d03010703420004515c3d6eb9e396b904d3"
    "feca7f54fdcd0cc1e997bf375dca515ad0a6c3b4035f4536be3a50f318fbf9a5475902a221"
    "502bef0d57e08c53b2cc0a56f17d9f9354";
constexpr const char* kKey2 =
    "3059301306072a8648ce3d020106082a8648ce3d030107034200041f140146bfb1b251f84f"
    "4ddbe0d4cdcfd77afd984a9520e35794021f8312bb9eec995a08b1fa7704df3dcc0b50a966"
    "5263fb7711f95f9f8a449c5096e47c892b";
constexpr const char* kShared =
    "4fe243908f378aa1c2a69538822e6ed908c3225d8692575507c649901245150a";

Bytes Unhex(std::string_view s)
{
  Bytes out;
  for (size_t i = 0; i + 1 < s.size(); i += 2)
  {
    out.push_back(static_cast<uint8_t>(
        std::stoi(std::string(s.substr(i, 2)), nullptr, 16)));
  }
  return out;
}

Bytes Counting(uint8_t from, uint8_t to)
{
  Bytes b;
  for (unsigned v = from; v < to; ++v)
  {
    b.push_back(static_cast<uint8_t>(v));
  }
  return b;
}

TEST(EcKeyTest, EncodesAndAgreesAsOpenSslDoes)
{
  auto k1 = crypto::EcKey::FromPrivate(Counting(0x01, 0x21));
  auto k2 = crypto::EcKey::FromPrivate(Counting(0x21, 0x41));
  ASSERT_TRUE(k1 && k2);
  EXPECT_EQ(ToHex(k1->PublicKey()), kKey1);
  EXPECT_EQ(ToHex(k2->PublicKey()), kKey2);
  auto s1 = k1->Agree(Unhex(kKey2));
  auto s2 = k2->Agree(Unhex(kKey1));
  ASSERT_TRUE(s1 && s2);
  EXPECT_EQ(ToHex(*s1), kShared);
  EXPECT_EQ(ToHex(*s2), kShared);
}

TEST(EcKeyTest, NewKeysAgreeAndBadKeysAreRefused)
{
  crypto::EcKey a;
  crypto::EcKey b;
  EXPECT_EQ(a.PublicKey().size(), 91U);
  EXPECT_NE(a.PublicKey(), b.PublicKey());
  EXPECT_EQ(a.Agree(b.PublicKey()), b.Agree(a.PublicKey()));
  Bytes off_curve = Unhex(kKey1);
  off_curve.back() ^= 1U;
  EXPECT_FALSE(a.Agree(off_curve).has_value());
  EXPECT_FALSE(a.Agree(ByteView(Unhex(kKey1)).first(90)).has_value());
  EXPECT_FALSE(crypto::EcKey::FromPrivate(Bytes(32, 0)).has_value());
}

TEST(CodePairingTest, CodeAndCommitmentMatchTheAndroidApp)
{
  pairing::Peer viewer{Bytes(16, 1), "Tab"};
  pairing::Peer host{Bytes(16, 2), "Studio"};
  Bytes vn = Counting(0x50, 0x60);
  Bytes hn = Counting(0x60, 0x70);
  EXPECT_EQ(pairing::Code(Unhex(kKey1), Unhex(kKey2), vn, hn, viewer, host),
            "414365");
  EXPECT_EQ(ToHex(pairing::Commitment(Unhex(kKey2), hn)),
            "66d06111ea7e173c072a7e070420717acd4a2df764beb28fa9f525294ed10ffc");
  EXPECT_EQ(ToHex(crypto::PairingKey(Unhex(kShared),
                                     ByteView(vn).first<crypto::kNonceSize>(),
                                     ByteView(hn).first<crypto::kNonceSize>())),
            "88ae97e90eaf9e0a47bb6fa56d79eae324d152137f51ccc83b80e6ea34f4a737");
  // Any part changed: another code.
  EXPECT_NE(pairing::Code(Unhex(kKey2), Unhex(kKey1), vn, hn, viewer, host),
            "414365");
  EXPECT_NE(pairing::Code(Unhex(kKey1), Unhex(kKey2), vn, hn, viewer,
                          {host.id, "Studio 2"}),
            "414365");
}

bool ReadExactly(const net::Socket& s, uint8_t* out, size_t n)
{
  for (size_t got = 0; got < n;)
  {
    int64_t r = net::Receive(s, out + got, n - got);
    if (r <= 0)
    {
      return false;
    }
    got += static_cast<size_t>(r);
  }
  return true;
}

struct ViewerSaw
{
  std::string code;
  std::string host_name;
  std::optional<Bytes> secret;
};

/// The device's side (the Android app's CodePairing.Viewer).
std::optional<ViewerSaw> PlayViewer(const net::Socket& s, bool accept)
{
  crypto::EcKey key;
  auto own = key.PublicKey();
  pairing::Peer self{Bytes(16, 1), "Tab"};
  Bytes hello{static_cast<uint8_t>(own.size() >> 8U),
              static_cast<uint8_t>(own.size())};
  hello.insert(hello.end(), own.begin(), own.end());
  hello.insert(hello.end(), self.id.begin(), self.id.end());
  hello.push_back(static_cast<uint8_t>(self.name.size()));
  hello.insert(hello.end(), self.name.begin(), self.name.end());
  crypto::Digest promised{};
  auto nonce = crypto::Random<crypto::kNonceSize>();
  if (!net::SendAll(s, hello) || !ReadExactly(s, promised.data(), 32) ||
      !net::SendAll(s, nonce))
  {
    return std::nullopt;
  }
  std::array<uint8_t, 2> len{};
  if (!ReadExactly(s, len.data(), 2))
  {
    return std::nullopt;
  }
  Bytes host_key((static_cast<size_t>(len[0]) << 8U) | len[1]);
  crypto::SessionNonce host_nonce{};
  Bytes host_id(16);
  uint8_t name_len = 0;
  if (!ReadExactly(s, host_key.data(), host_key.size()) ||
      !ReadExactly(s, host_nonce.data(), 16) ||
      !ReadExactly(s, host_id.data(), 16) || !ReadExactly(s, &name_len, 1))
  {
    return std::nullopt;
  }
  std::string host_name(name_len, '\0');
  if (!ReadExactly(s, reinterpret_cast<uint8_t*>(host_name.data()), name_len) ||
      pairing::Commitment(host_key, host_nonce) != promised)
  {
    return std::nullopt;
  }
  auto shared = key.Agree(host_key);
  if (!shared)
  {
    return std::nullopt;
  }
  crypto::Key k = crypto::PairingKey(*shared, nonce, host_nonce);
  ViewerSaw saw{pairing::Code(own, host_key, nonce, host_nonce, self,
                              {host_id, host_name}),
                host_name,
                {}};
  if (!net::SendAll(s, Bytes{static_cast<uint8_t>(accept ? 1 : 0)}))
  {
    return std::nullopt;
  }
  uint8_t result = 0;
  if (!ReadExactly(s, &result, 1))
  {
    return std::nullopt;
  }
  if (result == 1)
  {
    Bytes sealed(48);
    if (!ReadExactly(s, sealed.data(), sealed.size()))
    {
      return std::nullopt;
    }
    saw.secret = crypto::Open(sealed, k, 0);
  }
  return saw;
}

struct Exchange
{
  std::optional<pairing::Agreement> host;
  std::optional<ViewerSaw> viewer;
};

Exchange Pair(bool viewer_accepts, bool host_accepts, const Bytes& secret)
{
  net::Socket listener = net::ListenTcp(0, true);
  net::Socket device = net::ConnectLoopback(net::LocalPort(listener));
  net::Socket host = net::Accept(listener, 2000);
  net::SetReceiveTimeout(device, 5000);
  net::SetReceiveTimeout(host, 5000);
  auto viewer = std::async(std::launch::async,
                           [&] { return PlayViewer(device, viewer_accepts); });
  pairing::Host side(host, {Bytes(16, 2), "Studio"});
  Exchange out;
  out.host = side.Start();
  bool viewer_said = side.ViewerAnswer();
  side.Finish(viewer_said && host_accepts ? std::optional(secret)
                                          : std::nullopt);
  out.viewer = viewer.get();
  return out;
}

TEST(CodePairingTest, BothSeeTheSameCodeAndTheSecretArrives)
{
  Bytes secret = ToBytes(crypto::Random<32>());
  Exchange e = Pair(true, true, secret);
  ASSERT_TRUE(e.host && e.viewer);
  EXPECT_EQ(e.host->code.size(), 6U);
  EXPECT_EQ(e.host->code, e.viewer->code);
  EXPECT_EQ(e.host->peer.name, "Tab");
  EXPECT_EQ(e.host->peer.id, Bytes(16, 1));
  EXPECT_EQ(e.viewer->host_name, "Studio");
  EXPECT_EQ(e.viewer->secret, secret);
}

TEST(CodePairingTest, NoSecretUnlessBothAgree)
{
  Bytes secret = ToBytes(crypto::Random<32>());
  Exchange host_no = Pair(true, false, secret);
  ASSERT_TRUE(host_no.viewer);
  EXPECT_FALSE(host_no.viewer->secret.has_value());
  Exchange viewer_no = Pair(false, true, secret);
  ASSERT_TRUE(viewer_no.viewer);
  EXPECT_FALSE(viewer_no.viewer->secret.has_value());
}

TEST(CodePairingTest, AnAbsurdKeyLengthEndsIt)
{
  net::Socket listener = net::ListenTcp(0, true);
  net::Socket device = net::ConnectLoopback(net::LocalPort(listener));
  net::Socket host = net::Accept(listener, 2000);
  net::SetReceiveTimeout(host, 2000);
  ASSERT_TRUE(net::SendAll(device, Bytes{0xFF, 0xFF}));
  pairing::Host side(host, {Bytes(16, 2), "Studio"});
  EXPECT_FALSE(side.Start().has_value());
}

TEST(BeaconTest, SaysWhenOpenToPairing)
{
  Bytes id(16, 7);
  Bytes p = Beacon::PairingPacket("studio", id);
  EXPECT_EQ(std::string(p.begin(), p.begin() + 4), "SPB3");
  EXPECT_EQ(Bytes(p.begin() + 4, p.begin() + 20), id);
  EXPECT_EQ(std::string(p.begin() + 20, p.end()), "studio");
}

// MARK: The list of paired devices

constexpr const char* kTab = "0101010101010101010101010101010a";
constexpr const char* kPhone = "0202020202020202020202020202020b";

TEST(PairedDevicesTest, PairsKeepsAndForgetsEachDeviceOnItsOwn)
{
  std::string saved;
  PairedDevices list("", [&](const std::string& s) { saved = s; });
  Bytes tab = list.Pair(kTab, "Tab", "SERIAL1", false);
  Bytes phone = list.Pair(kPhone, "Phone", "", true);
  EXPECT_EQ(tab.size(), 32U);
  EXPECT_NE(tab, phone);
  EXPECT_EQ(list.SecretFor(kTab), tab);
  EXPECT_FALSE(list.SecretFor("00000000000000000000000000000000"));
  // Plugged in again: same secret. Paired by code again: a new one.
  EXPECT_EQ(list.Pair(kTab, "Tab", "SERIAL1", false), tab);
  Bytes renewed = list.Pair(kTab, "Tab", "", true);
  EXPECT_NE(renewed, tab);
  EXPECT_EQ(list.Find(kTab)->usb_serial, "SERIAL1");  // kept

  PairedDevices reloaded(saved, {});
  ASSERT_EQ(reloaded.List().size(), 2U);
  EXPECT_EQ(reloaded.SecretFor(kTab), renewed);
  EXPECT_EQ(reloaded.SecretFor(kPhone), phone);

  auto gone = list.Forget(kTab);
  ASSERT_TRUE(gone);
  EXPECT_EQ(gone->name, "Tab");
  EXPECT_FALSE(list.SecretFor(kTab));
  EXPECT_EQ(list.SecretFor(kPhone), phone);  // the other one still works
  EXPECT_EQ(list.ForgetAll().size(), 1U);
  EXPECT_TRUE(list.List().empty());
  EXPECT_TRUE(PairedDevices(saved, {}).List().empty());
}

TEST(PairedDevicesTest, ASecretStaysOnTheCableItWasPairedOn)
{
  std::string saved;
  PairedDevices list("", [&](const std::string& s) { saved = s; });
  EXPECT_FALSE(list.PairedOnCable(kTab, "SERIAL1"));  // not paired
  Bytes tab = list.Pair(kTab, "Tab", "SERIAL1", false);
  Bytes phone = list.Pair(kPhone, "Phone", "", true);  // by code

  // Its own cable, also after a restart: known, with the same secret.
  PairedDevices reloaded(saved, [&](const std::string& s) { saved = s; });
  EXPECT_TRUE(reloaded.PairedOnCable(kTab, "SERIAL1"));
  EXPECT_EQ(reloaded.Pair(kTab, "Tab", "SERIAL1", false), tab);

  // Any other USB device with that ID isn't known, and asking changes nothing.
  EXPECT_FALSE(reloaded.PairedOnCable(kTab, "SERIAL2"));
  EXPECT_FALSE(reloaded.PairedOnCable(kTab, ""));
  EXPECT_EQ(reloaded.SecretFor(kTab), tab);
  // Once the user agrees to it, it gets a secret of its own.
  Bytes other = reloaded.Pair(kTab, "Tab", "SERIAL2", false);
  EXPECT_EQ(other.size(), 32U);
  EXPECT_NE(other, tab);
  EXPECT_EQ(reloaded.SecretFor(kTab), other);
  EXPECT_TRUE(reloaded.PairedOnCable(kTab, "SERIAL2"));
  EXPECT_FALSE(reloaded.PairedOnCable(kTab, "SERIAL1"));

  // Paired by code: known on no cable until it is paired on one.
  EXPECT_FALSE(reloaded.PairedOnCable(kPhone, "SERIAL3"));
  EXPECT_FALSE(reloaded.PairedOnCable(kPhone, ""));
  Bytes plugged = reloaded.Pair(kPhone, "Phone", "SERIAL3", false);
  EXPECT_NE(plugged, phone);
  EXPECT_TRUE(reloaded.PairedOnCable(kPhone, "SERIAL3"));
  EXPECT_EQ(reloaded.Pair(kPhone, "Phone", "SERIAL3", false), plugged);
}

TEST(PairedDevicesTest, SavedListSurvivesOddNamesAndSkipsBadLines)
{
  PairedDevice d{kTab, "My\ttab\nwith breaks", Bytes(32, 9), 1700000000, "S1"};
  PairedDevice e{kPhone, "Phone", Bytes(32, 8), 1800000000, ""};
  std::string text = PairedDevices::Encode({d, e});
  text += "not a device\n";
  text += std::string(kTab) + "\tzz\t1\t\tDuplicate\n";
  text += "0303\t" + ToHex(Bytes(32, 1)) + "\t1\t\tShort ID\n";
  auto list = PairedDevices::Decode(text);
  ASSERT_EQ(list.size(), 2U);
  EXPECT_EQ(list[0].id, kPhone);  // most recently used first
  EXPECT_EQ(list[1].name, "My tab with breaks");
  EXPECT_EQ(list[1].secret, Bytes(32, 9));
  EXPECT_EQ(list[1].last_used, 1700000000);
  EXPECT_EQ(list[1].usb_serial, "S1");
}

}  // namespace
}  // namespace spanly
