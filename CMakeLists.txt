cmake_minimum_required(VERSION 3.10)

project(SolarSystem
    VERSION 1.1.0
    DESCRIPTION "Interactive 3D solar system with OpenGL"
    LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

option(SOLAR_BUILD_TESTS "Build the unit tests" ON)

# ---------------------------------------------------------------------------
# Application
# ---------------------------------------------------------------------------

set(OpenGL_GL_PREFERENCE GLVND)
find_package(OpenGL REQUIRED)
find_package(GLUT REQUIRED)

add_executable(solar_system src/main.cpp src/planets.hpp third_party/stb_image.h)

target_include_directories(solar_system PRIVATE ${OPENGL_INCLUDE_DIR} ${GLUT_INCLUDE_DIR})
target_link_libraries(solar_system PRIVATE ${OPENGL_LIBRARIES} ${GLUT_LIBRARIES})

if(MSVC)
    target_compile_options(solar_system PRIVATE /W3)
else()
    target_compile_options(solar_system PRIVATE -Wall -Wextra -Wpedantic)
endif()

# Copy the textures next to the executable so the program runs from any directory.
add_custom_command(TARGET solar_system POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_CURRENT_SOURCE_DIR}/textures"
            "$<TARGET_FILE_DIR:solar_system>/textures"
    COMMENT "Copying textures next to the executable")

# ---------------------------------------------------------------------------
# Tests (no OpenGL needed)
# ---------------------------------------------------------------------------

if(SOLAR_BUILD_TESTS)
    enable_testing()
    add_executable(test_planets tests/test_planets.cpp src/planets.hpp)
    if(NOT MSVC)
        target_compile_options(test_planets PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME planet_catalogue COMMAND test_planets)
endif()
