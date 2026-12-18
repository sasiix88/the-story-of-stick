
cmake_minimum_required(VERSION 3.28)
project(TheStoryOfStick LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)

set(SFML_BUILD_AUDIO OFF CACHE BOOL "" FORCE)
set(SFML_BUILD_NETWORK OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
    SFML
    GIT_REPOSITORY https://github.com/SFML/SFML.git
    GIT_TAG 3.0.2
    GIT_SHALLOW TRUE
)

FetchContent_MakeAvailable(SFML)

add_executable(TheStoryOfStick
    game/main.cpp
    game/game.cpp
    Characters/Actor.cpp
    Characters/Player.cpp
    Characters/Enemy.cpp
    Characters/Pets.cpp
    Mechanics/Stats.cpp
    Mechanics/Progression.cpp
    Mechanics/StatsSheet.cpp
    Data/VariantData.cpp
    Systems/SpawnManager.cpp
)

target_include_directories(TheStoryOfStick
    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(TheStoryOfStick
    PRIVATE SFML::Graphics
)

# ---- Unit tests ----
# Built as a separate executable and registered with CTest, so the
# tests run independently of the game: ctest from the build directory.
enable_testing()
add_subdirectory(tests)
