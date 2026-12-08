cmake_minimum_required(VERSION 3.20)
project(OpticalLensLoupe VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)

set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BUILD_GAMES OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
    raylib
    GIT_REPOSITORY https://github.com/raysan5/raylib.git
    GIT_TAG 5.5
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(raylib)

add_library(optics_engine STATIC
    src/OpticsEngine.cpp
    src/OpticsEngine.hpp
    src/OpticsConfig.hpp
)
target_include_directories(optics_engine PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)

add_executable(optical_lens_loupe
    src/main.cpp
    src/SceneRenderer.cpp
    src/SceneRenderer.hpp
    src/ReportGenerator.cpp
    src/ReportGenerator.hpp
)
target_link_libraries(optical_lens_loupe PRIVATE optics_engine raylib)

if(MSVC)
    target_compile_options(optics_engine PRIVATE /W4 /utf-8)
    target_compile_options(optical_lens_loupe PRIVATE /W4 /utf-8)
else()
    target_compile_options(optics_engine PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(optical_lens_loupe PRIVATE -Wall -Wextra -Wpedantic)
endif()

enable_testing()
add_executable(optics_engine_tests
    tests/OpticsEngineTests.cpp
)
target_link_libraries(optics_engine_tests PRIVATE optics_engine)
if(MSVC)
    target_compile_options(optics_engine_tests PRIVATE /W4 /utf-8)
else()
    target_compile_options(optics_engine_tests PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_test(NAME OpticsEngineUnitTests COMMAND optics_engine_tests)
