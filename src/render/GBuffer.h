#pragma once

#include "Framebuffer.h"
#include "RenderTexture.h"

#include <glm/glm.hpp>

namespace VerceRender
{

// Forward-lit "thin G-buffer": the geometry pass shades the scene once (without reflections) and
// also writes what the reflection passes need. Shared by every technique.
//   colour : RGBA16F  linear lit colour        -> SSR samples it at the hit point
//   normal : RGBA16F  xyz view-space normal, w reflectivity (0 = not a reflector)
//   depth  : D32F     hardware depth           -> position reconstruction, SSR, Hi-Z
class GBuffer
{
private:
    VerceGL::RenderTexture mColor, mNormal, mDepth;
    VerceGL::Framebuffer mFbo;
public:
    GBuffer(int pWidth, int pHeight);

    // Binds the FBO, sets the viewport and clears every attachment.
    auto BeginPass(const glm::vec3& pBackground) const -> void;

    [[nodiscard]] auto GetColor()  const -> const VerceGL::RenderTexture& { return mColor; }
    [[nodiscard]] auto GetNormal() const -> const VerceGL::RenderTexture& { return mNormal; }
    [[nodiscard]] auto GetDepth()  const -> const VerceGL::RenderTexture& { return mDepth; }
    [[nodiscard]] std::size_t ByteSize() const { return mColor.ByteSize() + mNormal.ByteSize() + mDepth.ByteSize(); }
};

}
