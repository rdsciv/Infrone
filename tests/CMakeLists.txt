include(GoogleTest)

# Unit tests
add_executable(grid_sentinel_tests
    unit/test_frame_buffer.cpp
    unit/test_orbit_planner.cpp
    unit/test_config_manager.cpp
)
target_link_libraries(grid_sentinel_tests PRIVATE
    grid_sentinel_core
    vision_pipeline
    flight_control
    GTest::gtest_main
)
target_include_directories(grid_sentinel_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/src
    ${CMAKE_SOURCE_DIR}/tests
)

gtest_discover_tests(grid_sentinel_tests)
