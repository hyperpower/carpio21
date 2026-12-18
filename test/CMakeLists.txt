cmake_minimum_required(VERSION 3.10)

# Testing
################################
  # This adds another subdirectory, which has 'project(gtest)'
  #   add_subdirectory(${PROJECT_SOURCE_DIR}/third-party/googletest)

  enable_testing()

  # Include the gtest library. gtest_SOURCE_DIR is available due to
  # 'project(gtest)' above.
  include_directories(${gtest_SOURCE_DIR}/include ${gtest_SOURCE_DIR})
  include_directories(${PROJECT_SOURCE_DIR}/include)
  include_directories(${PROJECT_SOURCE_DIR}/test)
  # find Google Benchmark 
  # find_package(benchmark REQUIRED)
  ##############
  # Unit Tests -- Add test_gtest
  ##############
  set(Source
      test_gtest.cpp
      geometry/test_circle_box.cpp
      geometry/test_piecewise_linear.cpp
  )
  add_executable(TestGTest ${Source})

  # Standard linking to gtest stuff.
  # target_link_libraries(TestGTest PUBLIC gtest gtest_main benchmark::benchmark)
  target_link_libraries(TestGTest PUBLIC gtest gtest_main)

  # Extra linking for the project.
  # target_link_libraries(TestGTest add)

  # This is so you can do 'make test' to see all your tests run, instead of
  # manually running the executable runUnitTests to see those specific tests.
  add_test(NAME TestGTest COMMAND TestGTest)

  ## Uncomment here to run the test
  # add_subdirectory(algebra)
  # add_subdirectory(io)
  # add_subdirectory(utility)
  # add_subdirectory(substance)
  # add_subdirectory(geometry)
  add_subdirectory(octree)
  add_executable(SNorm structure/test_snorm.cpp)
  target_link_libraries(SNorm PRIVATE gtest gtest_main)
  add_test(NAME SNorm COMMAND SNorm)
  add_executable(SGhostValue structure/test_sghost_value.cpp)
  target_link_libraries(SGhostValue PRIVATE gtest gtest_main)
  add_test(NAME SGhostValue COMMAND SGhostValue)
  add_executable(SElvira structure/test_elvira.cpp)
  target_link_libraries(SElvira PRIVATE gtest gtest_main)
  add_test(NAME SElvira COMMAND SElvira)
#   add_subdirectory(structure)
  # add_subdirectory(domain)
  # add_subdirectory(equation)
