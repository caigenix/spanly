// Copyright 2026 Prachya Saechua (Caigenix)
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef PLATFORM_MAC_OBJC_HPP_
#define PLATFORM_MAC_OBJC_HPP_
// Calling Apple's Objective-C APIs (AppKit, ScreenCaptureKit, the virtual
// display) from plain C++ through the Objective-C runtime, the way Apple's
// metal-cpp does: send<R>(object, "selector:", args...) is [object
// selector:args]. Completion handlers are Clang blocks.

#include <CoreFoundation/CoreFoundation.h>
#include <objc/message.h>
#include <objc/runtime.h>

#include <string>
#include <string_view>
#include <type_traits>
#include <utility>

// The Objective-C runtime's own names.
// NOLINTNEXTLINE(readability-identifier-naming)
extern "C" void* objc_autoreleasePoolPush(void);
// NOLINTNEXTLINE(readability-identifier-naming)
extern "C" void objc_autoreleasePoolPop(void* pool);

namespace spanly::mac
{

/// An Objective-C object (the runtime's `id`; named so it can't clash with C++
/// members called id()).
using Obj = ::id;

inline SEL Sel(const char* name)
{
  return sel_registerName(name);
}

inline Obj Cls(const char* name)
{
  return reinterpret_cast<Obj>(objc_getClass(name));
}

/// [target selector:args...] returning R (Obj by default).
template <class R = Obj, class... Args>
R Send(Obj target, const char* selector, Args... args)
{
  using Fn = R (*)(Obj, SEL, Args...);
#ifdef __x86_64__
  // Large structs come back through objc_msgSend_stret on Intel.
  if constexpr (std::is_class_v<R>)
  {
    constexpr size_t kInRegisters = 16;  // bytes a call returns directly
    if constexpr (sizeof(R) > kInRegisters)
    {
      return reinterpret_cast<Fn>(objc_msgSend_stret)(target, Sel(selector),
                                                      args...);
    }
  }
#endif
  return reinterpret_cast<Fn>(objc_msgSend)(target, Sel(selector), args...);
}

/// [[Class alloc] init]: an owned (+1) object.
inline Obj Make(const char* class_name)
{
  return Send(Send(Cls(class_name), "alloc"), "init");
}

inline void Release(Obj object)
{
  if (object)
  {
    Send<void>(object, "release");
  }
}

inline Obj Retain(Obj object)
{
  return object ? Send(object, "retain") : nullptr;
}

/// An autoreleased NSString.
inline Obj NsString(std::string_view s)
{
  constexpr uint64_t kUtf8 = 4;  // NSUTF8StringEncoding
  Obj o =
      Send(Send(Cls("NSString"), "alloc"),
           "initWithBytes:length:encoding:", static_cast<const void*>(s.data()),
           static_cast<uint64_t>(s.size()), kUtf8);
  return o ? Send(o, "autorelease") : nullptr;
}

inline std::string ToString(Obj ns_string)
{
  if (!ns_string)
  {
    return {};
  }
  const char* s = Send<const char*>(ns_string, "UTF8String");
  return s ? s : "";
}

/// A block (^{...}) passed where an Objective-C object is expected.
template <class Block>
Obj BlockObject(Block block)
{
  return reinterpret_cast<Obj>(block);
}

/// Autorelease pool for the current scope (needed on threads Cocoa doesn't
/// manage).
class Pool
{
 public:
  Pool() : pool_(objc_autoreleasePoolPush()) {}
  ~Pool() { objc_autoreleasePoolPop(pool_); }
  Pool(const Pool&) = delete;
  Pool& operator=(const Pool&) = delete;

 private:
  void* pool_;
};

/// An owned Objective-C object, released when this goes away. operator=(Ref)
/// is both assignments (copy and swap).
class Ref  // NOLINT(cppcoreguidelines-special-member-functions)
{
 public:
  Ref() = default;
  explicit Ref(Obj owned) : o_(owned) {}
  Ref(const Ref& other) : o_(Retain(other.o_)) {}
  Ref(Ref&& other) noexcept : o_(other.o_) { other.o_ = nullptr; }
  Ref& operator=(Ref other) noexcept
  {
    std::swap(o_, other.o_);
    return *this;
  }
  ~Ref() { Release(o_); }
  Obj get() const { return o_; }
  explicit operator bool() const { return o_ != nullptr; }

 private:
  Obj o_ = nullptr;
};

/// A new Objective-C class (e.g. a delegate) whose instances point back to a
/// C++ object. The runtime keeps classes until the process ends: one built
/// before, by an earlier call, is found there and returned as it is.
class ClassBuilder
{
 public:
  explicit ClassBuilder(const char* name, const char* superclass = "NSObject")
      : built_(objc_getClass(name)),
        cls_(built_
                 ? built_
                 : objc_allocateClassPair(objc_getClass(superclass), name, 0))
  {
    if (!built_)
    {
      class_addIvar(cls_, "cpp", sizeof(void*), alignof(void*), "^v");
    }
  }
  template <class Fn>
  ClassBuilder& AddMethod(const char* selector, Fn fn, const char* types)
  {
    if (!built_)
    {
      class_addMethod(cls_, Sel(selector), reinterpret_cast<IMP>(fn), types);
    }
    return *this;
  }
  ClassBuilder& AddProtocol(const char* name)
  {
    if (Protocol* p = objc_getProtocol(name); p && !built_)
    {
      class_addProtocol(cls_, p);
    }
    return *this;
  }
  Class Build()
  {
    if (cls_ && !built_)
    {
      objc_registerClassPair(cls_);
    }
    return cls_;
  }

 private:
  Class built_;  // already in the runtime
  Class cls_;
};

/// The C++ object behind an instance of a ClassBuilder class.
template <class T>
T* Owner(Obj self)
{
  if (!self)
  {
    return nullptr;
  }
  Ivar ivar = class_getInstanceVariable(object_getClass(self), "cpp");
  if (!ivar)
  {
    return nullptr;  // not a ClassBuilder class
  }
  return *reinterpret_cast<T**>(reinterpret_cast<char*>(self) +
                                ivar_getOffset(ivar));
}

/// A new instance of a ClassBuilder class pointing to `cpp_object`; initialised
/// with -init unless `init` is false (the caller then sends its own
/// initializer, e.g. -initWithFrame:).
template <class T>
Obj Instance(Class cls, T* cpp_object, bool init = true)
{
  auto* o = reinterpret_cast<Obj>(class_createInstance(cls, 0));
  Ivar ivar = class_getInstanceVariable(cls, "cpp");
  if (!o || !ivar)
  {
    return nullptr;
  }
  *reinterpret_cast<T**>(reinterpret_cast<char*>(o) + ivar_getOffset(ivar)) =
      cpp_object;
  return init ? Send(o, "init") : o;
}

/// [super selector:args...] from a method of a ClassBuilder class.
template <class R = void, class... Args>
R SendSuper(Obj self, const char* selector, Args... args)
{
  objc_super sup{self, class_getSuperclass(object_getClass(self))};
  using Fn = R (*)(objc_super*, SEL, Args...);
  return reinterpret_cast<Fn>(objc_msgSendSuper)(&sup, Sel(selector), args...);
}

}  // namespace spanly::mac

#endif  // PLATFORM_MAC_OBJC_HPP_
