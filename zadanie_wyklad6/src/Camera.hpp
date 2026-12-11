// ============================================================================
// Camera.hpp
// Prosta kamera swobodna pozwalajaca ogladac scene z dowolnej strony.
// Sterowanie:
//   - WSAD / Strzalki: chodzenie do przodu, tylu i na boki
//   - Q / E: ruch pionowy w dol i w gore
//   - Przeciaganie myszka (poza panelem ImGui): rozgladanie sie (yaw/pitch)
// ============================================================================
#pragma once

#include "Common.hpp"
#include <cmath>

class Camera
{
public:
    glm::vec3 position = glm::vec3(-1.2f, 4.6f, 13.5f); // Pozycja startowa kamery przed scena
    float yaw   = -86.0f; // Kat obrotu lewo-prawo (-90 patrzy prosto w -Z; -86 lekko w prawo, by panel ImGui po lewej nie zaslanial modeli)
    float pitch = -17.0f; // Kat patrzenia gora-dol (ujemny = lekko w dol na podloge i obiekty)
    float moveSpeed   = 6.0f; // Predkosc ruchu w jednostkach na sekunde
    float sensitivity = 0.2f; // Czulosc obrotu myszka

    // Wylicza znormalizowany wektor "gdzie patrzy kamera" na podstawie katow yaw i pitch
    glm::vec3 GetFront() const
    {
        glm::vec3 front;
        front.x = std::cos(glm::radians(yaw)) * std::cos(glm::radians(pitch));
        front.y = std::sin(glm::radians(pitch));
        front.z = std::sin(glm::radians(yaw)) * std::cos(glm::radians(pitch));
        return glm::normalize(front);
    }

    // Buduje macierz widoku matView (przesuwa i obraca cala scene wzgledem kamery).
    // glm::lookAt(skad_patrzymy, na_co_patrzymy, gdzie_jest_gora)
    glm::mat4 GetViewMatrix() const
    {
        return glm::lookAt(position, position + GetFront(), glm::vec3(0.0f, 1.0f, 0.0f));
    }

    // Obsluga poruszania sie klawiatura (mnozenie przez deltaTime sprawia, ze predkosc nie zalezy od liczby FPS)
    void ProcessKeyboard(GLFWwindow* window, float deltaTime)
    {
        float velocity = moveSpeed * deltaTime;
        glm::vec3 front = GetFront();
        // Wektor "w prawo" to iloczyn wektorowy (cross) kierunku patrzenia i osi Y (gory)
        glm::vec3 right = glm::normalize(glm::cross(front, glm::vec3(0.0f, 1.0f, 0.0f)));
        glm::vec3 up(0.0f, 1.0f, 0.0f);

        if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS)
            position += front * velocity;
        if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS)
            position -= front * velocity;
        if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS)
            position -= right * velocity;
        if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS)
            position += right * velocity;
        if (glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS)
            position += up * velocity;
        if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS)
            position -= up * velocity;
    }

    // Obracanie kamery po przesunieciu myszki o (dx, dy) pikseli
    void ProcessMouseDrag(float dx, float dy)
    {
        yaw   += dx * sensitivity;
        pitch += dy * sensitivity;

        // Blokujemy patrzenie idealnie pionowo w gore/dol, zeby kamera nie zrobila "fikolka"
        if (pitch > 85.0f)  pitch = 85.0f;
        if (pitch < -85.0f) pitch = -85.0f;
    }
};
