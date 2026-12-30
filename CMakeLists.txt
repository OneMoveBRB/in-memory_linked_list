cmake_minimum_required(VERSION 3.16)
project(in_memory_list LANGUAGES C)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# for 3.16 <= version <= 3.20
if(CMAKE_SOURCE_DIR STREQUAL PROJECT_SOURCE_DIR)
    set(PROJECT_IS_TOP_LEVEL ON)
else()
    set(PROJECT_IS_TOP_LEVEL OFF)
endif()

option(IMLIST_BUILD_EXAMPLE "Build the C example" ${PROJECT_IS_TOP_LEVEL})
option(IMLIST_ENABLE_SANITIZERS "Enable AddressSanitizer and UndefinedBehaviorSanitizer" OFF)

add_library(in_memory_list
    src/in_memory_list.c
    src/in_memory_list_debug.c
)

target_include_directories(in_memory_list PUBLIC include)
target_compile_features(in_memory_list PUBLIC c_std_11)
set_target_properties(in_memory_list PROPERTIES 
    C_STANDARD 11 
    C_STANDARD_REQUIRED ON 
    C_EXTENSIONS OFF
)

function(imlist_configure target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4)
    elseif(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(${target} PRIVATE
            -Wall -Wextra -Wpedantic -Wshadow -Wcast-align -Wconversion
            -Wsign-conversion -Wnull-dereference -Wformat=2 -Werror=return-type
        )
    endif()

    if(IMLIST_ENABLE_SANITIZERS)
        if(NOT CMAKE_C_COMPILER_ID MATCHES "GNU|Clang" OR MSVC)
            message(FATAL_ERROR "IMLIST_ENABLE_SANITIZERS requires GCC or Clang")
        endif()

        target_compile_options(${target} PRIVATE 
            -fsanitize=address,undefined 
            -fno-omit-frame-pointer
        )
        target_link_options(${target} PUBLIC -fsanitize=address,undefined)
    endif()
endfunction()

imlist_configure(in_memory_list)

if(IMLIST_BUILD_EXAMPLE AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/examples/main.c")
    add_executable(imlist_example examples/main.c)
    target_link_libraries(imlist_example PRIVATE in_memory_list)
    imlist_configure(imlist_example)
endif()

if(PROJECT_IS_TOP_LEVEL)
    include(CTest)
    if(BUILD_TESTING)
        enable_language(CXX)
        add_subdirectory(tests)
    endif()
endif()
