#include "ImGuiWindow.h"

#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"

using namespace VercePlat;

ImGuiWindow::~ImGuiWindow()
{
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
}

ImGuiWindow::ImGuiWindow(GLFWwindow* pWindow)
{
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();

    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr; // no imgui.ini next to the executable
    ImGui::StyleColorsDark();
    io.ConfigWindowsMoveFromTitleBarOnly = mMoveFromTitleBarOnly;

    ImGui_ImplGlfw_InitForOpenGL(pWindow, true); // chains to the callbacks installed before this point
    ImGui_ImplOpenGL3_Init("#version 450");
}

void ImGuiWindow::RenderStart()
{
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();
}

void ImGuiWindow::RenderStop()
{
    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}
