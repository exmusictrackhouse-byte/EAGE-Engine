# EAGE - Etap 1: fizyka, kontroler postaci, kamera TPP, interakcje, animacje szkieletowe, nawigacja NPC.
# STATUS: ten plik NIE był uruchomiony (w środowisku autora nie było CMake). Kod z src/ i tests/ (bez Bullet)
# zbudowano i przetestowano bezpośrednio g++ (patrz docs/TEST_REPORT.md i scripts/build_and_run_gcc.sh).
cmake_minimum_required(VERSION 3.20)
project(eage_stage1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(EAGE_WITH_BULLET "Buduj backend Bullet (wymaga bullet3, np. z vcpkg)" ON)
option(EAGE_BUILD_TESTS "Buduj testy" ON)
option(EAGE_BUILD_EXAMPLES "Buduj demo konsolowe" ON)

add_library(eage_gameplay STATIC
    src/physics/SimpleWorld.cpp
    src/physics/CharacterController.cpp
    src/physics/CameraTPP.cpp
    src/physics/Interaction.cpp
    src/animation/Skeleton.cpp
    src/animation/Animator.cpp
    src/animation/CharacterAnimDriver.cpp
    src/ai/NavGrid.cpp
    src/ai/NpcAgent.cpp)
target_include_directories(eage_gameplay PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)

if(MSVC)
    # Celowo BEZ /arch:AVX / AVX2: i7-920 (Nehalem) ma tylko SSE4.2. Domyślny kod x64 używa SSE2.
    target_compile_options(eage_gameplay PUBLIC /W4 /permissive- /utf-8)
else()
    target_compile_options(eage_gameplay PUBLIC -Wall -Wextra)
endif()

if(EAGE_WITH_BULLET)
    # vcpkg: vcpkg install bullet3   (patrz docs/INTEGRATION.md, sekcja "Zależności")
    find_package(Bullet CONFIG REQUIRED)
    add_library(eage_physics_bullet STATIC src/physics/BulletWorld.cpp)
    target_include_directories(eage_physics_bullet PUBLIC ${BULLET_INCLUDE_DIRS})
    target_link_libraries(eage_physics_bullet PUBLIC eage_gameplay ${BULLET_LIBRARIES})
    target_compile_definitions(eage_physics_bullet PUBLIC EAGE_WITH_BULLET=1)
endif()

if(EAGE_BUILD_TESTS)
    enable_testing()
    set(EAGE_TEST_SOURCES tests/test_main.cpp tests/test_character.cpp tests/test_interaction.cpp
                          tests/test_animation.cpp tests/test_nav.cpp)
    add_executable(eage_tests ${EAGE_TEST_SOURCES})
    target_link_libraries(eage_tests PRIVATE eage_gameplay)
    add_test(NAME eage_tests COMMAND eage_tests)

    if(EAGE_WITH_BULLET)
        add_executable(eage_tests_bullet tests/test_main.cpp tests/test_bullet.cpp)
        target_link_libraries(eage_tests_bullet PRIVATE eage_physics_bullet)
        add_test(NAME eage_tests_bullet COMMAND eage_tests_bullet)
    endif()
endif()

if(EAGE_BUILD_EXAMPLES)
    add_executable(eage_console_demo examples/console_demo.cpp)
    target_link_libraries(eage_console_demo PRIVATE eage_gameplay)
endif()
