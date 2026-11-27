#pragma once

#include "Framebuffer.h"
#include "RenderTexture.h"
#include "Shader.h"
#include "Scene.h"

#include <glm/glm.hpp>

namespace VerceRender
{

class GBuffer;

// Must match the constants in Shaders/composite.frag.
enum class ReflectionSource : int { None = 0, Planar = 1, Cube = 2, SSR = 3 };

enum class DebugView : int
{
    Final = 0, LitOnly, ReflectionOnly, ReflectivityMask, Normals, Count
};

inline constexpr const char* kDebugViewLabels[] =
{
    "Final", "Lit only (no reflection)", "Reflection term only", "Reflectivity mask", "View-space normals"
};

struct CompositeInputs
{
    ReflectionSource mSource = ReflectionSource::None;
    const VerceGL::RenderTexture* mPlanar = nullptr;   // Planar: mirror image, same resolution as the G-buffer
    const VerceGL::RenderTexture* mCube = nullptr;     // Cube: probe at the reflector's centre
    const VerceGL::RenderTexture* mSSR = nullptr;      // SSR: rgb hit colour, a confidence
    VerceScene::Plane mMirrorPlane;                                 // Planar: only pixels on this plane receive the image
    DebugView mDebugView = DebugView::Final;
    float mExposure = 1.f;
};

// Resolves  final = mix(lit, reflection, reflectivity * weight), tone maps and gamma encodes (off-screen
// targets are linear, gamma is applied once here) into an RGBA8 target at render resolution.
// It never contains UI (ImGui draws to the window afterwards).
class CompositePass
{
private:
    VerceGL::RenderTexture mFinal;
    VerceGL::Framebuffer mFbo;
    VerceGL::Shader mShader;
public:
    CompositePass(int pWidth, int pHeight);

    void Run(const CompositeInputs& pIn, const GBuffer& pGBuffer, GLuint pEmptyVao);

    [[nodiscard]] const VerceGL::Framebuffer& GetFramebuffer() const { return mFbo; }
    [[nodiscard]] std::size_t ByteSize() const { return mFinal.ByteSize(); }
};

}
