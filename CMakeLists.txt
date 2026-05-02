cmake_minimum_required(VERSION 3.16.3)
project(api8_demo LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

add_executable(api8_demo
        src/main.cpp
        src/core/window.cpp
        include/core/window.h
        src/graphics/renderer.cpp
        include/graphics/renderer.h
        src/core/shader.cpp
        include/core/shader.h
        src/core/file.cpp
        include/core/file.h
        src/core/stb_image_impl.cpp
        src/demo/soundTrack.cpp
        include/demo/soundTrack.h
        include/demo/uniformRegistry.h
        src/demo/uniformRegistry.cpp
        include/demo/uniformSerializer.h
        src/demo/uniformSerializer.cpp
        include/editor/editor.h
        src/editor/editor.cpp
        include/editor/transport.h
        include/graphics/texture.h
        src/graphics/texture.cpp
)

find_package(PkgConfig REQUIRED)
pkg_check_modules(GLFW REQUIRED glfw3)
find_package(OpenGL REQUIRED)
find_package(GLEW REQUIRED)

add_library(imgui STATIC
        vendor/imgui/imgui.cpp
        vendor/imgui/imgui_draw.cpp
        vendor/imgui/imgui_tables.cpp
        vendor/imgui/imgui_widgets.cpp
        vendor/imgui/backends/imgui_impl_glfw.cpp
        vendor/imgui/backends/imgui_impl_opengl3.cpp
)

target_include_directories(imgui PUBLIC
        vendor/imgui
        vendor/imgui/backends
        ${GLFW_INCLUDE_DIRS}
)

target_compile_definitions(api8_demo PRIVATE
        GLEW_STATIC
        ASSETS_PATH="${CMAKE_SOURCE_DIR}/assets/"
)

target_include_directories(api8_demo PRIVATE
        ${GLFW_INCLUDE_DIRS}
        ${CMAKE_SOURCE_DIR}/include
        ${CMAKE_SOURCE_DIR}/include/core
        ${CMAKE_SOURCE_DIR}/include/demo
        ${CMAKE_SOURCE_DIR}/include/editor
        ${CMAKE_SOURCE_DIR}/src
        ${CMAKE_SOURCE_DIR}/src/core
        ${CMAKE_SOURCE_DIR}/vendor/bass
        ${CMAKE_SOURCE_DIR}/vendor/stb
)

target_link_libraries(api8_demo PRIVATE
        ${GLFW_LIBRARIES}
        OpenGL::GL
        GLEW::GLEW
        bass
        imgui
        dl
)

add_custom_command(TARGET api8_demo POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory
        "$<TARGET_FILE_DIR:api8_demo>/assets"
        COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_SOURCE_DIR}/assets"
        "$<TARGET_FILE_DIR:api8_demo>/assets"
        COMMENT "Copying assets to build directory"
)

option(DEMO_RELEASE "Build without editor" ON)

if(DEMO_RELEASE)
    target_compile_definitions(api8_demo PRIVATE DEMO_RELEASE)
endif()