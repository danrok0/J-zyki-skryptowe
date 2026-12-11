// ============================================================================
// Common.hpp
// Wspolny plik dolaczany do wszystkich klas w projekcie.
// Zawiera:
//   1. Biblioteki OpenGL (GLAD, GLFW) i matematyczne (GLM - wektory i macierze).
//   2. Makro CHECK_GL_ERRORS() z wykladu do wykrywania bledow OpenGL.
//   3. Struktury C++ MaterialParam i LightParam (odpowiedniki struktur w GLSL).
// ============================================================================
#pragma once

#include <glad/glad.h>               // Udostepnia nowoczesne funkcje OpenGL (glCreateProgram, glDrawArrays itd.)
#include <GLFW/glfw3.h>              // Tworzy okno, obsluguje klawiature, myszke i czas
#include <glm/glm.hpp>               // Typy matematyczne: vec2, vec3, mat3, mat4
#include <glm/gtc/matrix_transform.hpp> // Funkcje: translate, rotate, scale, perspective, lookAt
#include <glm/gtc/type_ptr.hpp>      // value_ptr() - zamienia vec3/mat4 na surowy wskaznik float* dla OpenGL/ImGui

#include <cstdio>

// ----------------------------------------------------------------------------
// Makro sprawdzajace bledy OpenGL z wykladu (slajd 3).
// OpenGL nie rzuca wyjatkow C++ jak cos pojdzie nie tak - zamiast tego zapisuje
// kod bledu w swojej kolejce. Wywolanie CHECK_GL_ERRORS() wyciaga wszystkie bledy
// z kolejki i wypisuje je w konsoli wraz z plikiem i numerem linii.
// ----------------------------------------------------------------------------
#define CHECK_GL_ERRORS()                                                         \
    do {                                                                          \
        GLenum err;                                                               \
        while ((err = glGetError()) != GL_NO_ERROR)                               \
            fprintf(stderr, "OpenGL Error: 0x%X in %s at line %d\n",              \
                    (unsigned)err, __FILE__, __LINE__);                           \
    } while (0)

// ----------------------------------------------------------------------------
// Struktura parametrow materialu obiektu (slajd 13, 27).
// Kazdy obiekt na scenie ma swoj material, ktory decyduje czy obiekt jest
// matowy (Specular ~ 0) czy blyszczacy (Specular ~ 1, wysokie Shininess).
// Wszystkie wektory RGB maja wartosci z zakresu od 0.0 do 1.0.
// ----------------------------------------------------------------------------
struct MaterialParam
{
    glm::vec3 Ambient   = glm::vec3(0.2f);  // Ma: jak mocno obiekt odbija swiatlo otoczenia (w cieniu)
    glm::vec3 Diffuse   = glm::vec3(1.0f);  // Md: jak mocno odbija glowne swiatlo rozproszone
    glm::vec3 Specular  = glm::vec3(1.0f);  // Ms: jak mocny jest blysk (0.0 = calkiem matowy, 1.0 = blyszczacy)
    float     Shininess = 32.0f;            // MSh: ostrosc/skupienie blysku (od 1 do 128)
};

// ----------------------------------------------------------------------------
// Struktura parametrow zrodla swiatla (slajd 10, 11, 26).
// Przechowuje kolory swiatla, tlumienie z odlegloscia oraz pozycje/kierunek.
// Wysylamy ja z C++ do shadera za pomoca funkcji Shader::SetLight().
// ----------------------------------------------------------------------------
struct LightParam
{
    glm::vec3 Ambient     = glm::vec3(0.1f);                   // La: delikatne swiatlo otoczenia
    glm::vec3 Diffuse     = glm::vec3(1.0f);                   // Ld: glowny kolor swiatla (uzywany tez jako kolor sfery w Zadaniu 3)
    glm::vec3 Specular    = glm::vec3(1.0f);                   // Ls: kolor refleksow / blyskow
    glm::vec3 Attenuation = glm::vec3(1.0f, 0.0f, 0.0f);       // Tlumienie: (x=stale, y=liniowe, z=kwadratowe)
    glm::vec3 Position    = glm::vec3(0.0f, 3.0f, 0.0f);       // Pozycja na scenie (dla swiatla punktowego)
    glm::vec3 Direction   = glm::vec3(-0.5f, -1.0f, -0.4f);    // Kierunek swiecenia (dla swiatla kierunkowego)
};
