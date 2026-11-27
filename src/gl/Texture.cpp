#include "Texture.h"

#include <stb_image.h> // implementation lives in tplibs/STB/src/stb_image.c

#include <algorithm>
#include <bit>
#include <iostream>

using namespace VerceGL;

constexpr int DESIRED_CHANNELS = 4;

Texture::Texture(const std::string& pPath)
    : mPath(pPath)
{
    CreateTexture();
}

Texture::~Texture()
{
    if (mId) glDeleteTextures(1, &mId);
}

void Texture::CreateTexture()
{
    int channels;
    auto data = stbi_load(mPath.c_str(), &mWidth, &mHeight, &channels, DESIRED_CHANNELS);
    if (!data)
    {
        std::cout << "Texture::CreateTexture() failure to load Texture: " << mPath << "\n";
        return;
    }

    mLevels = static_cast<GLsizei>(std::bit_width(static_cast<unsigned>(std::max(mWidth, mHeight))));

    glCreateTextures(GL_TEXTURE_2D, 1, &mId);
    glTextureStorage2D(mId, mLevels, GL_RGBA8, mWidth, mHeight);
    glTextureSubImage2D(mId, 0, 0, 0, mWidth, mHeight, GL_RGBA, GL_UNSIGNED_BYTE, data);
    glGenerateTextureMipmap(mId);

    glTextureParameteri(mId, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTextureParameteri(mId, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTextureParameteri(mId, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTextureParameteri(mId, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    stbi_image_free(data);
}

std::size_t Texture::ByteSize() const
{
    std::size_t total = 0;
    for(GLsizei l = 0; l < mLevels; l++)
        total += static_cast<std::size_t>(std::max(1, mWidth >> l)) * static_cast<std::size_t>(std::max(1, mHeight >> l)) * 4;
    return mId ? total : 0;
}
