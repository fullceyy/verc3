#include "Shader.h"
#include "Exception.h"

#include <fstream>
#include <sstream>
#include <utility>
#include <print>

using namespace VerceGL;

Shader::Shader(const char* pVertexSrc, const char* pFragSrc)
: mName(std::string(pVertexSrc) + " + " + pFragSrc)
{
    const GLuint vertex_id = Compile(GL_VERTEX_SHADER, pVertexSrc);
    const GLuint frag_id = Compile(GL_FRAGMENT_SHADER, pFragSrc);

    mProgramId = glCreateProgram();
    glAttachShader(mProgramId, vertex_id);
    glAttachShader(mProgramId, frag_id);

    Link();

    glDetachShader(mProgramId, vertex_id);
    glDetachShader(mProgramId, frag_id);
    glDeleteShader(vertex_id);
    glDeleteShader(frag_id);
}

Shader::Shader(const char* pComputeSrc)
: mName(pComputeSrc)
{
    const GLuint comp_id = Compile(GL_COMPUTE_SHADER, pComputeSrc);

    mProgramId = glCreateProgram();
    glAttachShader(mProgramId, comp_id);

    Link();

    glDetachShader(mProgramId, comp_id);
    glDeleteShader(comp_id);
}

Shader::~Shader()
{
    glDeleteProgram(mProgramId); // 0 is silently ignored
}

Shader::Shader(Shader&& other) noexcept
: mProgramId(std::exchange(other.mProgramId, 0)), mName(std::move(other.mName)), mCachedLocations(std::move(other.mCachedLocations)) {}

Shader& Shader::operator=(Shader&& other) noexcept
{
    if(this != &other)
    {
        glDeleteProgram(mProgramId);
        mProgramId = std::exchange(other.mProgramId, 0);
        mName = std::move(other.mName);
        mCachedLocations = std::move(other.mCachedLocations);
    }
    return *this;
}

// Expands `#include "name"` lines recursively, relative to the including file's directory.
// #version must stay the first line of the top-level file; included files must not declare it.
std::string Shader::Read(const std::filesystem::path& pPath, int pDepth)
{
    if(pDepth > 8)
        throw VerceBase::Exception("Shader include depth exceeded at " + pPath.string());

    std::ifstream file(pPath, std::ios::binary);
    if(!file)
        throw VerceBase::Exception("Failed to read shader source file " + pPath.string());

    std::stringstream out;
    std::string line;
    while(std::getline(file, line))
    {
        const auto first = line.find_first_not_of(" \t");
        if(first != std::string::npos && line.compare(first, 8, "#include") == 0)
        {
            const auto open = line.find('"', first);
            const auto close = line.find('"', open + 1);
            if(open == std::string::npos || close == std::string::npos)
                throw VerceBase::Exception("Malformed #include in " + pPath.string() + ": " + line);
            out << Read(pPath.parent_path() / line.substr(open + 1, close - open - 1), pDepth + 1) << '\n';
        }
        else
        {
            out << line << '\n';
        }
    }
    return out.str();
}

GLuint Shader::Compile(GLenum pStage, const std::filesystem::path& pPath)
{
    const std::string src = Read(pPath);
    const char* src_ptr = src.c_str();

    const GLuint id = glCreateShader(pStage);
    glShaderSource(id, 1, &src_ptr, nullptr);
    glCompileShader(id);

    GLint result = GL_FALSE;
    GLint log_len = 0;
    glGetShaderiv(id, GL_COMPILE_STATUS, &result);
    glGetShaderiv(id, GL_INFO_LOG_LENGTH, &log_len);

    std::string info_log;
    if(log_len > 1)
    {
        info_log.resize(static_cast<std::size_t>(log_len));
        glGetShaderInfoLog(id, log_len, nullptr, info_log.data());
    }
    if(result == GL_FALSE)
    {
        glDeleteShader(id);
        throw VerceBase::Exception("Shader compilation failed: " + pPath.string() + "\n" + info_log);
    }
    if(!info_log.empty())
        std::println("Shader compile log ({}): {}", pPath.string(), info_log);
    return id;
}

void Shader::Link()
{
    glLinkProgram(mProgramId);

    GLint result = GL_FALSE;
    GLint log_len = 0;
    glGetProgramiv(mProgramId, GL_LINK_STATUS, &result);
    glGetProgramiv(mProgramId, GL_INFO_LOG_LENGTH, &log_len);

    std::string info_log;
    if(log_len > 1)
    {
        info_log.resize(static_cast<std::size_t>(log_len));
        glGetProgramInfoLog(mProgramId, log_len, nullptr, info_log.data());
    }
    if(result == GL_FALSE)
        throw VerceBase::Exception("Shader linking failed: " + mName + "\n" + info_log);
}

auto Shader::Bind() const -> void
{
    glUseProgram(mProgramId);
}

auto Shader::Unbind() const -> void
{
    glUseProgram(0);
}

auto Shader::GetUniformLocation(const std::string& pName) -> GLint
{
    if(const auto it = mCachedLocations.find(pName); it != mCachedLocations.end())
        return it->second;

    const GLint loc = glGetUniformLocation(mProgramId, pName.c_str());
    mCachedLocations[pName] = loc;
    return loc;
}

// glProgramUniform* (DSA) so setting a uniform never depends on which program is bound.
auto Shader::Vec2Uniform(const std::string& pName, glm::vec2 pValue) -> void
{
    glProgramUniform2f(mProgramId, GetUniformLocation(pName), pValue.x, pValue.y);
}

auto Shader::Vec3Uniform(const std::string& pName, glm::vec3 pValue) -> void
{
    glProgramUniform3f(mProgramId, GetUniformLocation(pName), pValue.x, pValue.y, pValue.z);
}

auto Shader::Vec4Uniform(const std::string& pName, glm::vec4 pValue) -> void
{
    glProgramUniform4f(mProgramId, GetUniformLocation(pName), pValue.x, pValue.y, pValue.z, pValue.w);
}

auto Shader::Mat3Uniform(const std::string& pName, const glm::mat3& pValue) -> void
{
    glProgramUniformMatrix3fv(mProgramId, GetUniformLocation(pName), 1, GL_FALSE, &pValue[0][0]);
}

auto Shader::Mat4Uniform(const std::string& pName, const glm::mat4& pValue) -> void
{
    glProgramUniformMatrix4fv(mProgramId, GetUniformLocation(pName), 1, GL_FALSE, &pValue[0][0]);
}

auto Shader::IntUniform(const std::string& pName, int pValue) -> void
{
    glProgramUniform1i(mProgramId, GetUniformLocation(pName), pValue);
}

auto Shader::FloatUniform(const std::string& pName, float pValue) -> void
{
    glProgramUniform1f(mProgramId, GetUniformLocation(pName), pValue);
}
