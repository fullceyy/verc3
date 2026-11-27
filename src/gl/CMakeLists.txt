add_library(VerceGL STATIC
    Framebuffer.cpp
    GLErrors.cpp
    GpuMemory.cpp
    Mesh.cpp
    RenderTexture.cpp
    Shader.cpp
    Texture.cpp)

add_library(Verce::GL ALIAS VerceGL)

target_include_directories(VerceGL PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

target_link_libraries(VerceGL
    PUBLIC
        Verce::Base
        glad
        OpenGL::GL
        glm::glm
    PRIVATE
        stb
        $<$<PLATFORM_ID:Windows>:pdh>) # for GpuMemory logger;
