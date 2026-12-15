add_executable(${PROJECT_NAME})

target_precompile_headers(${PROJECT_NAME} PRIVATE "$<$<COMPILE_LANGUAGE:CXX>:${CMAKE_CURRENT_SOURCE_DIR}/headers.hpp>")

target_include_directories(${PROJECT_NAME} PRIVATE ${BULLET_PHYSICS_SOURCE_DIR}/src)

target_link_libraries(${PROJECT_NAME} PRIVATE platforms-module graphics-module mathematics-module physics-module utilities_module)
target_link_libraries(${PROJECT_NAME} PRIVATE assimp freetype glm stb) # imgui

target_sources(${PROJECT_NAME} PRIVATE main.cpp sprite_packer.cpp sprite_atlas.cpp)
