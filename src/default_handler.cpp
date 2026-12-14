// SPDX-FileCopyrightText: 2026 dd99
// SPDX-License-Identifier: Apache-2.0

// Weak default definition of the assertion failure handler. It traps: it cannot assume any output facility
// (freestanding). Programs replace it by defining dd99xx::assertion::assertion_failed themselves.
// Only the declaration is needed here, so this file compiles identically in every build mode.
#include <dd99xx/assertion/handler.hpp>



namespace dd99xx::assertion
{
    [[gnu::weak, gnu::cold, noreturn]]
    void assertion_failed(const assertion_info &) noexcept
    {
        __builtin_trap();
    }
}
