add_executable(ClockFormatTest
  ClockFormatTest.cpp
  SevenSegmentTest.cpp
)

target_include_directories(ClockFormatTest PRIVATE
  ${REPO_ROOT}/src/apps/clock
)

target_link_libraries(ClockFormatTest PRIVATE
  crosspoint_test_common
  GTest::gtest_main
)

gtest_discover_tests(ClockFormatTest)
