# 3D Solar System (OpenGL)

A real-time, textured 3D model of the Solar System written in C++ with OpenGL and FreeGLUT. The Sun and all eight planets orbit in 3D, Earth has its Moon, Saturn has its rings, and you can freely rotate, pan, zoom, pause, and speed up the simulation.

> **نظرة عامة بالعربية:** مشروع محاكاة ثلاثية الأبعاد للنظام الشمسي مكتوب بلغة C++ باستخدام OpenGL وFreeGLUT. يعرض الشمس والكواكب الثمانية وقمر الأرض بخرائط ملمس حقيقية، مع حلقات زحل، وتحكم كامل بالكاميرا وبسرعة المحاكاة. تعليمات البناء والتحكم موجودة أدناه.

![Solar system screenshot](docs/screenshot.png)

## Features

- Textured Sun, eight planets, and Earth's Moon
- Saturn's rings with alpha transparency
- Orbit paths, planet name labels (toggleable)
- Sun glow and atmospheric halos around planets
- Twinkling starfield
- Free camera: rotate, pan, and zoom
- Simulation control: pause/resume and speed from 0.2× to 4.0×
- Procedurally generated fallback textures when an image file is missing

## Requirements

- A C++14-or-newer compiler (the CMake and Visual Studio configurations use C++17)
- OpenGL with GLU (the fixed-function pipeline; no shaders needed)
- **FreeGLUT** on Linux and Windows, or the system **GLUT** framework on macOS
- **CMake 3.10+** for the cross-platform build, or **Visual Studio 2022** for the included solution

The project has been built and run on Linux (GCC 13, FreeGLUT 3.4, Mesa). See [Known limitations](#known-limitations).

## Building and running

### Linux (Ubuntu / Debian)

```bash
sudo apt install build-essential cmake freeglut3-dev libglu1-mesa-dev

cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/solar_system
```

CMake copies the `textures/` folder next to the executable automatically.

### macOS

Install CMake (for example with `brew install cmake`), then run the same commands as above. OpenGL and GLUT come with the system frameworks.

### Windows (Visual Studio 2022)

1. Open `SOLAR system.sln`.
2. Let NuGet restore the `freeglut` package (or right-click the solution and choose **Restore NuGet Packages**).
3. Choose `x64` and `Debug` or `Release`, then build and run.

The post-build step copies `textures/` next to the generated `.exe`.

## Controls

| Input | Action |
| --- | --- |
| Left mouse drag | Rotate the camera |
| Right mouse drag | Pan the camera |
| Arrow keys | Pan the camera |
| `W` / `Page Up` | Zoom in |
| `S` / `Page Down` | Zoom out |
| `Home` | Reset the camera position |
| `Space` | Pause / resume the simulation |
| `+` / `-` | Increase / decrease simulation speed (0.2× to 4.0×) |
| `L` | Toggle planet labels |
| `R` | Reset camera and speed |
| `Esc` | Quit |

## Textures

Image files live in the `textures/` folder. The program looks for these names:

| File | Used for |
| --- | --- |
| `sun.jpg` | Sun |
| `mercury.jpg`, `venus.jpg`, `earth.jpg`, `mars.jpg`, `jupiter.jpg`, `saturn.jpg`, `uranus.jpg`, `neptune.jpg` | Planets |
| `saturn_rings.png` | Saturn's rings (RGBA; the alpha channel controls transparency) |
| `moon.jpg` | Earth's Moon (**optional**; not included, so a generated texture is used) |

Equirectangular (2:1) images such as 2048×1024 work best. If a file is missing, the console prints a `Missing: ...` message and a procedural texture is used instead, so the program still runs.

## How it works

- The entire application is in `SOLAR system.cpp`: scene setup, texture loading, rendering, and input handling.
- Planet parameters (radius, orbital distance, orbital speed, axial tilt, spin speed, and more) are defined in `initPlanets()`. To add a planet, add an entry there and load its texture in `loadAllTextures()`.
- Simulation time is accumulated in `update()` and scaled by the current speed. Changing the speed therefore never makes planets jump to a new position.

## Project structure

```
.
├── SOLAR system.cpp          # Application source (rendering, input, scene setup)
├── stb_image.h               # Image loader (public domain, third-party)
├── CMakeLists.txt            # Cross-platform build (Linux / macOS / Windows)
├── SOLAR system.sln          # Visual Studio solution
├── SOLAR system.vcxproj      # Visual Studio project
├── packages.config           # NuGet dependency (freeglut)
├── textures/                 # Planet, Sun, and ring textures
├── docs/screenshot.png       # Screenshot used in this README
├── LICENSE
└── README.md
```

## Known limitations

- **Not to scale.** Distances, body sizes, and orbital speeds are stylized so the whole system fits on screen.
- **Partial catalogue.** Pluto, the asteroid belt, and comets are not modelled.
- **Keyboard zoom only.** The mouse wheel is not handled.
- **Missing Moon texture.** `textures/moon.jpg` is not included, so the Moon uses a generated texture.
- **Tested platforms.** The Linux build has been verified. The Visual Studio and macOS configurations are provided but have not been verified yet.

## Credits and license

- `stb_image.h` by Sean Barrett, released into the public domain (see the header of the file).
- The planet and ring images in `textures/` have no source or license recorded in this repository. Verify their licenses before reusing them outside this project.
- Released under the [MIT License](LICENSE).
