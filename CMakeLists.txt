cmake_minimum_required(VERSION 3.15)
project(nightmare LANGUAGES C CXX)

set(BUILD_SHARED_LIBS OFF CACHE BOOL "Build static raylib" FORCE)
set(BUILD_EXAMPLES OFF CACHE BOOL "Skip raylib examples" FORCE)
add_subdirectory(third_party/raylib)

set(game_rules src/Rewards.cpp src/Player.cpp src/Enemy.cpp src/Weapon.cpp src/Dungeon.cpp src/Exploration.cpp)
add_executable(nightmare src/main.cpp src/Shrine.cpp src/Shrine.h ${game_rules} src/Player.h src/Balance.h
    src/Viewport.h src/Visuals.h src/WindowFit.h src/WindowFit.cpp
    src/Watcher.cpp src/Watcher.h
    src/Menu.cpp src/Menu.h src/Language.cpp src/Language.h
    src/Interface.cpp src/Interface.h src/Layout.h src/Minimap.h src/Minimap.cpp src/MinimapArt.cpp
    src/Hunter.cpp src/Hunter.h
    src/EnemyArt.cpp src/EnemyArt.h
    src/Weapon.h src/WeaponData.h src/Enemy.h src/Room.h src/Upgrade.h src/PixelArt.h)
set_target_properties(nightmare PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED ON)
target_link_libraries(nightmare PRIVATE raylib)
if(MSVC)
    target_compile_options(nightmare PRIVATE /utf-8)
endif()

enable_testing()
# Numeric rules only. Balance.h uses raylib types, but no library or window is needed.
add_executable(balance_tests tests/BalanceTests.cpp)
target_include_directories(balance_tests PRIVATE src third_party/raylib/src)
target_compile_features(balance_tests PRIVATE cxx_std_17)
add_test(NAME balance COMMAND balance_tests)

add_executable(viewport_tests tests/ViewportTests.cpp ${game_rules})
target_include_directories(viewport_tests PRIVATE src)
target_compile_features(viewport_tests PRIVATE cxx_std_17)
target_link_libraries(viewport_tests PRIVATE raylib)
add_test(NAME viewport COMMAND viewport_tests)

add_executable(room_tests tests/RoomTests.cpp ${game_rules})
target_include_directories(room_tests PRIVATE src)
target_compile_features(room_tests PRIVATE cxx_std_17)
target_link_libraries(room_tests PRIVATE raylib)
add_test(NAME arena_room COMMAND room_tests)

# Standalone V1 map rules, independent of the game window and raylib.
add_executable(dungeon_tests tests/DungeonTests.cpp src/Dungeon.cpp src/Dungeon.h)
target_include_directories(dungeon_tests PRIVATE src)
target_compile_features(dungeon_tests PRIVATE cxx_std_17)
add_test(NAME dungeon COMMAND dungeon_tests)

add_executable(exploration_tests tests/ExplorationTests.cpp ${game_rules})
target_include_directories(exploration_tests PRIVATE src)
target_compile_definitions(exploration_tests PRIVATE FIXED_LAYOUT)
target_compile_features(exploration_tests PRIVATE cxx_std_17)
target_link_libraries(exploration_tests PRIVATE raylib)
add_test(NAME exploration COMMAND exploration_tests)

add_executable(minimap_tests tests/MinimapTests.cpp src/Minimap.cpp ${game_rules})
target_include_directories(minimap_tests PRIVATE src)
target_compile_definitions(minimap_tests PRIVATE FIXED_LAYOUT)
target_compile_features(minimap_tests PRIVATE cxx_std_17)
target_link_libraries(minimap_tests PRIVATE raylib)
add_test(NAME minimap COMMAND minimap_tests)

add_executable(campaign_tests tests/RunTests.cpp src/Minimap.cpp ${game_rules})
target_include_directories(campaign_tests PRIVATE src)
target_compile_definitions(campaign_tests PRIVATE FIXED_LAYOUT)
target_compile_features(campaign_tests PRIVATE cxx_std_17)
target_link_libraries(campaign_tests PRIVATE raylib)
add_test(NAME ten_floor_run COMMAND campaign_tests)

add_executable(reward_tests tests/RewardTests.cpp src/Minimap.cpp ${game_rules})
target_include_directories(reward_tests PRIVATE src)
target_compile_definitions(reward_tests PRIVATE FIXED_LAYOUT)
target_compile_features(reward_tests PRIVATE cxx_std_17)
target_link_libraries(reward_tests PRIVATE raylib)
add_test(NAME rewards COMMAND reward_tests)

add_executable(weapon_tests tests/WeaponTests.cpp ${game_rules})
target_include_directories(weapon_tests PRIVATE src)
target_compile_definitions(weapon_tests PRIVATE FIXED_LAYOUT)
target_compile_features(weapon_tests PRIVATE cxx_std_17)
target_link_libraries(weapon_tests PRIVATE raylib)
add_test(NAME weapons COMMAND weapon_tests)

add_executable(menu_tests tests/MenuTests.cpp src/Menu.cpp src/Language.cpp ${game_rules})
target_include_directories(menu_tests PRIVATE src)
target_compile_features(menu_tests PRIVATE cxx_std_17)
target_link_libraries(menu_tests PRIVATE raylib)
if(MSVC)
    target_compile_options(menu_tests PRIVATE /utf-8)
endif()
add_test(NAME menus COMMAND menu_tests)
