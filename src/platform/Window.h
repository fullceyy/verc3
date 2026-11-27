#pragma once

#include <glad/gl.h>
#include "GLFW/glfw3.h"

#include <cstdint>
#include <string>

namespace VercePlat
{

// Reference copy of Graphics/Window. Changes: title parameter, the window is destroyed in the
// destructor, debug context in debug builds (REFLECTIONS_GL_DEBUG), framebuffer-size getters.
class Window
{
private:
    std::uint32_t mWidth {}, mHeight {};
    GLFWwindow* mWindow {};
public:
    Window(const std::uint32_t& pWidth, const std::uint32_t& pHeight, const std::string& pTitle = "D");

    ~Window();

    Window(const Window&) = delete;

    Window operator=(const Window&) = delete;

    Window(Window&&) = delete;

    Window& operator=(Window&&) = delete;


    [[nodiscard]] inline auto Get() const -> GLFWwindow* { return mWindow; }
    [[nodiscard]] inline auto GetWidth() const -> float { return static_cast<float>(mWidth); }
    [[nodiscard]] inline auto GetHeight() const -> float { return static_cast<float>(mHeight); }

    void SetResolution(const std::uint32_t& pWidth, const std::uint32_t& pHeight);
};

}
