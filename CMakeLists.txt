cmake_minimum_required(VERSION 3.15)

project(ToguzKorgool LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(TOGUZ_BUILD_GAME "Build the game window (needs SFML)" ON)

if(MSVC)
    add_compile_options(/utf-8 /W4)
else()
    add_compile_options(-Wall -Wextra)
endif()

# Game rules. They do not depend on SFML.
add_library(ToguzKorgoolLogic STATIC
    src/Board.cpp
    src/Game.cpp
    src/Pit.cpp
    src/Player.cpp
)
target_include_directories(ToguzKorgoolLogic PUBLIC include)

include(CTest)
if(BUILD_TESTING)
    add_executable(ToguzKorgoolTests tests/logic_tests.cpp)
    target_link_libraries(ToguzKorgoolTests PRIVATE ToguzKorgoolLogic)
    add_test(NAME logic COMMAND ToguzKorgoolTests)
endif()

if(TOGUZ_BUILD_GAME)
    # Another SFML location: cmake -DSFML_DIR=<SFML folder>/lib/cmake/SFML
    find_package(SFML 2.5 COMPONENTS graphics window system REQUIRED
        HINTS "D:/study apps/SFML-2.5.1/lib/cmake/SFML"
    )

    add_executable(ToguzKorgool
        src/main.cpp
        src/Draw.cpp
        src/Renderer.cpp
        src/UIButton.cpp
    )
    target_link_libraries(ToguzKorgool PRIVATE
        ToguzKorgoolLogic
        sfml-graphics
        sfml-window
        sfml-system
    )

    add_custom_command(TARGET ToguzKorgool POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/assets"
        "$<TARGET_FILE_DIR:ToguzKorgool>/assets"
    )

    # Put SFML DLLs next to the program (CMake 3.21+).
    if(WIN32 AND NOT CMAKE_VERSION VERSION_LESS 3.21)
        set(dlls "$<TARGET_RUNTIME_DLLS:ToguzKorgool>")
        add_custom_command(TARGET ToguzKorgool POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E
            "$<IF:$<BOOL:${dlls}>,copy_if_different;${dlls};$<TARGET_FILE_DIR:ToguzKorgool>,true>"
            COMMAND_EXPAND_LISTS
        )
    endif()
endif()
