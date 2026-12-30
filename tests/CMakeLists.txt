find_package(GTest 1.12 QUIET)
if(NOT GTest_FOUND)
    include(FetchContent)
    if(POLICY CMP0135)
        cmake_policy(SET CMP0135 NEW)
    endif()

    set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
    set(BUILD_GMOCK OFF CACHE BOOL "" FORCE)
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    FetchContent_Declare(googletest
        URL https://codeload.github.com/google/googletest/tar.gz/refs/tags/v1.15.2
        URL_HASH SHA256=7b42b4d6ed48810c5362c265a17faebe90dc2373c885e5216439d37927f02926
    )
    FetchContent_MakeAvailable(googletest)
endif()

add_executable(imlist_tests in_memory_list_test.cpp)
target_compile_features(imlist_tests PRIVATE cxx_std_17)
target_link_libraries(imlist_tests PRIVATE in_memory_list GTest::gtest_main)
imlist_configure(imlist_tests)

if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND NOT BUILD_SHARED_LIBS
   AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
   target_sources(imlist_tests PRIVATE allocation_test.cpp)
   target_link_options(imlist_tests PRIVATE -Wl,--wrap=malloc -Wl,--wrap=realloc)
endif()

include(GoogleTest)
gtest_discover_tests(imlist_tests PROPERTIES TIMEOUT 60)
