# 3D Solar System

[![CI](https://github.com/joseph-akram/solar-system-project/actions/workflows/ci.yml/badge.svg)](https://github.com/joseph-akram/solar-system-project/actions/workflows/ci.yml)
[![License: MIT](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)
![C++17](https://img.shields.io/badge/C%2B%2B-17-00599C.svg)

An interactive, textured 3D model of the Solar System written in C++ with OpenGL and FreeGLUT. Watch the planets orbit the Sun, follow any planet with an information panel, and explore the asteroid belt, Saturn's rings, and Earth's Moon.

> **نظرة عامة بالعربية:** مشروع محاكاة ثلاثية الأبعاد للنظام الشمسي بلغة C++ و OpenGL. يعرض الشمس والكواكب الثمانية وقمر الأرض وحزام الكويكبات بخرائط ملمس حقيقية، ويتيح تتبع أي كوكب بلوحة معلومات، والتحكم الكامل بالكاميرا وسرعة المحاكاة. تعليمات البناء والتحكم موجودة أدناه.

![The Solar System](docs/screenshot.png)

![Following Earth, with its information panel](docs/focus-earth.png)

## Features

- Textured Sun, eight planets, and Earth's Moon
- Asteroid belt between Mars and Jupiter
- Saturn's rings with alpha transparency
- **Planet focus:** press `1`–`8` to follow a planet, with a panel showing its diameter, orbital period, and a short description
- Orbit paths, planet labels, and a Sun glow with atmospheric halos
- Free camera: rotate, pan, and zoom with the mouse or keyboard
- Simulation control: pause/resume and speed from 0.2× to 4.0×
- Unit tests for the planet data, run with CTest

## Requirements

- A C++17 compiler (GCC, Clang, or MSVC)
- OpenGL with GLU (the fixed-function pipeline; no shaders)
- **FreeGLUT** on Linux and Windows, or the **GLUT** framework on macOS
- **CMake 3.10+**, or **Visual Studio 2022** for the included solution

## Building and running

### Linux (Ubuntu / Debian)

```bash
sudo apt install build-essential cmake freeglut3-dev libglu1-mesa-dev

cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/solar_system
```

CMake copies the `textures/` folder next to the executable. The program also works when started from the repository root.

### macOS

Install CMake (for example with `brew install cmake`), then run the same commands. OpenGL and GLUT come with the system. *This configuration is not yet verified by CI.*

### Windows (Visual Studio 2022)

1. Open `SOLAR system.sln`.
2. Let NuGet restore the `freeglut` package (or right-click the solution and choose **Restore NuGet Packages**).
3. Choose `x64` and `Debug` or `Release`, then build and run.

The post-build step copies `textures/` next to the executable.

### Running the tests

```bash
cd build
ctest --output-on-failure
```

## Controls

| Input | Action |
| --- | --- |
| Left mouse drag | Rotate the camera |
| Right mouse drag | Pan the camera |
| Mouse wheel | Zoom in and out (not available on macOS) |
| Arrow keys | Pan the camera |
| `W` / `Page Up` | Zoom in |
| `S` / `Page Down` | Zoom out |
| `Home` | Reset the camera |
| `1` – `8` | Follow a planet (Mercury to Neptune) |
| `0` | Return to the free view |
| `Space` | Pause / resume |
| `+` / `-` | Faster / slower (0.2× to 4.0×) |
| `R` | Reset the camera and the speed |
| `L` | Toggle planet labels |
| `O` | Toggle orbit lines |
| `H` | Toggle the help overlay |
| `Esc` | Quit |

## Textures

Image files live in `textures/`. The program looks for these names:

| File | Used for |
| --- | --- |
| `sun.jpg` | Sun |
| `mercury.jpg`, `venus.jpg`, `earth.jpg`, `mars.jpg`, `jupiter.jpg`, `saturn.jpg`, `uranus.jpg`, `neptune.jpg` | Planets |
| `saturn_rings.png` | Saturn's rings (RGBA; the alpha channel controls transparency) |
| `moon.jpg` | Earth's Moon (optional; not included, so a generated texture is used) |

Equirectangular (2:1) images such as 2048×1024 work best. A missing file prints a warning and a generated texture is used, so the program still runs.

## Project structure

```
.
├── src/
│   ├── main.cpp            # Rendering, camera, input, and scene setup
│   └── planets.hpp         # Planet catalogue (no OpenGL dependency)
├── tests/
│   └── test_planets.cpp    # Unit tests for the catalogue (run with CTest)
├── third_party/
│   └── stb_image.h         # Image loader by Sean Barrett (public domain)
├── textures/               # Planet, Sun, and ring images
├── docs/                   # Screenshots used in this README
├── .github/workflows/      # Continuous integration
├── CMakeLists.txt          # Cross-platform build
├── SOLAR system.sln        # Visual Studio solution
├── SOLAR system.vcxproj    # Visual Studio project
├── CHANGELOG.md
├── CONTRIBUTING.md
└── LICENSE
```

## Implementation notes

- **Planet data** (radius, distance, speed, tilt, and the reference diameters and periods) is in `src/planets.hpp`. Adding a planet means adding an entry to the catalogue and a texture file.
- **Simulation time** advances by `speed × step` inside the timer. Changing the speed never makes planets jump to a new position.
- **Follow mode** aims the camera at the planet's current position each frame, so the planet stays centred while it orbits.
- **Sphere orientation:** `gluSphere` puts its poles on the Z axis, so spheres are rotated so the poles point along Y, the axis planets tilt and spin around.

## Known limitations

- **Not to scale.** Distances, sizes, and speeds are stylised so the system fits on screen. The info panel says so.
- **Partial catalogue.** Pluto, comets, and moons other than Earth's are not modelled.
- **Ring texture.** The included `saturn_rings.png` is a single flat colour, so the rings look darker than real ones. Replacing the image improves them.
- **Platform coverage.** Linux is built and tested in CI. The Visual Studio and macOS configurations are provided but are not yet covered by CI.

## Contributing

Contributions are welcome. See [CONTRIBUTING.md](CONTRIBUTING.md) for the workflow and coding style, and [CHANGELOG.md](CHANGELOG.md) for the release history.

## Credits and license

- `third_party/stb_image.h` by Sean Barrett, released into the public domain.
- The planet and ring images in `textures/` have no source or license recorded in this repository. Check their licenses before reusing them outside this project.
- Reference values (diameters and orbital periods) are standard published figures, rounded for display.
- Released under the [MIT License](LICENSE).

---

## 📄 License

This project is licensed under the **MIT License**. See the [LICENSE](LICENSE) file for details.

---
## 👤 Author

**Joseph Akram**
* **GitHub:** [@joseph-akram](https://github.com/joseph-akram)
* **LinkedIn:** [linkedin.com/in/josephakram](https://www.linkedin.com/in/josephakram)

If this project sparked an idea, helped your workflow, or caught your eye, drop a ⭐ on the repo and hit **Follow** for more builds in machine learning and risk analytics.
