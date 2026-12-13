cmake_minimum_required(VERSION 3.10)
project(jacobi_solver)

include(${CMAKE_CURRENT_LIST_DIR}/../cmake/ExampleCommonSetup.cmake)

cmake_policy(SET CMP0074 NEW)

option(ENABLE_OPENMP "Enable openmp" ON)
carpio_setup_example(TARGET main)
if(ENABLE_OPENMP)
    message(STATUS "========== LOOKING FOR OPENMP ==========")
    if(APPLE)
        message(STATUS "IN ======= MacOS ")
        if(CMAKE_C_COMPILER_ID MATCHES "Clang$")
            set(OpenMP_C_FLAGS "-Xpreprocessor -fopenmp")
            set(OpenMP_C_LIB_NAMES "omp")
            set(OpenMP_omp_LIBRARY omp)
        endif()

        if(CMAKE_CXX_COMPILER_ID MATCHES "Clang$")
            set(OpenMP_CXX_FLAGS "-Xpreprocessor -fopenmp")
            set(OpenMP_CXX_LIB_NAMES "omp")
            set(OpenMP_omp_LIBRARY omp)
        endif()
    endif()

    find_package(OpenMP REQUIRED COMPONENTS CXX)
    target_link_libraries(main PRIVATE OpenMP::OpenMP_CXX)
    target_compile_definitions(main PRIVATE OPENMP)
    if(APPLE)
        target_include_directories(main PRIVATE "/opt/homebrew/opt/libomp/include/")
    endif()

    carpio_setup_example(TARGET main_serial)
    add_custom_target(compare
        COMMAND main_serial --benchmark
        COMMAND main --benchmark
        DEPENDS main_serial main
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
        VERBATIM
    )
endif()
