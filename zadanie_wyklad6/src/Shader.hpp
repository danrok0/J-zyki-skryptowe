// ============================================================================
// Shader.hpp
// Klasa odpowiedzialna za potok shaderow (program dzialajacy na karcie graficznej).
// Co robi krok po kroku:
//   1. Wczytuje kod z plikow shaders/vertex.glsl oraz shaders/fragment.glsl.
//   2. Kompiluje oba shadery i laczy je w jeden "program" OpenGL (pole id).
//   3. Udostepnia proste funkcje SetInt, SetFloat, SetVec3, SetMat4 itd.,
//      ktorymi w C++ wysylamy dane do zmiennych "uniform" w shaderach.
// ============================================================================
#pragma once

#include "Common.hpp"
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

class Shader
{
public:
    GLuint id = 0; // Numer (uchwyt) skompilowanego programu shaderowego w OpenGL

    Shader() = default;
    ~Shader() { Destroy(); } // Przy niszczeniu obiektu zwalniamy pamiec na GPU

    // Blokujemy kopiowanie obiektu Shader, zeby przypadkiem dwa obiekty nie usunely tego samego programu GPU
    Shader(const Shader&) = delete;
    Shader& operator=(const Shader&) = delete;

    // Wczytuje oba pliki shaderow, kompiluje je i laczy w jeden program.
    // Zwraca true, jesli wszystko sie udalo.
    bool LoadFromFiles(const std::string& vertexPath, const std::string& fragmentPath)
    {
        // 1. Odczyt tresci plikow tekstowych .glsl z dysku
        std::string vertCode = ReadFile(vertexPath);
        std::string fragCode = ReadFile(fragmentPath);
        if (vertCode.empty() || fragCode.empty())
            return false;

        // 2. Kompilacja kazdego shadera z osobna
        GLuint vert = CompileShader(GL_VERTEX_SHADER, vertCode.c_str(), vertexPath);
        GLuint frag = CompileShader(GL_FRAGMENT_SHADER, fragCode.c_str(), fragmentPath);

        // 3. Utworzenie programu na GPU i polaczenie (linkowanie) obu shaderow razem
        id = glCreateProgram();
        glAttachShader(id, vert);
        glAttachShader(id, frag);
        glLinkProgram(id);

        // 4. Sprawdzenie czy linkowanie sie powiodlo (np. czy zmienne out z vertexa pasuja do in z fragmenta)
        GLint success = 0;
        glGetProgramiv(id, GL_LINK_STATUS, &success);
        if (!success)
        {
            char log[1024];
            glGetProgramInfoLog(id, sizeof(log), nullptr, log);
            std::cerr << "Blad linkowania programu shaderow:\n" << log << "\n";
        }

        // Pojedyncze shadery po polaczeniu w program nie sa juz potrzebne - mozemy je skasowac
        glDeleteShader(vert);
        glDeleteShader(frag);
        return success != 0;
    }

    // Wlacza ten program shaderowy do uzycia przy kolejnych wywolaniach rysowania
    void Use() const { glUseProgram(id); }

    // Usuwa program z pamieci karty graficznej
    void Destroy()
    {
        if (id != 0)
        {
            glDeleteProgram(id);
            id = 0;
        }
    }

    // --- Funkcje wysylajace pojedyncze zmienne "uniform" z C++ do shadera ---
    // glGetUniformLocation znajduje w shaderze adres zmiennej po jej nazwie,
    // a glUniform... wpisuje tam nasza wartosc z C++.

    void SetInt(const std::string& name, int value) const
    {
        glUniform1i(glGetUniformLocation(id, name.c_str()), value);
    }

    void SetFloat(const std::string& name, float value) const
    {
        glUniform1f(glGetUniformLocation(id, name.c_str()), value);
    }

    void SetVec3(const std::string& name, const glm::vec3& v) const
    {
        glUniform3fv(glGetUniformLocation(id, name.c_str()), 1, glm::value_ptr(v));
    }

    void SetMat3(const std::string& name, const glm::mat3& m) const
    {
        // GL_FALSE oznacza, ze nie transponujemy macierzy (GLM i OpenGL uzywaja tego samego ukladu)
        glUniformMatrix3fv(glGetUniformLocation(id, name.c_str()), 1, GL_FALSE, glm::value_ptr(m));
    }

    void SetMat4(const std::string& name, const glm::mat4& m) const
    {
        glUniformMatrix4fv(glGetUniformLocation(id, name.c_str()), 1, GL_FALSE, glm::value_ptr(m));
    }

    // Wysyla cala strukture MaterialParam pole po polu do "myMaterial" w fragment shaderze
    void SetMaterial(const MaterialParam& mat) const
    {
        SetVec3("myMaterial.Ambient", mat.Ambient);
        SetVec3("myMaterial.Diffuse", mat.Diffuse);
        SetVec3("myMaterial.Specular", mat.Specular);
        SetFloat("myMaterial.Shininess", mat.Shininess);
    }

    // Wysyla cala strukture LightParam pole po polu (np. "dirLight" albo "pointLight[0]")
    void SetLight(const std::string& uniformName, const LightParam& light) const
    {
        SetVec3(uniformName + ".Ambient", light.Ambient);
        SetVec3(uniformName + ".Diffuse", light.Diffuse);
        SetVec3(uniformName + ".Specular", light.Specular);
        SetVec3(uniformName + ".Attenuation", light.Attenuation);
        SetVec3(uniformName + ".Position", light.Position);
        SetVec3(uniformName + ".Direction", light.Direction);
    }

private:
    // Pomocnicze wczytanie calego pliku tekstowego do jednego stringa
    static std::string ReadFile(const std::string& path)
    {
        std::ifstream file(path);
        if (!file.is_open())
        {
            std::cerr << "Nie mozna otworzyc pliku shadera: " << path << "\n";
            return "";
        }
        std::stringstream ss;
        ss << file.rdbuf();
        return ss.str();
    }

    // Pomocnicza kompilacja pojedynczego shadera (vertex albo fragment)
    static GLuint CompileShader(GLenum type, const char* source, const std::string& path)
    {
        GLuint shader = glCreateShader(type);
        glShaderSource(shader, 1, &source, nullptr);
        glCompileShader(shader);

        GLint success = 0;
        glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
        if (!success)
        {
            char log[1024];
            glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
            std::cerr << "Blad kompilacji shadera (" << path << "):\n" << log << "\n";
        }
        return shader;
    }
};
