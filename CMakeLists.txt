cmake_minimum_required(VERSION 3.16)
project(subit-cpu VERSION 1.0.0 LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

add_library(subit_four runtime/subit_four.c runtime/subit_prov.c
                       runtime/subit_ref.c)
target_include_directories(subit_four PUBLIC runtime)
target_compile_options(subit_four PRIVATE -Wall -Wextra)
target_link_libraries(subit_four PUBLIC m)

add_executable(subit_tests runtime/tests.c)
target_link_libraries(subit_tests PRIVATE subit_four)

add_executable(subit_consumers runtime/consumers.c)
target_link_libraries(subit_consumers PRIVATE subit_four)

enable_testing()
add_test(NAME tests COMMAND subit_tests)
add_test(NAME consumers COMMAND subit_consumers)

install(TARGETS subit_four ARCHIVE DESTINATION lib)
install(FILES runtime/subit_four.h runtime/subit_prov.h runtime/subit_ref.h
        DESTINATION include)
