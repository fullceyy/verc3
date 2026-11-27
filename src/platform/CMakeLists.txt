add_library(VercePlat STATIC
    ImGuiWindow.cpp
    Window.cpp)

add_library(Verce::Plat ALIAS VercePlat)

target_include_directories(VercePlat PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

target_link_libraries(VercePlat
    PUBLIC
        glad
        glfw
    PRIVATE
        Verce::GL
        Verce::Base
        imgui) # GL for GLErrors and Base for Exception;