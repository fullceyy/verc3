add_library(VerceRender STATIC
    CompositePass.cpp
    CubeProbe.cpp
    GBuffer.cpp
    PlanarReflection.cpp
    SSRPass.cpp)

add_library(Verce::Render ALIAS VerceRender)

target_include_directories(VerceRender PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

target_link_libraries(VerceRender
    PUBLIC
        Verce::Base
        Verce::GL
        Verce::Scene
        glad
        glm::glm)
