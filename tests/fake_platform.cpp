// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#include "tests/fake_platform.hpp"

#include <condition_variable>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <utility>
#include <vector>

#include "platform/platform.hpp"

namespace spanly
{

namespace
{

using SteadyClock = std::chrono::steady_clock;

/// What waits for the main thread, by when it is due; in order, when due at
/// once.
struct MainQueue
{
  std::mutex m;
  std::condition_variable changed;
  std::multimap<SteadyClock::time_point, std::function<void()>> waiting;

  void Add(SteadyClock::time_point due, std::function<void()> fn)
  {
    std::scoped_lock l(m);
    waiting.emplace(due, std::move(fn));
    changed.notify_all();
  }
};

MainQueue& Main()
{
  // One per process, as the system's own main thread is.
  // Never destroyed: a link's threads may still queue while the tests end.
  static auto& queue = *new MainQueue;
  return queue;
}

}  // namespace

namespace fake
{

bool RunMainUntil(const std::function<bool()>& done, std::chrono::seconds wait)
{
  MainQueue& main = Main();
  const auto end = SteadyClock::now() + wait;
  while (!done())
  {
    const auto now = SteadyClock::now();
    if (now >= end)
    {
      return false;
    }
    std::function<void()> next;
    {
      std::unique_lock l(main.m);
      auto first = main.waiting.begin();
      if (first == main.waiting.end() || first->first > now)
      {
        // `done` may also be about what other threads do.
        main.changed.wait_for(l, std::chrono::milliseconds(5));
        continue;
      }
      next = std::move(first->second);
      main.waiting.erase(first);
    }
    next();
  }
  return true;
}

void ClearMain()
{
  MainQueue& main = Main();
  std::multimap<SteadyClock::time_point, std::function<void()>> dropped;
  std::scoped_lock l(main.m);
  dropped.swap(main.waiting);
}

}  // namespace fake

namespace platform
{

void RunOnMain(std::function<void()> fn)
{
  Main().Add(SteadyClock::now(), std::move(fn));
}
void RunAfter(double seconds, std::function<void()> fn)
{
  Main().Add(
      SteadyClock::now() + std::chrono::duration_cast<SteadyClock::duration>(
                               std::chrono::duration<double>(seconds)),
      std::move(fn));
}

bool Supports(Feature f)
{
  return f == Feature::kExtend;
}

std::vector<App> AppsOnDisplay(DisplayId /*display*/)
{
  return {};
}
bool MicrophoneInstalled()
{
  return false;
}

bool Confirm(const std::string& /*title*/, const std::string& /*message*/,
             const std::string& /*ok*/, const std::string& /*cancel*/,
             const std::shared_ptr<std::function<void()>>& /*close*/)
{
  return false;
}

// NOLINTNEXTLINE(performance-unnecessary-value-param): as platform.hpp has it
void WatchSystem(SystemEvents /*events*/) {}
bool OnBattery()
{
  return false;
}
bool ScreenRecordingAllowed()
{
  return true;
}
bool AccessibilityAllowed()
{
  return true;
}

}  // namespace platform

}  // namespace spanly
