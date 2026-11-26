
#include "Util.h"

#include <GL/glew.h>
#include <fstream>
#include <sstream>
#include <iostream>
#include <string>

namespace {
    unsigned int compileShader(
        GLenum type,
        const char* path)
    {
        std::ifstream file(path);

        if (!file.is_open()) {
            std::cerr << "Cannot open shader: "
                << path << '\n';
            return 0;
        }

        std::stringstream buffer;
        buffer << file.rdbuf();

        std::string source = buffer.str();
        const char* code = source.c_str();

        unsigned int shader = glCreateShader(type);

        glShaderSource(shader, 1, &code, nullptr);
        glCompileShader(shader);

        int success = 0;
        glGetShaderiv(shader, GL_COMPILE_STATUS, &success);

        if (!success) {
            char log[1024] = {};
            glGetShaderInfoLog(shader, sizeof(log), nullptr, log);

            std::cerr << "Shader compilation error ("
                << path << "):\n"
                << log << '\n';

            glDeleteShader(shader);
            return 0;
        }

        std::cout << "Shader loaded: " << path << '\n';
        return shader;
    }
}

unsigned int createShader(
    const char* vsSource,
    const char* fsSource)
{
    unsigned int vertex = compileShader(
        GL_VERTEX_SHADER, vsSource
    );

    unsigned int fragment = compileShader(
        GL_FRAGMENT_SHADER, fsSource
    );

    if (!vertex || !fragment) {
        if (vertex) glDeleteShader(vertex);
        if (fragment) glDeleteShader(fragment);
        return 0;
    }

    unsigned int program = glCreateProgram();

    glAttachShader(program, vertex);
    glAttachShader(program, fragment);
    glLinkProgram(program);

    int success = 0;
    glGetProgramiv(program, GL_LINK_STATUS, &success);

    if (!success) {
        char log[1024] = {};
        glGetProgramInfoLog(program, sizeof(log), nullptr, log);
        std::cerr << "Shader linking error:\n" << log << '\n';

        glDeleteProgram(program);
        program = 0;
    }

    glDeleteShader(vertex);
    glDeleteShader(fragment);

    return program;
}
