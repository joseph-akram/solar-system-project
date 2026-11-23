# Changelog

All notable changes to this project are documented here.
The format follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/), and the project uses [Semantic Versioning](https://semver.org/).

## [1.1.0] - 2026-11-23

### Added
- Asteroid belt between Mars and Jupiter.
- Planet focus (keys `1`–`8`) with an information panel showing diameter, orbital period, and a short description.
- Mouse-wheel zoom (FreeGLUT builds; not available with the macOS GLUT framework).
- `O` toggles orbit lines and `H` toggles the help overlay.
- Unit tests for the planet catalogue, run with CTest.
- Continuous integration: build, unit tests, and a run-for-5-seconds smoke test on Linux.
- `README.md`, `CONTRIBUTING.md`, `CHANGELOG.md`, and `.editorconfig`.

### Changed
- Source moved to `src/main.cpp`, and the planet data to `src/planets.hpp`. The `stb_image.h` header moved to `third_party/`.
- Random star and asteroid placement uses `std::mt19937` with a fixed seed, so the layout is reproducible.
- The Sun's glow no longer writes to the depth buffer, so planets behind it stay visible.
- Labels are drawn without the depth test, so they are never hidden by the Sun's glow.
- Texture loading reports a missing file on stderr and uses a generated texture.

### Fixed
- Planets were tinted by the last `glColor` call because of `GL_COLOR_MATERIAL`. Textures now show their real colours.
- Sphere poles were on the Z axis while planets tilt and spin around Y. Spheres are now oriented correctly.
- Saturn's rings were rotated 90 degrees and drew vertically.
- Changing the simulation speed made planets jump, because the orbit angle was multiplied by the speed on every frame.
- Pressing `ESC` ran the texture cleanup twice, once directly and once through `atexit`.
- Texture rows are read with 1-byte alignment, so images whose row size is not a multiple of 4 load correctly.
- The zoom limit was 8 with Page Up but 10 with `W`. Both now use 10.
- The speed display showed six decimal places. It now shows one.
- Visual Studio: the project now sets C++17 explicitly and copies the textures after each build.

## [1.0.0] - Initial release

- Textured Sun and planets, Saturn's rings, Earth's Moon, orbit lines, labels, and an animated starfield.
- Camera rotation, panning, and zoom; pause and speed control.
- Visual Studio solution and project.
