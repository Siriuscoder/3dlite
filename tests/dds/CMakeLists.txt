# Exercise the real DDS loader with texture upload stubs, without a GL context.
add_executable(lite3d_dds_tests lite3d_dds_test.cpp
    "${CMAKE_LITE3D_TOP_DIR}/lite3d/src/lite3d_texture_dds.c")
target_include_directories(lite3d_dds_tests PRIVATE
    "${CMAKE_LITE3D_TOP_DIR}/tests/gtest" "${SDL2_INCLUDE_DIR}")
target_compile_definitions(lite3d_dds_tests PRIVATE
    "$<BUILD_INTERFACE:_7ZIP_PPMD_SUPPPORT>"
    "$<BUILD_INTERFACE:GLEW_NO_GLU>"
    "$<BUILD_INTERFACE:GLEW_STATIC>")

target_link_libraries(lite3d_dds_tests gtest ${SDL2_LIBRARY})
add_test(NAME lite3d_dds_tests COMMAND lite3d_dds_tests)
