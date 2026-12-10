cmake_minimum_required(VERSION 3.16)
project(student_information_system VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(PkgConfig REQUIRED)
pkg_check_modules(PQXX REQUIRED IMPORTED_TARGET libpqxx)

add_executable(sis
    src/main.cpp
    src/logger.cpp
    src/database.cpp
)

target_include_directories(sis PRIVATE include)
target_link_libraries(sis PRIVATE PkgConfig::PQXX)
target_compile_options(sis PRIVATE -Wall -Wextra -Wpedantic)

enable_testing()
add_executable(sis_tests
    tests/test_main.cpp
    src/logger.cpp
    src/database.cpp
)
target_include_directories(sis_tests PRIVATE include)
target_link_libraries(sis_tests PRIVATE PkgConfig::PQXX)
target_compile_options(sis_tests PRIVATE -Wall -Wextra -Wpedantic)
add_test(NAME StudentInfoSystemTests COMMAND sis_tests)