
set(This Geometry)
set(Bezier Bezier)

include_directories(${PROJECT_SOURCE_DIR}/include)

set(Sources
    # test_box.cpp
    # test_error_area.cpp
    # test_polyon_clip.cpp
    test_intersection_2_segments.cpp
    test_clipping_segments.cpp
    # test_boolean_polygon.cpp
    # test_intersection_eclipse.cpp
    # test_line_circle.cpp
    # test_box3.cpp
    # test_point.cpp
    # test_affine.cpp
    # test_point_chain.cpp
    # test_ts.cpp
    # test_tri_tri.cpp
    # test_circle_box.cpp
    # test_piecewise_linear.cpp
    # test_seg_tri.cpp
    # test_predicate.cpp
    # test_polygon_partition.cpp
    # test_segment.cpp
    # test_ben_ott2.cpp
)
set(Sources_Bezier test_bezier.cpp)



find_package(Python COMPONENTS Interpreter Development)

# find_package(CGAL)

IF(Python_FOUND)
  INCLUDE_DIRECTORIES("${Python_INCLUDE_DIRS}")
ELSE()
  MESSAGE(FATAL_ERROR "Unable to find PythonLibs.")
ENDIF()
 
add_executable(${Bezier} ${Sources_Bezier})

if(Sources)
  add_executable(${This} ${Sources})
endif()

target_link_libraries(${Bezier} PUBLIC
    gtest_main
)
if(Sources)
  target_link_libraries(${This} PUBLIC
      gtest_main
      # CGAL::CGAL
  )
endif()

if(Python_FOUND)
  # file(APPEND "./out.txt" Python_Lib : ${Python_LIBRARIES}\n)
  target_link_libraries(${Bezier} PUBLIC ${Python_LIBRARIES})
  if(Sources)
    target_link_libraries(${This} PUBLIC ${Python_LIBRARIES})
  endif()
ELSE()
  MESSAGE(FATAL_ERROR "Unable to link python libraries")
ENDIF()

if(Sources)
  add_test(
      NAME ${This}
      COMMAND ${This}
      WORKING_DIRECTORY ${PROJECT_SOURCE_DIR}
  )
endif()
add_test(
    NAME ${Bezier}
    COMMAND ${Bezier}
    WORKING_DIRECTORY ${PROJECT_SOURCE_DIR}
)
