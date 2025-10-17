cmake_minimum_required(VERSION 3.10)
project(NeuroCache VERSION 0.1 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra -Wpedantic")

# add_library(neurocache
#     src/NeuroCache.cpp
#     src/EvictionEngine.cpp
#     src/EvictionPolicy.cpp
#     src/LearningRate.cpp
# )
# target_include_directories(neurocache PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

add_executable(neurocache_demo examples/main.cpp)
target_include_directories(neurocache_demo PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

enable_testing()
add_executable(test_basic tests/test_basic.cpp)
target_include_directories(test_basic PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
add_test(NAME basic_test COMMAND test_basic)