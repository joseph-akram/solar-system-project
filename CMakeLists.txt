cmake_minimum_required(VERSION 3.10)
project(SolarSystem CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

set(OpenGL_GL_PREFERENCE GLVND)
find_package(OpenGL REQUIRED)
find_package(GLUT REQUIRED)

add_executable(solar_system "SOLAR system.cpp")

target_include_directories(solar_system PRIVATE ${OPENGL_INCLUDE_DIR} ${GLUT_INCLUDE_DIR})
target_link_libraries(solar_system PRIVATE ${OPENGL_LIBRARIES} ${GLUT_LIBRARIES})

if(MSVC)
    target_compile_options(solar_system PRIVATE /W3)
else()
    target_compile_options(solar_system PRIVATE -Wall -Wextra)
endif()

# Make sure the textures/ folder always sits next to the built executable,
# so the program finds them no matter where the binary is run from.
add_custom_command(TARGET solar_system POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_CURRENT_SOURCE_DIR}/textures"
            "$<TARGET_FILE_DIR:solar_system>/textures"
    COMMENT "Copying textures next to the built executable"
)
