# Contributing to dd99xx_assertion

Thank you for considering a contribution. Bug reports, questions, portability reports and pull requests are all
welcome.

## How this repository works

`dd99xx_assertion` is the `assertion` component of DD99XX, published on its own. The repository is generated from DD99XX
at each release, so nothing is committed to it directly:

- **Issues** are handled here.
- **Pull requests** are reviewed here, then ported into DD99XX instead of being merged. Your commits keep you as
  their author and keep your sign-off, and the change appears here with the next release, which credits you.
  The pull request is then closed with a link to that release.

For anything larger than a small fix, please open an issue first, so that we can agree on the approach before you
spend time on it.

## Building and testing

With CMake (3.24 or newer):

```sh
cmake -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build -j
ctest --test-dir build --output-on-failure
```

With Bazel:

```sh
bazel test //...
```

The dependencies on other DD99XX components are fetched by the build. CI runs both builds with Clang and GCC; please
run at least one of them locally before opening a pull request.

## What a change should look like

- C++23, building without warnings on Clang and GCC. Silence a warning only when it is a false positive, never by
  hiding a real problem.
- No hidden allocations, and no `throw` outside the few documented opt-in features that exist to throw. Code must
  keep working in freestanding builds.
- Preconditions are checked with the component's assertions, not with run-time error paths that cost every caller.
- New behaviour comes with tests; bug fixes come with a test that failed before the fix.
- Keep each commit focused on one change, with a message that says what changed and why.

## Licence and sign-off

This project is licensed under the [Apache License 2.0](LICENSE). By submitting a contribution you agree that it is
licensed under the same terms (section 5 of the licence).

Every commit must be signed off, certifying the [Developer Certificate of Origin 1.1](https://developercertificate.org/):
that you wrote the change, or otherwise have the right to submit it under this project's licence. Sign off with
`git commit -s`, which adds a line like this to the commit message:

```
Signed-off-by: Your Name <your.email@example.com>
```

Use a name you are known by and an email address that reaches you; anonymous contributions cannot be accepted. To
sign off commits you already made, run `git rebase --signoff <base>` and force-push the branch.
