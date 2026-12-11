# Assertions

DD99XX's libraries check preconditions (and some of their own invariants) with this configurable assertion facility,
and other libraries can use it too. This document explains how to configure it for a build, how to handle failures,
and how library code uses it.

## Defaults

Without any configuration, the build mode decides:

| Build                                                     | Preset     | Checked                                     | Not checked |
|-----------------------------------------------------------|------------|---------------------------------------------|-------------|
| Bazel `-c fastbuild` (Bazel's default), `-c dbg`          | `debug`    | everything, including expensive assertions  | —           |
| Bazel `-c opt`                                            | `critical` | severity `critical`                         | assumed     |
| Other build systems, `NDEBUG` not defined (CMake `Debug`) | `debug`    | everything, including expensive assertions  | —           |
| Other build systems, `NDEBUG` defined (CMake `Release`, `RelWithDebInfo`, `MinSizeRel`) | `critical` | severity `critical` | assumed |

A failed check calls the failure handler, which by default stops the program with a trap instruction (see
[Handling failures](#handling-failures)).

**Assertions that are not checked are assumed by default.** The compiler is told that the condition holds and may
optimize on that basis, so violating an unchecked precondition is undefined behaviour, just as it is for the
standard library. The condition is never evaluated. To make unchecked assertions have no effect at all, set
`disabled` to `ignore`.

## Configuring a build

### With Bazel

The settings are build flags of `@dd99xx_assertion//`. They apply to the whole build, so every translation unit
sees the same configuration:

```sh
bazel build -c opt --@dd99xx_assertion//:preset=hardened //...
```

Put a configuration you use often in `.bazelrc`:

```
# bazel build --config=hardened //...
build:hardened -c opt
build:hardened --@dd99xx_assertion//:preset=hardened
build:hardened --@dd99xx_assertion//:kind_overrides=internal=quick

# fastest possible release: nothing checked, nothing assumed
build:unchecked -c opt
build:unchecked --@dd99xx_assertion//:preset=none
build:unchecked --@dd99xx_assertion//:disabled=ignore
```

| Flag             | Values                                                         | Default    |
|------------------|----------------------------------------------------------------|------------|
| `preset`         | `default`, `none`, `critical`, `hardened`, `debug`             | `default`: from `-c` (table above) |
| `min_severity`   | `default`, `low`, `medium`, `high`, `critical`, `none`         | `default`: from the preset |
| `expensive`      | `default`, `on`, `off`                                         | `default`: from the preset |
| `disabled`       | `assume`, `ignore`                                             | `assume`   |
| `enforced`       | `enforce`, `quick`                                             | `enforce`  |
| `kind_overrides` | `kind=semantic,...`, semantic in `ignore`, `assume`, `quick`, `enforce` | empty |

Bazel rejects a value outside these lists, and a malformed `kind_overrides` when the configuration is analysed. A
kind name in `kind_overrides` that matches no kind is not an error (components can define kinds of their own); it
simply has no effect, so check the spelling.

### With CMake

The same settings are cache variables, `DD99XX_ASSERTION_<SETTING>`, with the same values as the Bazel flags:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DDD99XX_ASSERTION_PRESET=hardened
cmake -S . -B build -DDD99XX_ASSERTION_KIND_OVERRIDES=element_access=enforce,internal=quick
```

| Cache variable                     | Bazel flag       |
|------------------------------------|------------------|
| `DD99XX_ASSERTION_PRESET`          | `preset`         |
| `DD99XX_ASSERTION_MIN_SEVERITY`    | `min_severity`   |
| `DD99XX_ASSERTION_EXPENSIVE`       | `expensive`      |
| `DD99XX_ASSERTION_DISABLED`        | `disabled`       |
| `DD99XX_ASSERTION_ENFORCED`        | `enforced`       |
| `DD99XX_ASSERTION_KIND_OVERRIDES`  | `kind_overrides` |

An invalid value stops the configuration. With `PRESET` at `default`, the preset follows `NDEBUG`, so CMake's build
types get the defaults of the table above. The default handler is part of the build (`dd99xx_assertion_default_handler`).

### With other build systems

The Bazel flags and the CMake cache variables only define preprocessor macros. With another build system, define the
macros yourself, with the same value for every translation unit of the program:

| Macro                             | Values                                                           |
|-----------------------------------|------------------------------------------------------------------|
| `DD99XX_ASSERT_PRESET`            | `0` none, `1` critical, `2` hardened, `3` debug                  |
| `DD99XX_ASSERT_MIN_SEVERITY`      | `1` low, `2` medium, `3` high, `4` critical, `5` none            |
| `DD99XX_ASSERT_EXPENSIVE`         | `0` or `1`                                                       |
| `DD99XX_ASSERT_DISABLED_SEMANTIC` | `1` assume (default), `0` ignore                                 |
| `DD99XX_ASSERT_ENFORCED_SEMANTIC` | `3` enforce (default), `2` quick enforce                         |
| `DD99XX_ASSERT_KIND_OVERRIDES`    | a string literal, e.g. `-D'DD99XX_ASSERT_KIND_OVERRIDES="internal=quick"'` |

A macro that is not defined takes its default. A malformed `DD99XX_ASSERT_KIND_OVERRIDES` is a compile-time error.
The default failure handler is `src/default_handler.cpp`: compile it into the program, or
define your own handler (see [Handling failures](#handling-failures)).

## How an assertion's behaviour is decided

Every assertion names its **component**, and has a **kind** (what it protects), a **severity** and possibly the
**expensive** flag. Its behaviour,
its *semantic*, is one of:

- `enforce`: the condition is checked; on failure the handler is called with a description of the assertion.
- `quick`: the condition is checked; on failure the program traps, without calling the handler. Smaller code.
- `assume`: the condition is not checked; the compiler assumes it holds.
- `ignore`: the condition is neither checked nor assumed.

The semantic is chosen at compile time, in this order:

1. If `kind_overrides` names the assertion's kind, that semantic applies, whatever the severity.
2. Otherwise, if the severity is at least `min_severity`, and the assertion is not expensive or `expensive` is on,
   the `enforced` semantic applies (`enforce` by default).
3. Otherwise the `disabled` semantic applies (`assume` by default).

A preset only provides `min_severity` and `expensive`:

| Preset     | `min_severity` | `expensive` |
|------------|----------------|-------------|
| `none`     | `none`         | `off`       |
| `critical` | `critical`     | `off`       |
| `hardened` | `high`         | `off`       |
| `debug`    | `low`          | `on`        |

An assertion is **expensive** when checking it costs more than the operation it protects is allowed to cost (for
example a linear check in a constant-time operation). Only the `debug` preset checks them, because checking them
changes the program's complexity.

The kinds defined by the facility:

| Kind              | Protects against                                                                    |
|-------------------|-------------------------------------------------------------------------------------|
| `element_access`  | access through an index, position or handle that does not refer to an element       |
| `null_pointer`    | a null pointer where one is not allowed                                             |
| `valid_range`     | a range (bounds, sizes, ordering, overlap) that does not meet the operation's requirements |
| `argument_domain` | an argument outside the operation's domain                                          |
| `memory_contract` | memory that breaks a contract: alignment, ownership, lifetime                       |
| `internal`        | a broken invariant of the library's own state; a failure is a bug in dd99xx         |

Components may add their own kinds; their names start with the component's name and a dot, e.g.
`allocators.double_free`, so that a kind never means different things in different components.

Example: release build, bounds checked, everything else assumed:

```sh
bazel build -c opt --@dd99xx_assertion//:preset=none \
    --@dd99xx_assertion//:kind_overrides=element_access=enforce,valid_range=enforce //...
```

## Handling failures

An enforced assertion that fails calls

```cpp
namespace dd99xx::assertion {
    [[noreturn]] void assertion_failed(const assertion_info & info) noexcept;
}
```

declared in `<dd99xx/assertion/handler.hpp>`. The library's definition is weak and executes a trap instruction. To
replace it, define the function once in the program:

```cpp
#include <dd99xx/assertion/assertion.hpp>

namespace dd99xx::assertion
{
    [[noreturn]] void assertion_failed(const assertion_info & info) noexcept
    {
        log_failure(info.component, info.kind, info.file, info.line, info.message); // your own reporting
        halt();                                                                    // must not return
    }
}
```

`assertion_info` holds `component` (the component whose code asserted, e.g. `span` or `allocators`), `kind`,
`severity`, `expensive`, `expression` (the condition as written), `message`, `file` and `line`; the strings are `string_view`s into static storage. The handler must not return, and it is `noexcept`,
so it cannot report by throwing.

Assertions with the `quick` semantic do not call the handler.

## Writing assertions in your own library

Include `<dd99xx/assertion/assertion.hpp>` and depend on the assertion facility (CMake `dd99xx::assertion`, Bazel
`@dd99xx_assertion//:assertion`). Name your library as the component:

```cpp
DD99XX_ASSERT(span, element_access, critical, "span::operator[]: index out of range", index < size());
DD99XX_ASSERT_EXPENSIVE(algorithm, valid_range, medium, "binary_search: range not sorted", is_sorted(first, last));
DD99XX_ASSERT_FAIL(span, element_access, high, "span::at: index out of range");
```

- The component is the asserting component's name, written as a plain identifier. A component
  may define a short wrapper that supplies it, e.g. `#define DD99XX_SPAN_ASSERT(...) DD99XX_ASSERT(span, __VA_ARGS__)`.
- The kind is a name from `dd99xx::assertion::kinds`, the severity one of `low`, `medium`, `high`, `critical`. A
  component's own kinds are defined there too, prefixed with the component's name (type `allocators_double_free`,
  name `"allocators.double_free"`).
- The condition goes last, so it may contain commas.
- The condition must not have side effects: it is not evaluated unless the assertion is checked.
- `DD99XX_ASSERT_FAIL` always calls the handler. Use it for operations that are specified to check, such as
  `at()` or `value()`, not for preconditions. DD99XX never throws: where the standard specifies an exception, the
  failure is reported through the handler instead.

Severity guidelines (proposed; they may still change):

| Severity   | The violation…                                                                        |
|------------|---------------------------------------------------------------------------------------|
| `critical` | breaks memory safety: the library reads or writes outside the storage it owns, or uses storage as an object of a type it does not hold (e.g. `expected::operator*` without a value) |
| `high`     | is undefined behaviour inside the library that does neither                           |
| `medium`   | makes an operation give a meaningless result, without undefined behaviour in the library |
| `low`      | is very likely a mistake, although the library handles it                             |

Assertions of kind `internal` check the library's own logic, which holds by construction; they use `low`, so that
only debug builds check them.

An enforced assertion costs nothing beyond the check itself: the description passed to the handler is built at
compile time.
