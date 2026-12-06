cmake_minimum_required(VERSION 3.12)
project(polygon_clipping LANGUAGES CXX)

include(${CMAKE_CURRENT_LIST_DIR}/../cmake/ExampleCommonSetup.cmake)

carpio_setup_example(TARGET main)
target_compile_features(main PRIVATE cxx_std_20)
