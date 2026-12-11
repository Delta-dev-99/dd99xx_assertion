"""Minimal user-defined build settings (no external dependency)."""

StringSettingInfo = provider(
    doc = "Value of a string build setting.",
    fields = {"value": "the string value of the setting"},
)

def _string_flag_impl(ctx):
    value = ctx.build_setting_value
    if ctx.attr.values and value not in ctx.attr.values:
        fail("invalid value '{}' for {}; allowed: {}".format(value, ctx.label, ", ".join(ctx.attr.values)))
    return [StringSettingInfo(value = value)]

string_flag = rule(
    implementation = _string_flag_impl,
    build_setting = config.string(flag = True),
    attrs = {
        "values": attr.string_list(doc = "Allowed values; any value is allowed when empty."),
    },
    doc = "A string build setting settable on the command line (`--//pkg:name=value`).",
)
