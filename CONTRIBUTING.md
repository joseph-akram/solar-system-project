# Contributing

Thanks for your interest in improving the Solar System simulation.

## Getting started

1. Fork the repository and clone your fork.
2. Install the dependencies listed in the [README](README.md#building-and-running).
3. Build and run the tests:

   ```bash
   cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
   cmake --build build
   (cd build && ctest --output-on-failure)
   ```

## Making a change

- Keep each pull request focused on one change.
- Add or update a unit test in `tests/` when you change planet data or other logic that does not need OpenGL.
- Make sure the project builds with no new warnings. The CMake configuration already enables `-Wall -Wextra -Wpedantic`.
- Describe what changed and why in the pull request. For visual changes, include a screenshot.
- Add a line to `CHANGELOG.md` under *Unreleased*.

## Coding style

- C++17. Four spaces for indentation, no tabs. The `.editorconfig` file sets this up.
- Functions and variables use `camelCase`. Types use `PascalCase`. Constants use a `k` prefix, for example `kPi`.
- Keep OpenGL calls out of `src/planets.hpp`, so the data stays testable without a display.
- Prefer small functions and clear names over comments. Use comments to explain *why*, not *what*.

## Reporting bugs

Open an issue with your operating system, compiler, OpenGL driver if known, the steps to reproduce, and what you expected to happen.
