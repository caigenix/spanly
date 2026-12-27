// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#include "core/link/send_queue.hpp"

namespace spanly
{

void SendQueue::Push(Msg type, ByteView head, ByteView body)
{
  std::scoped_lock l(m_);
  if (closed_)
  {
    return;
  }
  EncodeTo(queued_, type, head, body);
  wake_.notify_one();
}

SendQueue::Taken SendQueue::Take(Buffer& batch,
                                 std::chrono::milliseconds timeout)
{
  std::unique_lock l(m_);
  writing_ = false;
  batch.Clear();
  if (!wake_.wait_for(l, timeout,
                      [this] { return closed_ || !queued_.empty(); }))
  {
    return Taken::kTimeout;
  }
  return TakeLocked(batch);
}

SendQueue::Taken SendQueue::Take(Buffer& batch)
{
  std::unique_lock l(m_);
  writing_ = false;
  batch.Clear();
  wake_.wait(l, [this] { return closed_ || !queued_.empty(); });
  return TakeLocked(batch);
}

SendQueue::Taken SendQueue::TakeLocked(Buffer& batch)
{
  if (closed_)
  {
    return Taken::kClosed;
  }
  queued_.swap(batch);
  writing_ = true;
  return Taken::kBatch;
}

void SendQueue::Close()
{
  std::scoped_lock l(m_);
  closed_ = true;
  queued_.Clear();
  wake_.notify_all();
}

void SendQueue::Reopen()
{
  std::scoped_lock l(m_);
  closed_ = false;
  writing_ = false;
  queued_.Clear();
}

bool SendQueue::Idle() const
{
  std::scoped_lock l(m_);
  return queued_.empty() && !writing_;
}

}  // namespace spanly
