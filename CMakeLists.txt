cmake_minimum_required(VERSION 3.29)
project(SQL C)

set(CMAKE_C_STANDARD 11)

include_directories(src)

add_executable(SQL
    src/basic_file_io.c
    src/basic_file_io.h
    src/database.c
    src/database.h
    src/main.c
    src/run_script.c
    src/run_script.h
    src/vector.c
    src/vector.h)
