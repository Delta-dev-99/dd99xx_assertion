# dd99xx::assertion — configurable assertions for C++23 libraries

[![CI](https://github.com/Delta-dev-99/dd99xx_assertion/actions/workflows/ci.yml/badge.svg)](https://github.com/Delta-dev-99/dd99xx_assertion/actions/workflows/ci.yml)

DD99XX's assertion facility: precondition checks whose behaviour is chosen once per build, per **kind** of check
(element access, null pointer, valid range, argument domain, memory contract, internal invariant, or a library's own
kinds) and per **severity** (`low`, `medium`, `high`, `critical`). Each check is *enforced* (a failure calls one
program-wide handler), *quick-enforced* (a failure traps), *assumed* (the compiler may optimize on it) or *ignored*.

```cpp
#include <dd99xx/assertion/assertion.hpp>

DD99XX_ASSERT(my_library, element_access, critical, "index out of range", index < size());
```

An enforced check costs nothing beyond the test itself: the description passed to the handler is built at compile
time. It needs a C++23 compiler and standard library, and nothing else. It is a component of DD99XX (a C++ standard
library project), published here on its own; the allocators of
[`dd99xx_allocators`](https://github.com/Delta-dev-99/dd99xx_allocators) use it.

**Documentation:** [`docs/assertions.md`](docs/assertions.md): configuring a build, how an assertion's behaviour is
decided, handling failures, writing assertions.

## Using it

### With CMake

From the repository, at a release tag (an installed package is used instead if `find_package` finds one):

```cmake
include(FetchContent)
FetchContent_Declare(
    dd99xx_assertion
    GIT_REPOSITORY https://github.com/Delta-dev-99/dd99xx_assertion.git
    GIT_TAG v0.5.3
    FIND_PACKAGE_ARGS 0.5.3 CONFIG
)
FetchContent_MakeAvailable(dd99xx_assertion)

target_link_libraries(my_target PRIVATE dd99xx::assertion)
```

Or install it (`cmake -B build && cmake --install build --prefix <prefix>`) and use
`find_package(dd99xx_assertion 0.5.3 CONFIG REQUIRED)`. CMake 3.24 or newer. The settings are cache
variables of the project that uses it, e.g. `-DDD99XX_ASSERTION_PRESET=hardened`. Linking `dd99xx::assertion` also
links the weak default handler.

### With Bazel

```starlark
bazel_dep(name = "dd99xx_assertion", version = "0.5.3")
git_override(  # until the module is in a registry
    module_name = "dd99xx_assertion",
    remote = "https://github.com/Delta-dev-99/dd99xx_assertion.git",
    tag = "v0.5.3",
)
```

and depend on `@dd99xx_assertion//:assertion`. Bazel 9; build with `--cxxopt=-std=c++23`. The settings are build
flags, e.g. `--@dd99xx_assertion//:preset=hardened`.

## Releases

Versions follow SemVer; before 1.0 the API may change between minor versions. The failure handler,
`dd99xx::assertion::assertion_failed`, is deliberately not in a version namespace, because programs replace it by
defining a function of that exact name; its signature and the layout of `assertion_info` therefore only change in a
major release.

This repository is generated from DD99XX, where the component is developed: issues are welcome here, and pull
requests are ported there.

## License

Licensed under the Apache License, Version 2.0 (`LICENSE`, `NOTICE`).
