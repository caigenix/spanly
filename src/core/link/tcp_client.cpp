// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#include "core/link/tcp_client.hpp"

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <fcntl.h>
#include <netdb.h>
#include <poll.h>
#include <sys/socket.h>
#endif

#include <algorithm>
#include <cerrno>
#include <charconv>
#include <chrono>
#include <cstring>
#include <string>
#include <thread>
#include <utility>

#include "core/log.hpp"

namespace spanly {

using std::chrono_literals::operator""ms;
using std::chrono_literals::operator""s;

std::optional<HostAddress> ParseAddress(std::string_view text,
                                        uint16_t default_port) {
  auto is_space = [](char c) { return c == ' ' || c == '\t'; };
  while (!text.empty() && is_space(text.front())) text.remove_prefix(1);
  while (!text.empty() && is_space(text.back())) text.remove_suffix(1);
  if (text.empty()) return std::nullopt;
  std::string_view host = text, port;
  bool has_port = false;
  if (text.front() == '[') {  // [v6]:port
    size_t close = text.find(']');
    if (close == std::string_view::npos) return std::nullopt;
    host = text.substr(1, close - 1);
    std::string_view rest = text.substr(close + 1);
    if (!rest.empty()) {
      if (rest.front() != ':') return std::nullopt;
      port = rest.substr(1);
      has_port = true;
    }
  } else if (std::ranges::count(text, ':') == 1) {  // name or v4, with port
    size_t colon = text.find(':');
    host = text.substr(0, colon);
    port = text.substr(colon + 1);
    has_port = true;
  }  // several colons: a bare IPv6 address
  if (host.empty() || std::ranges::any_of(host, is_space)) return std::nullopt;
  if (has_port && port.empty()) return std::nullopt;
  HostAddress out{std::string(host), default_port};
  if (has_port) {
    unsigned value = 0;
    auto [end, error] =
        std::from_chars(port.data(), port.data() + port.size(), value);
    if (error != std::errc() || end != port.data() + port.size() ||
        value == 0 || value > 65535) {
      return std::nullopt;
    }
    out.port = static_cast<uint16_t>(value);
  }
  return out;
}

namespace {

#ifdef _WIN32
bool SetBlocking(net::Handle h, bool blocking) {
  u_long mode = blocking ? 0 : 1;
  return ioctlsocket(static_cast<SOCKET>(h), FIONBIO, &mode) == 0;
}
bool ConnectPending() { return WSAGetLastError() == WSAEWOULDBLOCK; }
int PollWrite(net::Handle h, int timeout_ms) {
  WSAPOLLFD p{static_cast<SOCKET>(h), POLLWRNORM, 0};
  return WSAPoll(&p, 1, timeout_ms);
}
#else
bool SetBlocking(net::Handle h, bool blocking) {
  int flags = fcntl(h, F_GETFL, 0);
  if (flags < 0) return false;
  flags = blocking ? flags & ~O_NONBLOCK : flags | O_NONBLOCK;
  return fcntl(h, F_SETFL, flags) == 0;
}
bool ConnectPending() { return errno == EINPROGRESS; }
int PollWrite(net::Handle h, int timeout_ms) {
  pollfd p{h, POLLOUT, 0};
  return ::poll(&p, 1, timeout_ms);
}
#endif

/// One connection attempt, given up after `timeout_ms`.
net::Socket TryConnect(const addrinfo* a, int timeout_ms) {
  net::Socket s(static_cast<net::Handle>(
      ::socket(a->ai_family, a->ai_socktype, a->ai_protocol)));
  if (!s.Valid() || !SetBlocking(s.handle(), false)) return {};
  if (::connect(s.handle(), a->ai_addr, static_cast<int>(a->ai_addrlen)) != 0) {
    if (!ConnectPending() || PollWrite(s.handle(), timeout_ms) <= 0) return {};
    int error = 0;
#ifdef _WIN32
    int len = sizeof error;
#else
    socklen_t len = sizeof error;
#endif
    if (getsockopt(s.handle(), SOL_SOCKET, SO_ERROR,
                   reinterpret_cast<char*>(&error), &len) != 0 ||
        error != 0) {
      return {};
    }
  }
  if (!SetBlocking(s.handle(), true)) return {};
  return s;
}

}  // namespace

net::Socket ConnectTcp(const std::string& host, uint16_t port, int timeout_ms) {
  net::Init();
  addrinfo hints{};
  hints.ai_family = AF_UNSPEC;
  hints.ai_socktype = SOCK_STREAM;
  hints.ai_protocol = IPPROTO_TCP;
  addrinfo* list = nullptr;
  std::string service = std::to_string(port);
  if (getaddrinfo(host.c_str(), service.c_str(), &hints, &list) != 0 || !list)
    return {};
  // The time is shared out among the addresses (often an IPv6 and an IPv4).
  int count = 0;
  for (const addrinfo* a = list; a; a = a->ai_next) ++count;
  int each = std::max(500, timeout_ms / std::max(count, 1));
  net::Socket s;
  for (const addrinfo* a = list; a && !s.Valid(); a = a->ai_next)
    s = TryConnect(a, each);
  freeaddrinfo(list);
  return s;
}

// MARK: Reading

void ViewerReader::Push(ByteView data) {
  if (start_ > 0 && start_ * 2 > buf_.size()) {
    buf_.erase(buf_.begin(), buf_.begin() + static_cast<ptrdiff_t>(start_));
    start_ = 0;
  }
  buf_.insert(buf_.end(), data.begin(), data.end());
}

std::optional<Message> ViewerReader::Next() {
  while (buf_.size() - start_ >= kHeader) {
    ByteView b(buf_.data() + start_, buf_.size() - start_);
    size_t len = U32At(b, 2);
    if (b[0] != kMarker || !PlausibleToViewer(b[1], len)) {
      ++start_;
      ++skipped;
      continue;
    }
    if (b.size() < kHeader + len) return std::nullopt;
    Message m{b[1], Bytes(b.begin() + kHeader,
                          b.begin() + static_cast<ptrdiff_t>(kHeader + len))};
    start_ += kHeader + len;
    return m;
  }
  return std::nullopt;
}

// MARK: The link

ViewerLink::ViewerLink(net::Socket socket, Bytes own_id, SecretLookup secret)
    : socket_(std::move(socket)),
      own_id_(std::move(own_id)),
      secret_(std::move(secret)) {
  net::SetNoDelay(socket_);
}

ViewerLink::~ViewerLink() = default;

std::optional<std::string> ViewerLink::Handshake() {
  net::SetReceiveTimeout(socket_, 5000);
  Bytes first(crypto::kMagic.begin(), crypto::kMagic.end());
  first.insert(first.end(), own_id_.begin(), own_id_.end());
  Bytes client_nonce = crypto::Random(crypto::kNonceSize);
  first.insert(first.end(), client_nonce.begin(), client_nonce.end());
  if (!net::SendAll(socket_, first)) return std::nullopt;
  // The host's ID and nonce; a host that doesn't know us closes instead.
  Bytes answer(crypto::kIdSize + crypto::kNonceSize);
  for (size_t got = 0; got < answer.size();) {
    int64_t n = net::Receive(socket_, answer.data() + got, answer.size() - got);
    if (n <= 0) return std::nullopt;
    got += static_cast<size_t>(n);
  }
  std::string host_id = ToHex(ByteView(answer.data(), crypto::kIdSize));
  // Not trusted yet: only the first record, opened with keys from that host's
  // secret, shows it was really that host.
  std::optional<Bytes> secret = secret_ ? secret_(host_id) : std::nullopt;
  if (!secret) return std::nullopt;
  ByteView server_nonce(answer.data() + crypto::kIdSize, crypto::kNonceSize);
  crypto::Keys keys = crypto::ClientKeys(*secret, client_nonce, server_nonce);
  {
    std::scoped_lock l(m_);
    sealer_.emplace(keys.send);
  }
  receive_key_ = keys.receive;
  return host_id;
}

void ViewerLink::Start() {
  {
    std::scoped_lock l(m_);
    if (started_ || !sealer_) return;
    started_ = true;
  }
  last_receive_ = Clock::now().time_since_epoch().count();
  auto self = shared_from_this();
  std::thread([self] { self->ReadLoop(); }).detach();
  std::thread([self] { self->WriteLoop(); }).detach();
}

bool ViewerLink::Closed() const {
  std::scoped_lock l(m_);
  return closed_;
}

void ViewerLink::Send(Msg type, ByteView payload) {
  queue_.Push(type, payload);  // dropped once closed
}

void ViewerLink::Close(const std::string& reason) {
  {
    std::scoped_lock l(m_);
    if (closed_) return;
    closed_ = true;
  }
  queue_.Close();      // wakes the writer
  socket_.Shutdown();  // wakes the reader
  Log("viewer: connection closed ({})", reason);
  if (on_closed) on_closed(reason);
}

void ViewerLink::ReadLoop() {
  if (!receive_key_) return Close("no keys");  // Start() follows Handshake()
  crypto::Aead aead(*receive_key_);  // set up once, not for every record
  net::SetReceiveTimeout(socket_, 1000);
  ViewerReader reader;
  Bytes raw, chunk(64 * 1024);
  while (!Closed()) {
    int64_t n = net::Receive(socket_, chunk.data(), chunk.size());
    if (Closed()) return;
    if (n == 0) return Close("the host ended it");
    if (n < 0) {  // receive timeout: still a heartbeat every 0.5 s?
      auto silent =
          Clock::now().time_since_epoch().count() - last_receive_.load();
      if (Clock::duration(silent) > 4s) return Close("no heartbeat");
      continue;
    }
    last_receive_ = Clock::now().time_since_epoch().count();
    raw.insert(raw.end(), chunk.begin(), chunk.begin() + n);
    // Records: length u32 + AES-256-GCM(ciphertext || tag), each decrypted
    // where it lies.
    size_t off = 0;
    while (raw.size() - off >= 4) {
      size_t len = U32At(raw, off);
      if (len > kMaxRecord) return Close("a record too long");
      if (raw.size() - off - 4 < len) break;
      uint8_t* record = raw.data() + off + 4;
      if (len < crypto::kTagSize || !aead.Open(record, len - crypto::kTagSize,
                                               record, receive_counter_++)) {
        return Close("failed authentication");
      }
      reader.Push(ByteView(record, len - crypto::kTagSize));
      off += 4 + len;
    }
    raw.erase(raw.begin(), raw.begin() + static_cast<ptrdiff_t>(off));
    while (auto m = reader.Next()) {
      if (on_message) on_message(*m);
    }
    if (reader.skipped > 0) {
      Log("viewer: skipped {} bytes the host sent", reader.skipped);
      reader.skipped = 0;
    }
  }
}

/// Everything queued goes out together, each message in its own record.
void ViewerLink::WriteLoop() {
  Buffer batch, wire;
  while (true) {
    SendQueue::Taken taken = queue_.Take(batch, 500ms);
    if (taken == SendQueue::Taken::kClosed) return;
    // Nothing to say: a heartbeat every 0.5 s, so the host knows we're here.
    if (taken == SendQueue::Taken::kTimeout) EncodeTo(batch, Msg::kNop);
    {
      std::scoped_lock l(m_);
      if (closed_ || !sealer_) return;  // Start() needs a sealer
      wire.Clear();
      sealer_->SealMessages(wire, batch);
    }
    if (!net::SendAll(socket_, wire)) return Close("write failed");
  }
}

}  // namespace spanly
