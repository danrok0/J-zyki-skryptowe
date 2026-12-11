// ============================================================================
// SceneObject.hpp
// Klasa reprezentujaca pojedynczy obiekt na naszej scenie 3D (np. Golem, Wieza).
// Laczy w jednym miejscu:
//   - Siatke 3D (Mesh*) - ksztalt obiektu
//   - Teksture (Texture*) - obrazek na powierzchni
//   - Material (MaterialParam) - czy jest matowy czy blyszczacy (Zadanie 1.3 i 1.4)
//   - Polozenie, obrot i skale + prosta animacje ruchu/obrotu (Zadanie 1)
// ============================================================================
#pragma once

#include "Common.hpp"
#include "Mesh.hpp"
#include "Texture.hpp"
#include "Shader.hpp"
#include <cmath>
#include <string>

class SceneObject
{
public:
    std::string   name;             // Nazwa obiektu wyswietlana m.in. w menu ImGui
    Mesh*         mesh    = nullptr; // Wskaznik na wczytana siatke .obj lub podloge
    Texture*      texture = nullptr; // Wskaznik na teksture przypisana do obiektu
    MaterialParam material;          // Wlasny material obiektu (Ambient, Diffuse, Specular, Shininess)

    // Transformacje obiektu w swiecie 3D
    glm::vec3 basePosition = glm::vec3(0.0f); // Srodek orbity (uzywany gdy obiekt krazy po okregu)
    glm::vec3 position     = glm::vec3(0.0f); // Aktualna pozycja (x, y, z)
    glm::vec3 rotationDeg  = glm::vec3(0.0f); // Obrot w stopniach wokol osi X, Y, Z
    glm::vec3 scale        = glm::vec3(1.0f); // Rozmiar obiektu

    // Ustawienia animacji obiektu (Zadanie 1: obiekty obracajace sie i przesuwajace)
    bool  animateRotate = false; // Czy obiekt obraca sie w miejscu wokol osi Y
    bool  animateOrbit  = false; // Czy obiekt przesuwa sie po okregu i obraca (np. Ogar)
    float rotateSpeed   = 45.0f; // Predkosc obrotu w stopniach na sekunde
    float orbitRadius   = 0.0f;  // Promien okregu, po ktorym porusza sie obiekt
    float orbitSpeed    = 1.0f;  // Predkosc poruszania po okregu

    // Aktualizuje pozycje lub obrot obiektu w zaleznosci od czasu programu (w sekundach)
    void Update(float timeSec)
    {
        if (animateOrbit)
        {
            // Ruch po okregu na plaszczyznie poziomej (X, Z) za pomoca cos i sin
            position.x = basePosition.x + std::cos(timeSec * orbitSpeed) * orbitRadius;
            position.z = basePosition.z + std::sin(timeSec * orbitSpeed) * orbitRadius;
            // Jednoczesnie obracamy obiekt zgodnie z ruchem po okregu
            rotationDeg.y = -glm::degrees(timeSec * orbitSpeed);
        }
        else if (animateRotate)
        {
            // Zwykly obrot w miejscu wokol osi pionowej Y
            rotationDeg.y = timeSec * rotateSpeed;
        }
    }

    // Sklada macierz modelu matModel z przesuniecia, obrotu i skalowania.
    // Kolejnosc w kodzie (translate -> rotate -> scale) sprawia, ze najpierw obiekt sie skaluje,
    // potem obraca wokol wlasnego srodka, a na koncu przesuwa na docelowe miejsce na scenie.
    glm::mat4 GetModelMatrix() const
    {
        glm::mat4 mat(1.0f); // Macierz jednostkowa (nic nie zmienia)
        mat = glm::translate(mat, position);
        mat = glm::rotate(mat, glm::radians(rotationDeg.x), glm::vec3(1.0f, 0.0f, 0.0f));
        mat = glm::rotate(mat, glm::radians(rotationDeg.y), glm::vec3(0.0f, 1.0f, 0.0f));
        mat = glm::rotate(mat, glm::radians(rotationDeg.z), glm::vec3(0.0f, 0.0f, 1.0f));
        mat = glm::scale(mat, scale);
        return mat;
    }

    // Wysyla macierze, material i teksture do shadera, a nastepnie rysuje siatke obiektu
    void Draw(const Shader& shader) const
    {
        if (!mesh)
            return;

        glm::mat4 matModel = GetModelMatrix();

        // Macierz normalna: transpose(inverse(matModel)) wyciete do 3x3 (slajd 34).
        // Liczymy ja raz na CPU dla calego obiektu (zamiast dla kazdego wierzcholka na GPU),
        // zeby obracane obiekty mialy zawsze poprawnie skierowane wektory normalne do swiatla.
        glm::mat3 matNormal = glm::mat3(glm::transpose(glm::inverse(matModel)));

        shader.SetMat4("matModel", matModel);
        shader.SetMat3("matNormal", matNormal);
        shader.SetMaterial(material);

        if (texture)
            texture->Bind(0); // Podpinamy teksture na slot 0 (tex_diffuse)

        mesh->Draw(); // Rysujemy trojkaty na ekranie
    }
};
