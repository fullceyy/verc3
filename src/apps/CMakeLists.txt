# Shared app framework (AppBase + Benchmark), used by every demo executable.
add_library(VerceAppBase STATIC
    AppBase.cpp
    Benchmark.cpp)
add_library(Verce::AppBase ALIAS VerceAppBase)

target_include_directories(VerceAppBase PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

target_link_libraries(VerceAppBase
    PUBLIC
        Verce::Base
        Verce::Render   # AppBase.h includes Scene/GBuffer/CompositePass (+ Core through Graphics)
        Verce::Plat
        imgui)            # AppBase.cpp and every *App.cpp include imgui.h

# One executable per demo; each .cpp has its own main() -> RunApp<...>().
foreach(app CubeMapReflectionApp PlanarReflectionApp SSRApp)
    add_executable(${app} ${app}.cpp)
    target_link_libraries(${app} PRIVATE Verce::AppBase)
endforeach()
