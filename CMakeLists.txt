cmake_minimum_required(VERSION 3.15)

project(ToguzKorgool LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
    add_compile_options(/utf-8)
endif()

set(SFML_DIR "D:/study apps/SFML-2.5.1/lib/cmake/SFML")

find_package(SFML 2.5 COMPONENTS graphics window system REQUIRED)

add_executable(ToguzKorgool
    src/main.cpp
    src/Board.cpp
    src/Game.cpp
    src/Pit.cpp
    src/Player.cpp
    src/Renderer.cpp
    src/UIButton.cpp
)

target_include_directories(ToguzKorgool PRIVATE include)

target_link_libraries(ToguzKorgool PRIVATE
    sfml-graphics
    sfml-window
    sfml-system
)

add_custom_command(TARGET ToguzKorgool POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
    "${CMAKE_CURRENT_SOURCE_DIR}/assets"
    "$<TARGET_FILE_DIR:ToguzKorgool>/assets"
)
