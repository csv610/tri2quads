cmake_minimum_required(VERSION 3.16)

project(QuadMesh LANGUAGES CXX)

enable_testing()

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(square_2_triangle square_2_triangle.cpp)

find_package(Boost REQUIRED)

add_library(quadmesher_core
  quadmesher.cpp
  off_io.cpp
)
target_include_directories(quadmesher_core PUBLIC
  ${CMAKE_CURRENT_SOURCE_DIR}
  ${Boost_INCLUDE_DIRS}
)

add_executable(perfect_matching_quadmesher
  perfect_matching_quadmesher.cpp
)
target_link_libraries(perfect_matching_quadmesher PRIVATE quadmesher_core)

add_executable(quadmesher_unit_test
  tests/quadmesher_unit_test.cpp
)
target_link_libraries(quadmesher_unit_test PRIVATE quadmesher_core)
add_test(NAME quadmesher_unit_test COMMAND quadmesher_unit_test)

add_executable(quadmesher_benchmark quadmesher_benchmark.cpp)
target_link_libraries(quadmesher_benchmark PRIVATE quadmesher_core)
