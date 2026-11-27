#pragma once

#include <glad/gl.h>

#include <string>
#include <string_view>

namespace VerceGL
{

// Reference copy of Graphics/Texture (the stb path only; KtxTexture is not used by the reference app).
// Change: the full mip chain is allocated, so glGenerateTextureMipmap actually has levels to fill
// (the original allocated 1 level -> minification shimmer).
class Texture
{
public:
    explicit Texture(const std::string& pPath);
    ~Texture();

    Texture(const Texture&) = delete;
    Texture& operator=(const Texture&) = delete;

    void CreateTexture();
    GLenum GetTarget() const { return GL_TEXTURE_2D; }
    GLuint GetId() const { return mId; }

    const std::string_view GetPath() const { return mPath; }
    void Bind(GLuint slot) { glBindTextureUnit(slot, mId); }

    // Nominal GPU bytes (RGBA8 + mip chain), for the memory table.
    std::size_t ByteSize() const;
private:
    GLuint mId {};
    int mWidth {}, mHeight {};
    GLsizei mLevels {1};
    std::string mPath;
};

}
