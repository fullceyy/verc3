#pragma once

#include <glad/gl.h>

namespace VerceGL
{

void CheckGLError();

// KHR_debug (core since 4.3): prints driver messages; installed only in debug builds.
void InstallGLDebugOutput();

}

#ifndef RELEASE_CFG
    #define CHECKGLERROR VerceGL::CheckGLError()
#else
    #define CHECKGLERROR (void)0
#endif
