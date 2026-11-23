project(stb)

add_library(${PROJECT_NAME} STATIC stb_implementation.cpp)

target_include_directories(${PROJECT_NAME} PUBLIC .)
