cmake_minimum_required(VERSION 3.15)
project(nightmare LANGUAGES C CXX)

set(BUILD_SHARED_LIBS OFF CACHE BOOL "Build static raylib" FORCE)
set(BUILD_EXAMPLES OFF CACHE BOOL "Skip raylib examples" FORCE)
add_subdirectory(third_party/raylib)

add_executable(nightmare src/main.cpp src/Shrine.cpp src/Shrine.h src/Player.cpp src/Player.h src/Balance.h
    src/Watcher.cpp src/Watcher.h
    src/Interface.cpp src/Interface.h
    src/Hunter.cpp src/Hunter.h
    src/EnemyArt.cpp src/EnemyArt.h
    src/Weapon.cpp src/Weapon.h src/Enemy.cpp src/Enemy.h src/Room.h src/Upgrade.h src/PixelArt.h)
set_target_properties(nightmare PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED ON)
target_link_libraries(nightmare PRIVATE raylib)
