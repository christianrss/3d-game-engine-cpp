find_package(Catch2 3 CONFIG REQUIRED)

add_executable(lunar_tests
    math/test_transform.cpp
    math/test_orbital.cpp
)

target_link_libraries(lunar_tests PRIVATE lunar_engine Catch2::Catch2WithMain)
target_include_directories(lunar_tests PRIVATE ${CMAKE_SOURCE_DIR})

include(Catch)
catch_discover_tests(lunar_tests)
