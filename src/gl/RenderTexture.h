#pragma once
#include <glad/gl.h>
#include <cstddef>
#include <string_view>
#include <utility>

namespace VerceGL
{

struct RenderTextureDesc
{
    GLenum  mTarget         {GL_TEXTURE_2D};   // GL_TEXTURE_2D or GL_TEXTURE_CUBE_MAP
    GLenum  mInternalFormat {GL_RGBA16F};      // GL_RGBA8, GL_RGBA16F, GL_DEPTH_COMPONENT32F, GL_R32F
    GLsizei mWidth          {};
    GLsizei mHeight         {};                // must equal mWidth for cube maps
    GLsizei mLevels         {1};               // 0 = full mip chain
};

class RenderTexture
{
private:
    GLuint mId {};
    RenderTextureDesc mDesc {};
public:
    RenderTexture() = default;

    RenderTexture(const RenderTextureDesc& pDesc, std::string_view pLabel);

    ~RenderTexture() { glDeleteTextures(1, &mId); }

    RenderTexture(const RenderTexture&) = delete;

    RenderTexture& operator=(const RenderTexture&) = delete;

    RenderTexture(RenderTexture&& other) noexcept
    : mId(std::exchange(other.mId, 0)), mDesc(other.mDesc) {}

    RenderTexture& operator=(RenderTexture&& other) noexcept
    {
        if(this != &other)
        {
            glDeleteTextures(1, &mId);
            mId = std::exchange(other.mId, 0);
            mDesc = other.mDesc;
        }
        return *this;
    }

    void Bind(GLuint pUnit) const { glBindTextureUnit(pUnit, mId); }
    void GenerateMips() const     { glGenerateTextureMipmap(mId); }

    [[nodiscard]] auto GetId()     const -> GLuint  { return mId; }
    [[nodiscard]] auto GetTarget() const -> GLenum  { return mDesc.mTarget; }
    [[nodiscard]] auto GetFormat() const -> GLenum  { return mDesc.mInternalFormat; }
    [[nodiscard]] auto GetWidth()  const -> GLsizei { return mDesc.mWidth; }
    [[nodiscard]] auto GetHeight() const -> GLsizei { return mDesc.mHeight; }
    [[nodiscard]] auto GetLevels() const -> GLsizei { return mDesc.mLevels; }

    [[nodiscard]] auto IsDepth() const -> bool;
    [[nodiscard]] auto ByteSize() const -> std::size_t;

    static auto FullMipCount(GLsizei pW, GLsizei pH) -> GLsizei;
};

}
