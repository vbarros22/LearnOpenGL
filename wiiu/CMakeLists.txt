# LearnOpenGL examples for the Wii U, on gx2gl.
#
#   cmake -S wiiu -B build -DCMAKE_TOOLCHAIN_FILE=$DEVKITPRO/cmake/WiiU.cmake \
#         -DGX2GL_SDK=/path/to/gx2gl-sdk
#
# GX2GL_SDK holds gx2gl's include/ and lib/ (libgl33_gx2_core.a and
# libcafeglsl.a), as in the gx2gl SDK release. Each example becomes
# lgl_<name>.wuhb; `make install`-like layout for the SD card is done by
# the CI workflow (see wiiu/README.md).

cmake_minimum_required(VERSION 3.13)
project(learnopengl_wiiu C CXX)

set(CMAKE_CXX_STANDARD 17)
set(LGL_ROOT ${CMAKE_CURRENT_SOURCE_DIR}/..)
set(GX2GL_SDK "" CACHE PATH "gx2gl SDK folder (include/, lib/)")

if(NOT EXISTS "${GX2GL_SDK}/lib/libgl33_gx2_core.a")
    message(FATAL_ERROR "GX2GL_SDK must point at the gx2gl SDK")
endif()

# wiiu/include first: GLFW and model.h are replaced there.
set(LGL_INCLUDES
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${LGL_ROOT}/includes
    ${GX2GL_SDK}/include)

add_library(lgl_common STATIC
    ${LGL_ROOT}/src/glad.c
    ${LGL_ROOT}/src/stb_image.cpp)
target_include_directories(lgl_common PRIVATE ${LGL_INCLUDES})

# <section>/<folder> of each example; its .cpp is the only one in it.
set(LGL_EXAMPLES
    4.advanced_opengl/2.stencil_testing
    4.advanced_opengl/5.1.framebuffers
    4.advanced_opengl/6.1.cubemaps_skybox
    4.advanced_opengl/8.advanced_glsl_ubo
    4.advanced_opengl/9.1.geometry_shader_houses
    4.advanced_opengl/10.1.instancing_quads
    4.advanced_opengl/11.2.anti_aliasing_offscreen
    5.advanced_lighting/3.1.3.shadow_mapping
    5.advanced_lighting/3.2.1.point_shadows
    5.advanced_lighting/4.normal_mapping
    5.advanced_lighting/6.hdr
    5.advanced_lighting/7.bloom
    6.pbr/1.1.lighting
    6.pbr/2.2.1.ibl_specular
)

foreach(example ${LGL_EXAMPLES})
    get_filename_component(name ${example} NAME)
    string(REPLACE "." "_" target "lgl_${name}")
    file(GLOB source ${LGL_ROOT}/src/${example}/*.cpp)

    # The window is the TV: the examples size their framebuffers and
    # projections with SCR_WIDTH/SCR_HEIGHT, so those become the TV's size.
    file(READ ${source} code)
    string(REGEX REPLACE "const unsigned int SCR_WIDTH = [0-9]+;"
           "const unsigned int SCR_WIDTH = lglScreenWidth();" code "${code}")
    string(REGEX REPLACE "const unsigned int SCR_HEIGHT = [0-9]+;"
           "const unsigned int SCR_HEIGHT = lglScreenHeight();" code "${code}")
    set(patched ${CMAKE_CURRENT_BINARY_DIR}/src/${name}.cpp)
    file(WRITE ${patched} "${code}")

    add_executable(${target} ${patched} ${CMAKE_CURRENT_SOURCE_DIR}/glfw_wiiu.cpp)
    target_include_directories(${target} PRIVATE ${LGL_INCLUDES})
    target_compile_definitions(${target} PRIVATE LGL_EXAMPLE="${name}")
    target_link_libraries(${target} PRIVATE
        lgl_common
        ${GX2GL_SDK}/lib/libgl33_gx2_core.a
        ${GX2GL_SDK}/lib/libcafeglsl.a
        stdc++ m)

    wut_create_rpx(${target})
    wut_create_wuhb(${target}
        NAME "LearnOpenGL ${name}"
        SHORTNAME "LGL ${name}"
        AUTHOR "Joey de Vries (LearnOpenGL), Wii U port by vbarros22")
endforeach()
