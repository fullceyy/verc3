#include "Window.h"
#include "Exception.h"
#include "GLErrors.h"

using namespace VercePlat;

Window::Window(const std::uint32_t& pWidth, const std::uint32_t& pHeight, const std::string& pTitle)
: mWidth(pWidth), mHeight(pHeight)
{
        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 6);
        glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
        glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);
#ifdef REFLECTIONS_GL_DEBUG
        glfwWindowHint(GLFW_OPENGL_DEBUG_CONTEXT, GLFW_TRUE); // never in release: debug contexts skew timings
#endif

        if(mWindow = glfwCreateWindow(pWidth, pHeight, pTitle.c_str(), nullptr, nullptr); !mWindow)
            throw VerceBase::Exception("glfwCreateWindow() output nullptr!");

        glfwMakeContextCurrent(mWindow);

        if(!gladLoadGL(glfwGetProcAddress))
            throw VerceBase::Exception("gladLoadGL() output 0!");

        VerceGL::InstallGLDebugOutput();

        const GLFWvidmode* mode = glfwGetVideoMode(glfwGetPrimaryMonitor());

        if(mode)
        {
            int xPos = mode->width / 2 - static_cast<int>(pWidth / 2);
            int yPos = mode->height / 2 - static_cast<int>(pHeight / 2);
            glfwSetWindowPos(mWindow, xPos, yPos);
        }

        glViewport(0, 0, pWidth, pHeight);
}

Window::~Window()
{
    if(mWindow)
        glfwDestroyWindow(mWindow);
}

void Window::SetResolution(const std::uint32_t& pWidth, const std::uint32_t& pHeight)
{
        mWidth = pWidth;
        mHeight = pHeight;
}
