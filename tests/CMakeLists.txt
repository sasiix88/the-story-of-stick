# Unit tests: a standalone executable, independent of the game.
# Build and run with:  cmake --build build && ctest --test-dir build

add_executable(unit_tests
    unit_tests.cpp
    ../Characters/Actor.cpp
    ../Characters/Player.cpp
    ../Characters/Enemy.cpp
    ../Mechanics/Stats.cpp
    ../Mechanics/Progression.cpp
)

target_include_directories(unit_tests
    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/..
)

add_test(NAME unit_tests COMMAND unit_tests)
