// SPDX-FileCopyrightText: 2026 dd99
// SPDX-License-Identifier: Apache-2.0

#pragma once

// ********************
// *** NON STANDARD ***
// ********************
// Assertion failure handler. No dependencies.
// The facility lives in namespace `dd99xx::assertion` in every mode: the handler is a link-time customization point,
// so its name must not depend on the build mode.

namespace dd99xx::assertion
{
    struct assertion_info;

    // Called when an enforced assertion fails. Must not return.
    // The library provides a weak default definition that traps; define this function in your program to replace it
    // (for example to log the failure, or to call a kernel's panic routine).
    [[noreturn]] void assertion_failed(const assertion_info & info) noexcept;
}
