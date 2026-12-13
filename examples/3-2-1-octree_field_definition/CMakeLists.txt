cmake_minimum_required(VERSION 3.12)
project(octree_field_definition LANGUAGES CXX)

include(${CMAKE_CURRENT_LIST_DIR}/../cmake/ExampleCommonSetup.cmake)
find_package(Python COMPONENTS Interpreter Development REQUIRED)

carpio_setup_example(TARGET main)
target_link_libraries(main PRIVATE Python::Python)
