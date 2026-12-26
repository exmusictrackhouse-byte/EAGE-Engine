#!/usr/bin/env bash
# Buduje i uruchamia testy BEZ CMake i BEZ Bullet (backend referencyjny SimpleWorld). Linux/WSL/MSYS2 z g++ >= 11.
set -euo pipefail
cd "$(dirname "$0")/.."
CXX="${CXX:-g++}"
SRC="src/physics/SimpleWorld.cpp src/physics/CharacterController.cpp src/physics/CameraTPP.cpp src/physics/Interaction.cpp src/animation/Skeleton.cpp src/animation/Animator.cpp src/animation/CharacterAnimDriver.cpp src/ai/NavGrid.cpp src/ai/NpcAgent.cpp"
mkdir -p build
$CXX -std=c++20 -O2 -Wall -Wextra tests/test_main.cpp tests/test_character.cpp tests/test_interaction.cpp tests/test_animation.cpp tests/test_nav.cpp $SRC -o build/eage_tests
./build/eage_tests
if [ "${1:-}" = "sanitize" ]; then
  $CXX -std=c++20 -O1 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined tests/test_main.cpp tests/test_character.cpp tests/test_interaction.cpp tests/test_animation.cpp tests/test_nav.cpp $SRC -o build/eage_tests_asan
  ./build/eage_tests_asan
fi
$CXX -std=c++20 -O2 -Wall -Wextra examples/console_demo.cpp $SRC -o build/eage_console_demo
./build/eage_console_demo
