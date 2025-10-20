cmake_minimum_required(VERSION 3.10)
project(NeuroCache VERSION 0.6 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra -Wpedantic")

option(DEBUG "Enable Debug" OFF)
if(DEBUG)
	add_compile_options(
		-O0  #no optimization
		-g   #generate debug info
	)
endif(DEBUG)

# Demo target
add_executable(neurocache_demo examples/main.cpp)
target_include_directories(neurocache_demo PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

# set up CPM.cmake
if(CPM_SOURCE_CACHE)
	set(CPM_DOWNLOAD_LOCATION "${CPM_SOURCE_CACHE}/cpm/CPM.cmake")
elseif(DEFINED ENV{CPM_SOURCE_CACHE})
	set(CPM_DOWNLOAD_LOCATION "$ENV{CPM_SOURCE_CACHE}/cpm/CPM.cmake")
else()
	set(CPM_DOWNLOAD_LOCATION "${CMAKE_BINARY_DIR}/cmake/CPM.cmake")
endif()

include(${CPM_DOWNLOAD_LOCATION})
if(NOT (EXISTS ${CPM_DOWNLOAD_LOCATION}))
	message(STATUS "Downloading CPM.cmake to ${CPM_DOWNLOAD_LOCATION}")
	file(DOWNLOAD
    	https://github.com/cpm-cmake/CPM.cmake/releases/latest/download/CPM.cmake
    	${CPM_DOWNLOAD_LOCATION}
	)
endif()
option(gtest_disable_pthreads "Disable uses of pthreads in gtest." ON)
# Force dynamic linking since MSVC now links C runtimes dynamically by default
set(gtest_force_shared_crt on)
CPMAddPackage(
        NAME googletest
        GITHUB_REPOSITORY google/googletest
        GIT_TAG origin/main
        OPTIONS "gtest_forced_shared_crt ON CACHE BOOL FORCE"
    )

# GoogleTest

enable_testing()
add_executable(test_neurocache tests/test_neurocache.cpp)
target_include_directories(test_neurocache PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(test_neurocache PUBLIC GTest::gtest_main pthread )

if(NOT gtest_disable_pthreads)
     target_link_libraries(test_neurocache PUBLIC pthread)
endif(NOT gtest_disable_pthreads)

add_test(test_nc test_neurocache)