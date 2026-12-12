cmake_minimum_required(VERSION 3.10)
project(point_position_to_segment)

include(${CMAKE_CURRENT_LIST_DIR}/../cmake/ExampleCommonSetup.cmake)
include(info.cmake)

find_package(Python COMPONENTS Interpreter Development REQUIRED)
include_directories("${Python_INCLUDE_DIRS}")

carpio_setup_example(TARGET main)
target_compile_features(main PRIVATE cxx_std_20)

target_link_libraries(main PUBLIC ${Python_LIBRARIES})

foo()
