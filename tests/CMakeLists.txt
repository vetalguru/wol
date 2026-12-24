find_package(GTest REQUIRED)
include(GoogleTest)

add_executable(wol_tests
    magicpacket_test.cpp
    wolapplication_test.cpp
    wolsocket_test.cpp)
target_link_libraries(wol_tests PRIVATE wol_core GTest::gtest_main)
gtest_discover_tests(wol_tests)

find_package(Python3 REQUIRED COMPONENTS Interpreter)
add_test(NAME network
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/network_test.py $<TARGET_FILE:wol>)
# Without root the test cannot make its network, and says so with this code.
set_tests_properties(network PROPERTIES SKIP_RETURN_CODE 77)
