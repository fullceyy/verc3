#pragma once

#include "Framebuffer.h"
#include "RenderTexture.h"
#include "Shader.h"
#include "GBuffer.h"

namespace VerceRender
{

// Traces one reflection ray per reflective pixel against the G-buffer depth (view-space march
// with binary refinement). The parameters are fixed, commonly used defaults (see ssr_linear.frag).
//   output : RGBA16F  rgb = scene colour at the hit, a = confidence (fades, 0 = miss)
class SSRPass
{
private:
    VerceGL::RenderTexture mOutput;
    VerceGL::Framebuffer mFbo;
    VerceGL::Shader mShader;
public:
    SSRPass(int pWidth, int pHeight);

    // pEmptyVao: a bound VAO is required in the core profile even for attribute-less draws.
    void Trace(const GBuffer& pGBuffer, GLuint pEmptyVao);

    [[nodiscard]] const VerceGL::RenderTexture& GetOutput() const { return mOutput; }
    [[nodiscard]] std::size_t ByteSize() const { return mOutput.ByteSize(); }
};

}
