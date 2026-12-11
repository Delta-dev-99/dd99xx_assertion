"""Turns the assertion build settings into preprocessor definitions for the whole build. Used by the assertion component.

Every target that uses the assertion facility depends on this rule's target, so all translation units of a build see
the same configuration.
"""

load("@rules_cc//cc/common:cc_common.bzl", "cc_common")
load("@rules_cc//cc/common:cc_info.bzl", "CcInfo")
load("//bazel:build_settings.bzl", "StringSettingInfo")

_PRESETS = {"critical": "1", "debug": "3", "hardened": "2", "none": "0"}

# Preset used when `preset` is left at `default`: chosen from Bazel's compilation mode (`-c`), so the result does
# not depend on whether the toolchain defines NDEBUG.
_MODE_PRESETS = {"dbg": "debug", "fastbuild": "debug", "opt": "critical"}
_SEVERITIES = {"critical": "4", "high": "3", "low": "1", "medium": "2", "none": "5"}
_SEMANTICS = {"assume": "1", "enforce": "3", "ignore": "0", "quick": "2"}

def _value(attr):
    return attr[StringSettingInfo].value

def _kind_overrides(text):
    """Validates `kind=semantic,kind=semantic` and returns it unchanged."""
    if not text:
        return text
    for item in text.split(","):
        parts = item.split("=")
        if len(parts) != 2 or not parts[0] or parts[1] not in _SEMANTICS:
            fail("invalid kind override '{}': expected kind=semantic with semantic in {}".format(item, ", ".join(_SEMANTICS)))
        for c in parts[0].elems():
            if not (c.isalnum() or c == "_"):
                fail("invalid assertion kind name '{}'".format(parts[0]))
    return text

def _assertion_config_impl(ctx):
    defines = []
    preset = _value(ctx.attr.preset)
    if preset == "default":
        preset = _MODE_PRESETS.get(ctx.var["COMPILATION_MODE"], "debug")
    defines.append("DD99XX_ASSERT_PRESET=" + _PRESETS[preset])
    min_severity = _value(ctx.attr.min_severity)
    if min_severity != "default":
        defines.append("DD99XX_ASSERT_MIN_SEVERITY=" + _SEVERITIES[min_severity])
    expensive = _value(ctx.attr.expensive)
    if expensive != "default":
        defines.append("DD99XX_ASSERT_EXPENSIVE=" + ("1" if expensive == "on" else "0"))
    defines.append("DD99XX_ASSERT_DISABLED_SEMANTIC=" + _SEMANTICS[_value(ctx.attr.disabled)])
    defines.append("DD99XX_ASSERT_ENFORCED_SEMANTIC=" + _SEMANTICS[_value(ctx.attr.enforced)])
    overrides = _kind_overrides(_value(ctx.attr.kind_overrides))
    if overrides:
        defines.append('DD99XX_ASSERT_KIND_OVERRIDES="{}"'.format(overrides))
    return [CcInfo(compilation_context = cc_common.create_compilation_context(defines = depset(defines)))]

dd99xx_assertion_config = rule(
    implementation = _assertion_config_impl,
    attrs = {
        "disabled": attr.label(providers = [StringSettingInfo], mandatory = True),
        "enforced": attr.label(providers = [StringSettingInfo], mandatory = True),
        "expensive": attr.label(providers = [StringSettingInfo], mandatory = True),
        "kind_overrides": attr.label(providers = [StringSettingInfo], mandatory = True),
        "min_severity": attr.label(providers = [StringSettingInfo], mandatory = True),
        "preset": attr.label(providers = [StringSettingInfo], mandatory = True),
    },
    provides = [CcInfo],
    doc = "Preprocessor definitions configuring the assertion facility, from its build settings.",
)
