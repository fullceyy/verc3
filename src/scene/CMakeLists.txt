add_library(VerceScene STATIC
    Model.cpp
    Scene.cpp
    Scenes.cpp)

add_library(Verce::Scene ALIAS VerceScene)

target_include_directories(VerceScene PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

target_link_libraries(VerceScene
    PUBLIC
        Verce::GL
        glm::glm
    PRIVATE
        assimp::assimp
        Verce::Base) # Exception used in .cpp files;
