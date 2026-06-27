find_package(GTest REQUIRED)
include(GoogleTest)

# Test maszyny stanów — linkuje bibliotekę czystej logiki.
add_executable(FloorControlTest FloorControlTest.cpp)
target_link_libraries(FloorControlTest PRIVATE floorcontrol_lib GTest::gtest_main)
gtest_discover_tests(FloorControlTest)

# Test parsera — kompiluje CommandParser.cpp bezpośrednio (parser nie jest
# częścią biblioteki). Cel testowy NIE kompiluje main.cpp.
add_executable(CommandParserTest
    CommandParserTest.cpp
    ${CMAKE_SOURCE_DIR}/app/CommandParser.cpp
)
target_include_directories(CommandParserTest PRIVATE
    ${CMAKE_SOURCE_DIR}/app
    ${CMAKE_SOURCE_DIR}/src
)
target_link_libraries(CommandParserTest PRIVATE GTest::gtest_main)
gtest_discover_tests(CommandParserTest)
