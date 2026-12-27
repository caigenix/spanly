# Working on Spanly

For people and coding agents alike. [docs/architecture.md](docs/architecture.md) says what is where,
[docs/building.md](docs/building.md) how to build and test, and [docs/checks.md](docs/checks.md) the
code style and what CI checks.

## Composition root and dependency injection

Spanly's parts are made and joined in one place, the composition root: `App`
([src/app/app.hpp](src/app/app.hpp), `app.cpp`). Everything else is handed what it works with. Write
new code, and change old code, the same way:

- **Constructor injection, by hand.** A class takes what it works with in its constructor, and says so
  in its header. There is no container or framework; don't add one.
- **Only `App` makes the long-lived parts** (settings, listeners, beacon, streams, controller, viewer,
  updater, menu) and passes them on. A new one is a member of `App`, or made in `HostParts()` or
  `ViewerParts()` and handed over there.
- **No globals to reach a part by**: no `Shared()`, `Instance()` or static pointer to "the running
  one" ([below](#no-globals)). `main.cpp` makes the store and gives it to `App`; everything else gets
  its settings as a `Settings&`.
- **What a class makes while it runs, it makes with functions it is given**: its `Backend`
  (`Streams::Backend`, `DeviceSession::Backend`, `Controller::Backend`, `ViewerSession::Backend`), not
  `platform::X::Create()`.
- **Ask for what you use, not for who has it.** A session takes `Options`, `Settings`, `Streams` and a
  small interface (`SessionHost`), not the whole `Controller`. More than a few parts go in a struct
  named `Parts`, given with designated initializers.
- **Own it or refer to it, and show which.** A `unique_ptr` (or a value) hands a part over; a reference
  means the part outlives the class. Members are declared after what they use, so they go before it.
  A part whose threads call back into a class belongs to that class.
- **No cost per frame.** Join parts when a session starts. On the capture, encode, send and input paths
  use plain references to concrete classes: no new virtual call, `std::function`, allocation or lock
  for the sake of wiring.

What stays as it is: a class makes its own small helpers itself when they need nothing from outside
(`FlowControl`, `Stats`); functions that keep no state of Spanly's (`platform::RunOnMain`,
`platform::Supports`, `crypto::…`) are called directly, and the build picks the system's
(`src/platform/<os>`); the log is one for the whole process.

## Braces

Allman style: an opening brace goes on a line of its own, under what it belongs to, and so does `else`.

```cpp
if (!link)
{
  return;
}
```

- **Every body has braces**, also one of a single statement.
- **A lambda's brace stays on its line**: a lambda is part of an expression. So do the braces of a value
  (`Point p{1, 2};`) and of a short function inside its class (`size_t size() const { return size_; }`).
- `clang-format -i` does all of it (`.clang-format`). The rest of the layout is the Google guide's: two
  spaces, 80 columns.

## No globals

State belongs to an object that somebody made and handed over. There is none at namespace scope, none in
a `static` class member and none in a `static` or `thread_local` inside a function:

- **A constant is fine**: `constexpr`, or a `static const` made once by the first call (a table, what
  the processor can do).
- **State several objects share** (the screens now open, a graphics device) is a class of its own. The
  part that makes those objects owns it and gives each a reference or a `shared_ptr`, as the Linux
  desktop does with `screen::Screens`.
- **Memory used again** is a member of the one who uses it again, not a `thread_local`.
- **What there really is only one of** may stay, with the reason above it in a comment that says "One per
  process:". There are few: the log, the loop or window that `RunOnMain` posts to, what a system calls
  with nothing of ours in hand (the Mac's audio driver).
- **No `using namespace`**, in a header or a `.cpp`, for our own namespaces or anyone else's. Name what
  you use, in the `.cpp`: `using std::chrono_literals::operator""ms;`, `using Microsoft::WRL::ComPtr;`.

`scripts/check-globals.py` finds what breaks this (CI runs it), and clang-tidy most of it.

## Rules from safety-critical code

Spanly isn't safety-critical, and it doesn't claim to follow MISRA C++ or any standard like it. It does
take from them the rules that prevent mistakes at no cost in speed, and has the tools check them:

- **One declaration, one variable**, each with its value: `int w = 0;` and `int h = 0;`, not
  `int w = 0, h = 0;`.
- **A condition is a yes or no.** Compare a number: `count > 0`, `(flags & kFlag) != 0`. A pointer, an
  `optional` or a callback may be asked whether it is there: `if (link)`.
- **No conversion that loses something by itself.** Signed to unsigned, a wide number to a narrow one or
  a `double` to a `float` takes a `static_cast`, after a check where the number comes from outside.
  Work out a big size in the type it ends up in: `size_t{64} * 1024`.
- **`std::array`, not `T x[n]`**: `std::array kSizes = {1, 2};`, or `std::to_array<T>({…})` for structs.
- **A name means one thing at a time**: don't give a variable or parameter the name of one around it.
- **No C casts and no recursion** (but over a menu inside a menu, which is as deep as we make it).
- **Every `switch` over an enum has every choice** ([above](#fixed-choices-are-enums)), and memory that a
  picture or message needs is there before it comes ([below](#stack-before-heap)).

What checks each, and which such rules Spanly leaves out and why, is in
[docs/checks.md](docs/checks.md#rules-from-safety-critical-code).

## Numbers have names

Write no magic number. A number that means something is a named constant:

- **`constexpr` with a type, not `#define`**: the compiler checks it, a debugger shows it, it stays in
  its namespace, and it costs nothing at run time. A macro only where the language needs one (include
  guards, a literal for `CFSTR`).
- **In the smallest scope that has all its users**: in the function that uses it, in the class, at the
  top of the `.cpp`; in a header only when two files need it. One number has one name: look for it
  first (`core/protocol/protocol.hpp` has the protocol's lengths and flags,
  `core/media/audio_codec.hpp` the sound format, `platform/<os>` the system's own numbers that its
  headers don't give us).
- **Say the unit**: a `std::chrono` type, or a comment (`// ms`, `// bytes`).
- **Work a number out from others where it comes from them**: `kPenLength = 2 + 5 * sizeof(float)`.
- **No offsets.** Put a payload together with `FixedBytes` and read it with `FieldReader`
  (`core/protocol/payload.hpp`): the layout is the order of the calls.

0 to 4, twice and half may stand as they are where they mean just that. clang-tidy checks this
(`readability-magic-numbers`); numbers in `tests/` and `bench/` are the examples themselves.

## Fixed choices are enums

A value that is one of a few fixed choices (a side, a mode, a state, what a finger did) is an
`enum class`, not an `int`, a `uint8_t` with constants beside it, or a text to compare:

- **`enum class X : uint8_t`, named for what it is**, its enumerators `kLikeThis`, with a number
  given only where it travels (`docs/PROTOCOL.md`) or is stored. It costs what the byte costs.
- **`switch` over every choice, without `default`.** The compilers then point at each place that
  a new choice misses, and the warning is an error (`-Wswitch`; on Windows C4062). What follows the
  `switch` is for a value that is none of them.
- **It becomes an enum where it comes in, and stays one.** A byte from the network is read with
  `FieldReader::Choice<X>()`, which gives nothing for a number that isn't in `Known(X)`
  (`core/protocol/choices.hpp`): the message is ignored. Never `static_cast` one yourself. A word
  from the settings or the command line goes through `FromWord<X>()` and back through `Word(x)`
  (`app/words.hpp`).
- **Not enums**: flags that combine (`caps`, a pen's buttons), sizes, limits and amounts, which are
  named constants (above); a plain yes or no, which is a `bool`; and numbers from someone else's long
  or open list (NAL units, HID usages, Android's key codes, the system's), which keep its type.

## Stack before heap

Memory goes, in this order, to the first that fits:

1. **The stack, or the object itself.** Values, `std::array`, `std::optional`, and Spanly's own types
   for a size that varies up to a known limit: `InplaceVector`, `FixedBytes`, `Ring`, `PcmQueue`,
   `hid::KeySet`. Members are direct, not behind a `unique_ptr`.
2. **No memory at all: a view.** Pass `ByteView`, `std::span` or `std::string_view` and read where the
   bytes lie. A view is good during the call; who needs it longer copies it, and the header says so.
3. **Memory used again.** What has no small limit (a picture, a burst of messages) goes in a `Buffer`
   that is a member and is emptied, not freed: after the largest one it never allocates.
4. **The heap**, for what is left: something shared or handed to another thread, a size that nobody
   knows (settings, the list of paired devices), an interface chosen at run time (`unique_ptr` from a
   `Backend`), and what a library makes.

On the capture, encode, send, receive and input paths nothing allocates once warm:
[tests/alloc_test.cpp](tests/alloc_test.cpp) counts it. Add what you write there to it.

The stack has limits too. Threads have as little as 512 KB: keep a function's buffers under 64 KB
(MSVC's analysis checks that), never size one by what came over the network, and don't recurse on
input. Large arrays are members. And don't copy a large array to avoid an allocation: pass a view.

## Tests

Give the class under test its own fakes through the same constructor.
[tests/host_test.cpp](tests/host_test.cpp) puts the whole host together that way, with a store,
display, capture, encoder and pointer of its own; `tests/fake_platform.cpp` stands in for the few
`platform::` functions the host calls. A new part comes with a test that is given its parts.
