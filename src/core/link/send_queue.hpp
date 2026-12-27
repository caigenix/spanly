// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef CORE_LINK_SEND_QUEUE_HPP_
#define CORE_LINK_SEND_QUEUE_HPP_
// What a link has to send, waiting for its writer thread: messages back to
// back, as EncodeTo lays them out. The writer takes everything at once by
// swapping in its own emptied buffer, so once both buffers have grown to the
// largest burst, queueing and writing allocate nothing (a deque of messages
// allocated each).

#include <chrono>
#include <condition_variable>
#include <mutex>

#include "core/protocol/protocol.hpp"

namespace spanly
{

/// A link with nothing to send says so this often: a heartbeat.
constexpr std::chrono::milliseconds kHeartbeatEvery{500};
/// A link that heard nothing for this long is taken for dead.
constexpr std::chrono::seconds kSilence{4};

class SendQueue
{
 public:
  enum class Taken
  {
    kBatch,
    kTimeout,
    kClosed
  };

  /// Appends one message, its payload `head` followed by `body`; dropped once
  /// closed.
  void Push(Msg type, ByteView head = {}, ByteView body = {});
  /// Writer thread: waits (up to `timeout`) for messages, then swaps them all
  /// into `batch` (emptied first). kTimeout: nothing came, `batch` is empty.
  Taken Take(Buffer& batch, std::chrono::milliseconds timeout);
  Taken Take(Buffer& batch);
  /// Drops what is queued and wakes the writer, which then stops.
  void Close();
  /// Empty and open again, for a new session on the same link (USB).
  void Reopen();
  /// Nothing queued, and the writer is back for more (done with its batch).
  bool Idle() const;

 private:
  Taken TakeLocked(Buffer& batch);  // under m_

  mutable std::mutex m_;
  std::condition_variable wake_;
  Buffer queued_;
  bool closed_ = false;
  bool writing_ = false;
};

}  // namespace spanly

#endif  // CORE_LINK_SEND_QUEUE_HPP_
