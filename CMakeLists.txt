cmake_minimum_required(VERSION 3.27)

# Project Name
project(GP1_Raytracer)

# Use C++20
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(
    FlyFish
    GIT_REPOSITORY https://github.com/fdlombae/FlyFish.git
    GIT_TAG main
)
FetchContent_MakeAvailable(FlyFish)

FetchContent_Declare(
    nlohmann_json
    GIT_REPOSITORY https://github.com/nlohmann/json.git
    GIT_TAG v3.11.3
)
FetchContent_MakeAvailable(nlohmann_json)

add_subdirectory(project)