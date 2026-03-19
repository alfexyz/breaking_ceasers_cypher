cmake_minimum_required(VERSION 4.0)
project(breaking_ceasers_cypher C)

set(CMAKE_C_STANDARD 11)

add_executable(breaking_ceasers_cypher
        main.c)

target_link_libraries(breaking_ceasers_cypher m)
