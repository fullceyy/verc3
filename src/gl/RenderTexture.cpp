#include "RenderTexture.h"
#include "Exception.h"

#include <algorithm>
#include <bit>

using namespace VerceGL;

namespace
{

// Nominal bytes per texel; driver padding, compression and alignment are not included.
std::size_t BytesPerTexel(GLenum pFormat)
{
    switch(pFormat)
    {
        case GL_R8:                                                     return 1;
        case GL_RG8: case GL_R16F: case GL_DEPTH_COMPONENT16:           return 2;
        case GL_RGBA8: case GL_SRGB8_ALPHA8: case GL_RGB10_A2:
        case GL_R11F_G11F_B10F: case GL_RG16F: case GL_R32F:
        case GL_DEPTH_COMPONENT24: case GL_DEPTH_COMPONENT32:
        case GL_DEPTH_COMPONENT32F: case GL_DEPTH24_STENCIL8:           return 4;
        case GL_RGBA16F: case GL_RG32F: case GL_DEPTH32F_STENCIL8:      return 8;
        case GL_RGBA32F:                                                return 16;
        default:
            throw VerceBase::Exception("RenderTexture::ByteSize() unknown internal format");
    }
}

}

RenderTexture::RenderTexture(const RenderTextureDesc& pDesc, std::string_view pLabel)
: mDesc(pDesc)
{
    if(mDesc.mTarget == GL_TEXTURE_CUBE_MAP && mDesc.mWidth != mDesc.mHeight)
        throw VerceBase::Exception("RenderTexture: cube map faces must be square");
    if(mDesc.mLevels == 0)
        mDesc.mLevels = FullMipCount(mDesc.mWidth, mDesc.mHeight);

    glCreateTextures(mDesc.mTarget, 1, &mId);
    glTextureStorage2D(mId, mDesc.mLevels, mDesc.mInternalFormat, mDesc.mWidth, mDesc.mHeight);

    const bool mipped = mDesc.mLevels > 1;
    glTextureParameteri(mId, GL_TEXTURE_MIN_FILTER, mipped ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR);
    glTextureParameteri(mId, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTextureParameteri(mId, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTextureParameteri(mId, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    if(mDesc.mTarget == GL_TEXTURE_CUBE_MAP)
        glTextureParameteri(mId, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
    if(IsDepth())
        glTextureParameteri(mId, GL_TEXTURE_COMPARE_MODE, GL_NONE);   // sample raw depth, not a shadow comparison

    glObjectLabel(GL_TEXTURE, mId, static_cast<GLsizei>(pLabel.size()), pLabel.data());
}

bool RenderTexture::IsDepth() const
{
    switch(mDesc.mInternalFormat)
    {
        case GL_DEPTH_COMPONENT16: case GL_DEPTH_COMPONENT24: case GL_DEPTH_COMPONENT32:
        case GL_DEPTH_COMPONENT32F: case GL_DEPTH24_STENCIL8: case GL_DEPTH32F_STENCIL8:
            return true;
        default:
            return false;
    }
}

// Analytic size over all mip levels (and 6 faces for cube maps), for the memory comparison axis.
std::size_t RenderTexture::ByteSize() const
{
    const std::size_t faces = mDesc.mTarget == GL_TEXTURE_CUBE_MAP ? 6 : 1;
    const std::size_t bpt = BytesPerTexel(mDesc.mInternalFormat);

    std::size_t total = 0;
    for(GLsizei l = 0; l < mDesc.mLevels; l++)
    {
        const auto w = static_cast<std::size_t>(std::max(1, mDesc.mWidth  >> l));
        const auto h = static_cast<std::size_t>(std::max(1, mDesc.mHeight >> l));
        total += w * h * bpt;
    }
    return total * faces;
}

// 1 + floor(log2(max(w, h))), e.g. 1600x900 -> 11 levels (1600 ... 1).
GLsizei RenderTexture::FullMipCount(GLsizei pW, GLsizei pH)
{
    return static_cast<GLsizei>(std::bit_width(static_cast<unsigned>(std::max({pW, pH, 1}))));
}
