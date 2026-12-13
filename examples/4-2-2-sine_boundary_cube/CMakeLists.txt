cmake_minimum_required(VERSION 3.10)
project(sine_boundary_cube)

include(${CMAKE_CURRENT_LIST_DIR}/../cmake/ExampleCommonSetup.cmake)

find_package(Python COMPONENTS Interpreter Development REQUIRED)
find_package(OpenMP REQUIRED COMPONENTS CXX)
include_directories("${Python_INCLUDE_DIRS}")

carpio_setup_example(TARGET main)

target_link_libraries(main PUBLIC ${Python_LIBRARIES})
target_link_libraries(main PRIVATE OpenMP::OpenMP_CXX)
target_compile_definitions(main PRIVATE OPENMP)
