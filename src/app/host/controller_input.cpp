// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

// The devices' input: each event goes to the display of the device it came
// from, played on the main thread as the system's own.
#include <algorithm>
#include <memory>
#include <utility>
#include <variant>

#include "app/host/controller.hpp"

namespace spanly
{

namespace
{

void Play(platform::Pointer& p, const TouchEvent& e)
{
  p.Touch(e.action, e.x, e.y);
}
void Play(platform::Pointer& p, const ScrollEvent& e)
{
  p.Scroll(e.kind, e.phase, e.last, e.x, e.y, e.dx, e.dy);
}
void Play(platform::Pointer& p, const ZoomEvent& e)
{
  p.Zoom(e.step, e.x, e.y);
}
void Play(platform::Pointer& p, const PenEvent& e)
{
  p.Pen(e);
}
void Play(platform::Pointer& p, const MouseEvent& e)
{
  p.Mouse(e);
}
void Play(platform::Pointer& p, const WheelEvent& e)
{
  p.Wheel(e.x, e.y, e.dx, e.dy);
}
void Play(platform::Pointer& p, const KeyEvent& e)
{
  switch (e.kind)
  {
    case KeyEvent::Kind::kHid:
      return p.Key(e.usage, e.pressed);
    case KeyEvent::Kind::kText:
      if (!e.text.empty())
      {
        p.Text(e.text);
      }
      return;
    case KeyEvent::Kind::kAndroidKey:  // for hosts that are touch screens
    case KeyEvent::Kind::kGlobal:
      return;
  }
}
void Play(platform::Pointer& p, const TouchesEvent& e)
{
  p.Touches(e);
}

}  // namespace

/// Link threads.
void Controller::WireInput(const std::shared_ptr<Link>& link)
{
  auto input = [this, weak = std::weak_ptr<Link>(link)](auto event) {
    auto l = weak.lock();
    auto s = l ? l->Session() : nullptr;
    if (s && input_.Push({std::move(s), std::move(event)}))
    {
      platform::RunOnMain([this] { PlayInput(); });
    }
  };
  link->on_touch = [input](TouchAction action, float x, float y) {
    input(TouchEvent{action, x, y});
  };
  link->on_scroll = [input](ScrollKind kind, ScrollPhase phase, bool last,
                            float x, float y, float dx, float dy) {
    input(ScrollEvent{kind, phase, last, x, y, dx, dy});
  };
  link->on_zoom = [input](ZoomStep step, float x, float y) {
    input(ZoomEvent{step, x, y});
  };
  link->on_pen = input;
  link->on_mouse = input;
  link->on_wheel = [input](float x, float y, float dx, float dy) {
    input(WheelEvent{x, y, dx, dy});
  };
  link->on_key = input;
  link->on_touches = [input](std::span<const Finger> fingers) {
    TouchesEvent event;
    event.Append(fingers.first(std::min(fingers.size(), kMaxTouches)));
    input(event);
  };
}

/// Main thread.
void Controller::PlayInput()
{
  // Its own while it runs: playing one may let the system call back here.
  InputQueue::Batch batch = std::move(played_);
  input_.Take(batch);
  if (platform::AccessibilityAllowed())
  {
    for (const InputEvent& e : batch)
    {
      pointer_->display = e.session->display_id();
      std::visit([this](const auto& what) { Play(*pointer_, what); }, e.what);
    }
  }
  batch.clear();
  played_ = std::move(batch);
}

}  // namespace spanly
