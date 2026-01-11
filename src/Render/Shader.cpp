#include "Render/Shader.h"

#include <vector>

#include "Log.h"

namespace {

GLuint Compile(GLenum type, const char* src, const char* label) {
  GLuint shader = glCreateShader(type);
  glShaderSource(shader, 1, &src, nullptr);
  glCompileShader(shader);

  GLint ok = 0;
  glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
  if (!ok) {
    GLint len = 0;
    glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &len);
    std::vector<char> log(static_cast<size_t>(len) + 1);
    glGetShaderInfoLog(shader, len, nullptr, log.data());
    LOG_ERROR("Shader compile failed (%s): %s", label, log.data());
    glDeleteShader(shader);
    return 0;
  }

  return shader;
}

}

Shader::~Shader() {
  Destroy();
}

bool Shader::Load(const char* vertexSrc, const char* fragmentSrc, const char* label) {
  Destroy();

  GLuint vs = Compile(GL_VERTEX_SHADER, vertexSrc, label);
  if (!vs) {
    return false;
  }
  GLuint fs = Compile(GL_FRAGMENT_SHADER, fragmentSrc, label);
  if (!fs) {
    glDeleteShader(vs);
    return false;
  }

  program_ = glCreateProgram();
  glAttachShader(program_, vs);
  glAttachShader(program_, fs);
  glLinkProgram(program_);

  GLint ok = 0;
  glGetProgramiv(program_, GL_LINK_STATUS, &ok);
  if (!ok) {
    GLint len = 0;
    glGetProgramiv(program_, GL_INFO_LOG_LENGTH, &len);
    std::vector<char> log(static_cast<size_t>(len) + 1);
    glGetProgramInfoLog(program_, len, nullptr, log.data());
    LOG_ERROR("Shader link failed (%s): %s", label, log.data());
    glDeleteProgram(program_);
    program_ = 0;
    glDeleteShader(vs);
    glDeleteShader(fs);
    return false;
  }

  glDeleteShader(vs);
  glDeleteShader(fs);
  return true;
}

void Shader::Destroy() {
  if (program_ != 0) {
    glDeleteProgram(program_);
    program_ = 0;
  }
}

void Shader::Use() const {
  glUseProgram(program_);
}

GLint Shader::GetUniform(const char* name) const {
  return glGetUniformLocation(program_, name);
}