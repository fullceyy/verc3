#pragma once
#include <glad/gl.h>
#include <glm/glm.hpp>
#include <filesystem>
#include <string>
#include <unordered_map>

namespace VerceGL
{

// Reference copy of Graphics/Shader. Changes vs. the original:
//  - compute-shader constructor (Hi-Z build),
//  - `#include "file"` expansion relative to the including file (GLSL has no includes),
//  - compile/link failures throw with the info log (the original printed and continued; Link() read the log into nullptr),
//  - sources are std::string (the original leaked the two new[] buffers), shader objects deleted after link,
//  - the program is deleted in the destructor; move-only,
//  - locations are GLint (glGetUniformLocation returns -1 for inactive uniforms).
class Shader
{
private:
    GLuint mProgramId {};
    std::string mName;
    std::unordered_map<std::string, GLint> mCachedLocations;

    static std::string Read(const std::filesystem::path& pPath, int pDepth = 0);
    GLuint Compile(GLenum pStage, const std::filesystem::path& pPath);
    void Link();
public:
    Shader(const char* pVertexSrc, const char* pFragSrc);
    explicit Shader(const char* pComputeSrc);

    ~Shader();

    Shader(const Shader&) = delete;
    Shader& operator=(const Shader&) = delete;
    Shader(Shader&& other) noexcept;
    Shader& operator=(Shader&& other) noexcept;

    auto Bind()   const -> void;
    auto Unbind() const -> void;

    auto GetUniformLocation(const std::string& pName) -> GLint;

    auto Vec2Uniform (const std::string& pName, glm::vec2 pValue) -> void;
    auto Vec3Uniform (const std::string& pName, glm::vec3 pValue) -> void;
    auto Vec4Uniform (const std::string& pName, glm::vec4 pValue) -> void;
    auto Mat3Uniform (const std::string& pName, const glm::mat3& pValue) -> void;
    auto Mat4Uniform (const std::string& pName, const glm::mat4& pValue) -> void;
    auto IntUniform  (const std::string& pName, int pValue)   -> void;
    auto FloatUniform(const std::string& pName, float pValue) -> void;

    inline auto GetId() const -> GLuint { return mProgramId; }
};

}
