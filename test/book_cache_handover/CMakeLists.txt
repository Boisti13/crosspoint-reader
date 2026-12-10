add_executable(BookCacheHandoverTest
  BookCacheHandoverTest.cpp
  ${REPO_ROOT}/lib/Epub/Epub/BookCacheHandover.cpp
)

target_include_directories(BookCacheHandoverTest PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/stubs
  ${REPO_ROOT}/lib/Epub/Epub
)

target_link_libraries(BookCacheHandoverTest PRIVATE
  crosspoint_test_common
  GTest::gtest_main
)

gtest_discover_tests(BookCacheHandoverTest)
