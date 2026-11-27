#pragma once

#include "GLFW/glfw3.h"

namespace VercePlat
{

class ImGuiWindow
{
private:
    bool mMoveFromTitleBarOnly = true;
public:
    ImGuiWindow(GLFWwindow* pWindow);
    ~ImGuiWindow();

    ImGuiWindow(const ImGuiWindow&) = delete;
    ImGuiWindow& operator=(const ImGuiWindow&) = delete;

    void RenderStart();
    void RenderStop();
};

}
