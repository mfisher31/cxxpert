# Graded problems: problems/<topic>/<NN_name>/
#
# Each problem directory holds problem.json, problem.md, starter.hpp,
# solution.hpp and test.cpp. test.cpp includes the code under test through
# the CXXPERT_SUBMISSION macro, so the same test can be compiled against the
# user's solution, the starter stubs, or (later) an uploaded submission.

option(CXXPERT_TEST_STARTER
    "Compile problem tests against starter.hpp instead of solution.hpp" OFF)
option(CXXPERT_SANITIZE
    "Build problem tests with UBSan, so undefined behaviour fails a test" ON)

include(FetchContent)
FetchContent_Declare(googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG        v1.18.0
    GIT_SHALLOW    TRUE
    FIND_PACKAGE_ARGS NAMES GTest)
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

include(GoogleTest)

file(GLOB problem_tests CONFIGURE_DEPENDS
    "${CMAKE_SOURCE_DIR}/problems/*/*/test.cpp")

foreach(test_source IN LISTS problem_tests)
    get_filename_component(problem_dir "${test_source}" DIRECTORY)
    get_filename_component(problem "${problem_dir}" NAME)
    get_filename_component(topic_dir "${problem_dir}" DIRECTORY)
    get_filename_component(topic "${topic_dir}" NAME)

    if(CXXPERT_TEST_STARTER)
        set(submission "${problem_dir}/starter.hpp")
    else()
        set(submission "${problem_dir}/solution.hpp")
    endif()

    set(target "${topic}_${problem}")
    add_executable(${target} "${test_source}")
    target_link_libraries(${target} PRIVATE GTest::gtest_main)
    target_compile_definitions(${target} PRIVATE
        CXXPERT_SUBMISSION="${submission}")
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4)
    else()
        # Stubs leave parameters unused until solved.
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -Wno-unused-parameter)
        if(CXXPERT_SANITIZE)
            # Abort on the first UB report so the test fails instead of passing by luck.
            target_compile_options(${target} PRIVATE -fsanitize=undefined -fno-sanitize-recover=undefined)
            target_link_options(${target} PRIVATE -fsanitize=undefined)
        endif()
    endif()
    gtest_discover_tests(${target} TEST_PREFIX "${topic}/${problem}/")
endforeach()
