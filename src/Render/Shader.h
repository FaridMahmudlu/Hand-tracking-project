#pragma once

#include <string>

#include <GL/glew.h>

class Shader {
public:
  Shader() = default;
  ~Shader();

  bool Load(const char* vertexSrc, const char* fragmentSrc, const char* label);
  void Destroy();
  void Use() const;

  GLint GetUniform(const char* name) const;

  GLuint Program() const { return program_; }

private:
  GLuint program_ = 0;
};