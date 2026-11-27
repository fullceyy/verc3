#include "GLErrors.h"
#include <string>
#include <print>

using namespace VerceGL;

void VerceGL::CheckGLError() // qualified: a using-directive does not place definitions in the namespace
{
    GLenum e = glGetError();
    while(e != GL_NO_ERROR)
    {
        std::string errorstr;
        switch(e)
        {
            case GL_INVALID_OPERATION:
                errorstr = "INVALID_OPERATION";
                break;
            case GL_INVALID_ENUM:
                errorstr = "INVALID_ENUM";
                break;
            case GL_INVALID_VALUE:
                errorstr = "INVALID_VALUE";
                break;
            case GL_OUT_OF_MEMORY:
                errorstr = "OUT_OF_MEMORY";
                break;
            case GL_INVALID_FRAMEBUFFER_OPERATION:
                errorstr = "INVALID_FRAMEBUFFER_OPERATION";
                break;
            default:
                errorstr = std::to_string(e);
                break;
        }

        std::println("GL Error detected: {}!", errorstr);
        e = glGetError();
    }
}

namespace
{

void GLAD_API_PTR OnGLDebugMessage(GLenum, GLenum pType, GLuint, GLenum pSeverity, GLsizei, const GLchar* pMessage, const void*)
{
    if(pSeverity == GL_DEBUG_SEVERITY_NOTIFICATION)
        return;
    std::println("GL debug [{}]: {}", pType == GL_DEBUG_TYPE_ERROR ? "ERROR" : "warn", pMessage);
}

}

void VerceGL::InstallGLDebugOutput()
{
    GLint flags = 0;
    glGetIntegerv(GL_CONTEXT_FLAGS, &flags);
    if(!(flags & GL_CONTEXT_FLAG_DEBUG_BIT))
        return;
    glEnable(GL_DEBUG_OUTPUT);
    glEnable(GL_DEBUG_OUTPUT_SYNCHRONOUS); // message arrives inside the offending call
    glDebugMessageCallback(OnGLDebugMessage, nullptr);
}
