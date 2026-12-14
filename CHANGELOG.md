# Changelog of dd99xx_assertion

One section per release, newest first. Versions follow Semantic Versioning: before 1.0, a minor version may
break the API and the ABI. Each release is also a tag `vX.Y.Z` of this repository.

## 0.5.3

- the mirrors' CI runs once per release, not twice
- NOTICE files name the right years and drop the self-attribution line
- SPDX tags in every C++ file of the published components
- CONTRIBUTING, SECURITY, CODE_OF_CONDUCT and CHANGELOG in every public repository
- each public README shows its repository's CI status badge

## 0.5.2

No change to the assertion facility. Its test support gains
dd99xx_test::keep(value), which keeps a call the optimizer could otherwise
remove (a call made only to trigger an assertion).

## 0.5.1

Documentation only: DD99XX_ASSERT_FAIL is for operations that are specified
to check, such as at() or value(). DD99XX never throws: where the standard
specifies an exception, the failure is reported through the handler instead.
No code changes.

## 0.5.0

First release of DD99XX's assertion facility on its own: checks configured
per kind and severity once per build, a replaceable failure handler, a CMake
package and a Bazel module.
