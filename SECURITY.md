# Security policy

## Supported versions

`dd99xx_assertion` is before 1.0: only the newest release receives fixes. Fixes are not backported to older 0.x releases.

## Reporting a vulnerability

Please do not open a public issue for a security problem. Report it privately instead, through GitHub's private
vulnerability reporting: the **Report a vulnerability** button in this repository's
[Security tab](https://github.com/Delta-dev-99/dd99xx_assertion/security/advisories/new).

Memory-safety bugs count as security problems here: out-of-bounds or overlapping blocks, use after free, double
release, corrupted bookkeeping, or an assertion that fails to catch a precondition violation it is documented to
catch. If you are unsure whether something is a security problem, report it privately anyway.

A useful report includes the version (or commit), compiler and build mode, and a minimal program that shows the
problem.

## What to expect

This project is maintained by one person in their spare time, so the timelines below are goals, not guarantees:

- an acknowledgement within 7 days;
- a fix, or a plan for one, within 90 days, coordinated with you;
- credit in the advisory and the release notes, unless you prefer to stay anonymous.

Please keep the problem private until a fixed release is published or 90 days have passed, whichever comes first.
