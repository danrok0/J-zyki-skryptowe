// ============================================================================
// app.cpp - GLOWNY PLIK PROGRAMU (Zadania 1 - 6, Wyklad 6 i 7)
//
// Co robi ten plik po kolei:
//   1. Uruchamia biblioteki GLFW (okno), GLAD (funkcje OpenGL) oraz ImGui (menu UI).
//   2. Wczytuje shadery (vertex.glsl i fragment.glsl), tekstury (.png) i modele (.obj).
//   3. Tworzy recznie podloge i mala sfere do pokazywania swiatel.
//   4. Ustawia obiekty na scenie (matowe i blyszczace, statyczne i ruchome) oraz 4 swiatla.
//   5. W glownej petli (az do zamkniecia okna):
//        - odbiera klawiature i myszke,
//        - aktualizuje ruch obiektow i swiatel (UpdateScene),
//        - rysuje cala scene 3D (DisplayScene),
//        - rysuje okienko sterowania ImGui (RenderUI).
// ============================================================================

// Ta linijka mowi bibliotece stb_image.h, zeby w tym pliku skompilowala swoj kod
// (w pozostalych plikach jak Texture.hpp jest tylko naglowek bez implementacji).
#define STB_IMAGE_IMPLEMENTATION

// Nasze klasy pomocnicze z folderu src/
#include "src/Common.hpp"
#include "src/Shader.hpp"
#include "src/Texture.hpp"
#include "src/Mesh.hpp"
#include "src/Camera.hpp"
#include "src/SceneObject.hpp"

// Biblioteka Dear ImGui do robienia prostego menu z przyciskami i suwakami (Zadanie 6)
#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>

#include <cmath>
#include <iostream>
#include <vector>

// ============================================================================
// GLOBALNY STAN APLIKACJI (zmienne dostepne dla funkcji rysujacych i callbackow)
// ============================================================================
const int NUMBER_OF_POINT_LIGHTS = 3; // Liczba swiatel punktowych (musi pasowac do fragment.glsl)

int windowWidth  = 1280; // Aktualna szerokosc okna w pikselach
int windowHeight = 720;  // Aktualna wysokosc okna w pikselach

Camera camera;              // Nasza kamera swobodna
bool   mouseDragging = false; // Czy uzytkownik trzyma przycisk myszki, zeby obracac kamere
double lastMouseX    = 0.0;   // Poprzednia pozycja X kursora (do liczenia przesuniecia dx)
double lastMouseY    = 0.0;   // Poprzednia pozycja Y kursora (do liczenia przesuniecia dy)

// --- Przelaczniki realizujace opcje z Zadan 1 - 6 ---
bool lightingEnabled   = true;  // Zadanie 1.5: true = z oswietleniem, false = bez oswietlenia
int  specularModel     = 0;     // Zadanie 1.2: 0 = model Phonga, 1 = model Blinna-Phonga
int  lightType         = 0;     // Zadanie 4:   0 = swiatlo punktowe, 1 = swiatlo kierunkowe
bool animateLights     = true;  // Zadanie 2:   true = swiatla sie poruszaja, false = stoja w miejscu
int  activePointLights = 3;     // Zadanie 5:   ile swiatel punktowych swieci jednoczesnie (0..3)
bool showLightSpheres  = true;  // Zadanie 3:   czy pokazywac male kulki w pozycji swiatel punktowych

// Ktore swiatlo i ktory obiekt jest aktualnie wybrany do edycji w panelu ImGui (Zadanie 6)
int selectedLightIdx  = 0;
int selectedObjectIdx = 4; // domyslnie indeks 4 = "Golem (Blyszczacy)"

// Dane swiatel, lista obiektow na scenie oraz siatka kulki dla Zadania 3
LightParam pointLights[NUMBER_OF_POINT_LIGHTS]; // Tablica 3 swiatel punktowych
LightParam dirLight;                            // Jedno swiatlo kierunkowe (Slonce)
std::vector<SceneObject> sceneObjects;          // Wszystkie obiekty rysowane na scenie
Mesh sphereMesh;                                // Siatka malej sfery wskazujacej pozycje swiatla

// ============================================================================
// CALLBACKI GLFW (funkcje wywolywane automatycznie przy zdarzeniach okna/klawiatury/myszy)
// ============================================================================

// Wywoluje sie automatycznie, gdy uzytkownik zmieni rozmiar okna programu
void FramebufferSizeCallback(GLFWwindow*, int width, int height)
{
    if (width > 0 && height > 0)
    {
        windowWidth  = width;
        windowHeight = height;
        // Informujemy OpenGL o nowym rozmiarze obszaru rysowania
        glViewport(0, 0, width, height);
    }
}

// Wywoluje sie w momencie wcisniecia klawisza na klawiaturze (jednorazowe klikniecia)
void KeyCallback(GLFWwindow* window, int key, int, int action, int)
{
    // Reagujemy tylko na moment wcisniecia klawisza (nie przy puszczaniu ani przytrzymaniu)
    if (action != GLFW_PRESS)
        return;

    // Jesli uzytkownik wpisuje akurat liczbe w polu tekstowym ImGui, nie przechwytujemy skrotow
    if (ImGui::GetIO().WantCaptureKeyboard)
        return;

    if (key == GLFW_KEY_ESCAPE)
        glfwSetWindowShouldClose(window, GLFW_TRUE); // Zamkniecie okna klawiszem ESC
    else if (key == GLFW_KEY_L)
        lightingEnabled = !lightingEnabled;          // L -> wlacz/wylacz oswietlenie (Zad. 1.5)
    else if (key == GLFW_KEY_B || key == GLFW_KEY_M)
        specularModel = (specularModel == 0) ? 1 : 0; // B lub M -> Phong / Blinn-Phong (Zad. 1.2)
    else if (key == GLFW_KEY_T)
        lightType = (lightType == 0) ? 1 : 0;        // T -> punktowe / kierunkowe (Zad. 4)
    else if (key == GLFW_KEY_P)
        animateLights = !animateLights;              // P -> wlacz/wylacz animacje swiatla (Zad. 2)
    else if (key >= GLFW_KEY_0 && key <= GLFW_KEY_3)
        activePointLights = key - GLFW_KEY_0;        // 0..3 -> liczba aktywnych swiatel (Zad. 5)
}

// Wywoluje sie przy kliknieciu lub puszczeniu przycisku myszki
void MouseButtonCallback(GLFWwindow* window, int button, int action, int)
{
    // Jesli kursor jest nad oknem ImGui (np. klikamy suwak), nie obracamy kamery
    if (ImGui::GetIO().WantCaptureMouse)
    {
        mouseDragging = false;
        return;
    }

    if (button == GLFW_MOUSE_BUTTON_LEFT || button == GLFW_MOUSE_BUTTON_RIGHT)
    {
        if (action == GLFW_PRESS)
        {
            mouseDragging = true;
            glfwGetCursorPos(window, &lastMouseX, &lastMouseY); // Zapamietujemy miejsce startu przeciagania
        }
        else if (action == GLFW_RELEASE)
        {
            mouseDragging = false;
        }
    }
}

// Wywoluje sie przy kazdym ruchu kursora myszki
void CursorPosCallback(GLFWwindow*, double xpos, double ypos)
{
    if (!mouseDragging || ImGui::GetIO().WantCaptureMouse)
        return;

    // Liczymy o ile pikseli przesunela sie myszka od ostatniej klatki
    float dx = static_cast<float>(xpos - lastMouseX);
    float dy = static_cast<float>(lastMouseY - ypos); // Odwrocone Y, bo w oknie Y rosnie w dol
    lastMouseX = xpos;
    lastMouseY = ypos;

    camera.ProcessMouseDrag(dx, dy);
}

// ============================================================================
// INICJALIZACJA SWIATEL (Zadania 2, 4, 5)
// Ustawiamy startowe parametry dla 3 roznych swiatel punktowych i 1 kierunkowego.
// ============================================================================
void InitLights()
{
    // Swiatlo 0: ciepla biel / zlote (krazy wysoko nad srodkiem sceny)
    pointLights[0].Ambient     = glm::vec3(0.12f, 0.12f, 0.12f);
    pointLights[0].Diffuse     = glm::vec3(1.00f, 0.95f, 0.80f);
    pointLights[0].Specular    = glm::vec3(1.00f, 1.00f, 1.00f);
    pointLights[0].Attenuation = glm::vec3(1.00f, 0.06f, 0.012f); // Lagodne tlumienie z odlegloscia
    pointLights[0].Position    = glm::vec3(0.00f, 3.30f, 1.50f);

    // Swiatlo 1: fioletowo-rozowe (oswietla lewa strone sceny - Golema i Glaz)
    pointLights[1].Ambient     = glm::vec3(0.08f, 0.04f, 0.08f);
    pointLights[1].Diffuse     = glm::vec3(1.00f, 0.35f, 0.85f);
    pointLights[1].Specular    = glm::vec3(1.00f, 0.65f, 0.95f);
    pointLights[1].Attenuation = glm::vec3(1.00f, 0.07f, 0.020f);
    pointLights[1].Position    = glm::vec3(-4.50f, 3.10f, 1.80f);

    // Swiatlo 2: turkusowe / cyjan (oswietla prawa strone sceny - Czarownika i Grzyba)
    pointLights[2].Ambient     = glm::vec3(0.04f, 0.08f, 0.08f);
    pointLights[2].Diffuse     = glm::vec3(0.25f, 0.95f, 1.00f);
    pointLights[2].Specular    = glm::vec3(0.60f, 1.00f, 1.00f);
    pointLights[2].Attenuation = glm::vec3(1.00f, 0.07f, 0.020f);
    pointLights[2].Position    = glm::vec3(4.50f, 2.90f, 1.80f);

    // Swiatlo kierunkowe (globalne, Zadanie 4 - dziala jak Slonce)
    dirLight.Ambient     = glm::vec3(0.22f, 0.22f, 0.22f);
    dirLight.Diffuse     = glm::vec3(1.00f, 0.95f, 0.88f);
    dirLight.Specular    = glm::vec3(1.00f, 1.00f, 1.00f);
    dirLight.Attenuation = glm::vec3(1.00f, 0.00f, 0.00f); // Brak tlumienia dla swiatla kierunkowego
    dirLight.Direction   = glm::vec3(-0.50f, -1.00f, -0.40f);
}

// ============================================================================
// AKTUALIZACJA POZYCJI SWIATEL I OBIEKTOW (wykonywana w kazdej klatce)
//   totalTime     - czas dzialania calego programu (dla animacji obiektow)
//   lightAnimTime - osobny zegar dla swiatel (zatrzymuje sie, gdy animateLights == false)
// ============================================================================
void UpdateScene(float totalTime, float lightAnimTime)
{
    if (animateLights)
    {
        // Ruch swiatel punktowych (Zadanie 2) - funkcje sin i cos robia plynne petle w powietrzu
        // Wysokosc y (~2.9 - 3.6) jest dobrana tak, aby kulki lataly nad modelami bez kolizji.
        pointLights[0].Position = glm::vec3(
            std::cos(lightAnimTime * 0.9f) * 3.0f,
            3.3f + std::sin(lightAnimTime * 1.5f) * 0.3f,
            0.5f + std::sin(lightAnimTime * 0.9f) * 3.0f
        );

        pointLights[1].Position = glm::vec3(
            -4.5f + std::sin(lightAnimTime * 1.1f) * 1.2f,
            3.1f + std::cos(lightAnimTime * 1.7f) * 0.3f,
            1.8f + std::cos(lightAnimTime * 0.8f) * 1.0f
        );

        pointLights[2].Position = glm::vec3(
            4.5f + std::cos(lightAnimTime * 1.0f) * 1.2f,
            2.9f + std::sin(lightAnimTime * 1.6f) * 0.3f,
            1.8f + std::sin(lightAnimTime * 0.9f) * 1.0f
        );

        // Powolna zmiana kierunku swiatla kierunkowego - efekt wedrujacego Slonca (Zadanie 2 + 4)
        dirLight.Direction = glm::vec3(
            std::cos(lightAnimTime * 0.6f) * 0.8f,
            -1.0f,
            std::sin(lightAnimTime * 0.6f) * 0.8f
        );
    }

    // Aktualizujemy wszystkie ruchome i obracajace sie obiekty na scenie (Zadanie 1)
    for (auto& obj : sceneObjects)
        obj.Update(totalTime);
}

// ============================================================================
// RENDEROWANIE CALOSCI SCENY 3D
// Zgodnie z wykladem (slajd 3) na poczatku i na koncu sprawdzamy bledy makrem CHECK_GL_ERRORS().
// ============================================================================
void DisplayScene(const Shader& shader)
{
    CHECK_GL_ERRORS();

    // 1. Czyscimy ekran ciemnoszarym tlem oraz bufor glebokosci (Z-bufor, zeby obiekty z tylu nie zaslanialy przednich)
    glClearColor(0.14f, 0.15f, 0.18f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    // 2. Liczymy macierz widoku (z kamery) oraz macierz perspektywy (kat widzenia 45 stopni)
    glm::mat4 matView = camera.GetViewMatrix();
    float aspect = (windowHeight > 0) ? (float(windowWidth) / float(windowHeight)) : 1.0f;
    glm::mat4 matProj = glm::perspective(glm::radians(45.0f), aspect, 0.1f, 100.0f);

    // 3. Wyliczenie pozycji kamery z macierzy widoku (dokladny wzor ze slajdu 28 wykladu!)
    //    Odwracamy macierz widoku i bierzemy jej 4. kolumne ([3]), ktora zawiera pozycje oka w swiecie.
    glm::vec3 cameraPos = glm::vec3(glm::inverse(matView)[3]);

    // 4. Wlaczamy nasz program shaderowy i wysylamy wspolne zmienne uniform dla calej sceny
    shader.Use();
    shader.SetMat4("matView", matView);
    shader.SetMat4("matProj", matProj);
    shader.SetVec3("cameraPos", cameraPos);
    shader.SetInt("tex_diffuse", 0); // Mowi shaderowi, ze tekstura obiektu bedzie podpieta pod slot 0

    // Flagi sterujace scenariuszem w fragment shaderze (Zadania 1-5)
    shader.SetInt("renderMode", lightingEnabled ? 1 : 0); // 1 = z oswietleniem, 0 = bez oswietlenia
    shader.SetInt("lightType", lightType);                // 0 = punktowe, 1 = kierunkowe
    shader.SetInt("specularModel", specularModel);        // 0 = Phong, 1 = Blinn-Phong
    shader.SetInt("activePointLights", activePointLights);

    // Wysylamy parametry swiatla kierunkowego oraz wszystkich 3 swiatel punktowych
    shader.SetLight("dirLight", dirLight);
    for (int i = 0; i < NUMBER_OF_POINT_LIGHTS; i++)
        shader.SetLight("pointLight[" + std::to_string(i) + "]", pointLights[i]);

    // 5. Rysujemy po kolei kazdy obiekt sceny (Podloga, Wieza, Glaz, Grzyb, Golem, Czarownik, Ogar)
    for (const auto& obj : sceneObjects)
        obj.Draw(shader);

    // 6. Zadanie 3: rysujemy male sfery w pozycjach aktywnych swiatel punktowych.
    //    Przelaczamy renderMode na 2, dzieki czemu shader ignoruje tekstury i cieniowanie,
    //    a maluje kulke jednolitym kolorem "solidColor" rownym skladowej Diffuse danego swiatla.
    if (lightingEnabled && lightType == 0 && showLightSpheres)
    {
        shader.SetInt("renderMode", 2);
        for (int i = 0; i < activePointLights; i++)
        {
            glm::mat4 matModel = glm::translate(glm::mat4(1.0f), pointLights[i].Position);
            shader.SetMat4("matModel", matModel);
            shader.SetMat3("matNormal", glm::mat3(1.0f));
            shader.SetVec3("solidColor", pointLights[i].Diffuse);
            sphereMesh.Draw();
        }
    }

    CHECK_GL_ERRORS();
}

// ============================================================================
// INTERFEJS UZYTKOWNIKA DEAR IMGUI (Zadanie 6)
// Rysuje nakladke z oknem opcji na wierzchu naszej sceny 3D.
// ============================================================================
void RenderUI()
{
    // Rozpoczynamy nowa klatke interfejsu ImGui
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();

    // Ustawiamy pozycje i rozmiar okienka tylko przy pierwszym uruchomieniu (pozniej mozna je przesuwac)
    ImGui::SetNextWindowPos(ImVec2(15, 15), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(360, 560), ImGuiCond_FirstUseEver);

    ImGui::Begin("Panel Oswietlenia (Zadania 1-6)");

    // Zadanie 1.5: przelaczanie renderingu z oswietleniem i bez
    ImGui::Checkbox("Oswietlenie wlaczone [L]", &lightingEnabled);
    ImGui::Separator();

    // Zadanie 1.2: wybor modelu swiatla odbiciowego
    ImGui::Text("Model swiatla odbiciowego [B]:");
    ImGui::RadioButton("Phong", &specularModel, 0);
    ImGui::SameLine();
    ImGui::RadioButton("Blinn-Phong", &specularModel, 1);
    ImGui::Separator();

    // Zadanie 4: przelaczanie swiatla punktowego / kierunkowego
    ImGui::Text("Typ oswietlenia [T]:");
    ImGui::RadioButton("Swiatlo punktowe", &lightType, 0);
    ImGui::SameLine();
    ImGui::RadioButton("Swiatlo kierunkowe", &lightType, 1);

    // Zadanie 2: wlaczanie i wylaczanie animacji swiatel
    ImGui::Checkbox("Animacja swiatla [P]", &animateLights);
    ImGui::Separator();

    if (lightType == 0)
    {
        // Zadanie 5 i Zadanie 3: suwak liczby aktywnych swiatel i widocznosc sfer
        ImGui::SliderInt("Aktywne swiatla [0-3]", &activePointLights, 0, NUMBER_OF_POINT_LIGHTS);
        ImGui::Checkbox("Pokaz sfery swiatel (Zad. 3)", &showLightSpheres);

        if (ImGui::CollapsingHeader("Parametry swiatla punktowego", ImGuiTreeNodeFlags_DefaultOpen))
        {
            const char* lightNames[] = { "Swiatlo 1 (Zlote)", "Swiatlo 2 (Rozowe)", "Swiatlo 3 (Turkusowe)" };
            ImGui::Combo("Wybierz swiatlo", &selectedLightIdx, lightNames, NUMBER_OF_POINT_LIGHTS);

            LightParam& L = pointLights[selectedLightIdx];
            ImGui::DragFloat3("Position", glm::value_ptr(L.Position), 0.1f);
            ImGui::ColorEdit3("Ambient (La)", glm::value_ptr(L.Ambient));
            ImGui::ColorEdit3("Diffuse (Ld)", glm::value_ptr(L.Diffuse));
            ImGui::ColorEdit3("Specular (Ls)", glm::value_ptr(L.Specular));
            ImGui::DragFloat3("Attenuation", glm::value_ptr(L.Attenuation), 0.005f, 0.0f, 2.0f, "%.4f");
        }
    }
    else
    {
        // Gdy aktywne jest swiatlo kierunkowe, pokazujemy jego parametry do edycji
        if (ImGui::CollapsingHeader("Parametry swiatla kierunkowego", ImGuiTreeNodeFlags_DefaultOpen))
        {
            ImGui::DragFloat3("Direction", glm::value_ptr(dirLight.Direction), 0.05f);
            ImGui::ColorEdit3("Ambient (La)", glm::value_ptr(dirLight.Ambient));
            ImGui::ColorEdit3("Diffuse (Ld)", glm::value_ptr(dirLight.Diffuse));
            ImGui::ColorEdit3("Specular (Ls)", glm::value_ptr(dirLight.Specular));
        }
    }

    // Sekcja pozwalajaca podejrzec i zmienic na zywo material wybranego obiektu
    if (ImGui::CollapsingHeader("Materialy obiektow (Zad. 1)"))
    {
        if (!sceneObjects.empty())
        {
            if (ImGui::BeginCombo("Obiekt", sceneObjects[selectedObjectIdx].name.c_str()))
            {
                for (int i = 0; i < static_cast<int>(sceneObjects.size()); i++)
                {
                    bool isSelected = (selectedObjectIdx == i);
                    if (ImGui::Selectable(sceneObjects[i].name.c_str(), isSelected))
                        selectedObjectIdx = i;
                    if (isSelected)
                        ImGui::SetItemDefaultFocus();
                }
                ImGui::EndCombo();
            }

            MaterialParam& M = sceneObjects[selectedObjectIdx].material;
            ImGui::ColorEdit3("Ambient (Ma)", glm::value_ptr(M.Ambient));
            ImGui::ColorEdit3("Diffuse (Md)", glm::value_ptr(M.Diffuse));
            ImGui::ColorEdit3("Specular (Ms)", glm::value_ptr(M.Specular));
            ImGui::SliderFloat("Shininess (MSh)", &M.Shininess, 1.0f, 128.0f);
        }
    }

    // Sciaga ze sterowania bezposrednio w aplikacji
    if (ImGui::CollapsingHeader("Sterowanie"))
    {
        ImGui::BulletText("WSAD / Strzalki: ruch kamery");
        ImGui::BulletText("Q / E: gora / dol");
        ImGui::BulletText("Przeciagniecie myszka: obrot kamery");
        ImGui::BulletText("L: wlacz/wylacz oswietlenie");
        ImGui::BulletText("B: Phong / Blinn-Phong");
        ImGui::BulletText("T: Punktowe / Kierunkowe");
        ImGui::BulletText("P: wlacz/wylacz animacje swiatla");
        ImGui::BulletText("0 - 3: liczba aktywnych swiatel");
    }

    ImGui::End();

    // Finalizujemy rysowanie interfejsu ImGui na wierzchu obrazu 3D
    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

// ============================================================================
// PUNKT STARTOWY PROGRAMU - main()
// ============================================================================
int main()
{
    // 1. Inicjalizacja GLFW i utworzenie okna z kontekstem OpenGL 3.3 Core
    if (!glfwInit())
    {
        std::cerr << "Nie udalo sie zainicjalizowac GLFW.\n";
        return -1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(
        windowWidth, windowHeight,
        "Programowanie grafiki w OpenGL - Oswietlenie (Zadania 1-6)",
        nullptr, nullptr
    );
    if (!window)
    {
        std::cerr << "Nie udalo sie utworzyc okna GLFW.\n";
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window); // Podpinamy kontekst OpenGL do tego okna
    glfwSwapInterval(1);            // Wlaczamy VSync (synchronizacja z odswiezaniem monitora)

    // Rejestrujemy nasze funkcje obslugi zdarzen (rozmiar okna, klawisze, myszka)
    glfwSetFramebufferSizeCallback(window, FramebufferSizeCallback);
    glfwSetKeyCallback(window, KeyCallback);
    glfwSetMouseButtonCallback(window, MouseButtonCallback);
    glfwSetCursorPosCallback(window, CursorPosCallback);

    // 2. Inicjalizacja GLAD (laduje wskazniki do wszystkich funkcji OpenGL ze sterownika GPU)
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
    {
        std::cerr << "Nie udalo sie zainicjalizowac GLAD.\n";
        glfwTerminate();
        return -1;
    }

    // Wlaczamy test glebokosci (Z-bufor), zeby blizsze obiekty zaslanialy dalsze
    glEnable(GL_DEPTH_TEST);

    // 3. Inicjalizacja biblioteki Dear ImGui
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::StyleColorsDark();
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 330");

    // 4. Wczytanie i kompilacja shaderow
    Shader shader;
    if (!shader.LoadFromFiles("shaders/vertex.glsl", "shaders/fragment.glsl"))
    {
        std::cerr << "Blad ladowania shaderow!\n";
        return -1;
    }

    // 5. Wczytanie tekstur z folderu models/
    Texture texSoil, texTower, texBoulder, texMushroom, texGolem, texSorcerer, texHound;
    texSoil.LoadFromFile("models/soil_1024.png");
    texTower.LoadFromFile("models/dark_wizard_tower/dark_wizard_tower.png");
    texBoulder.LoadFromFile("models/boulder/boulder.png");
    texMushroom.LoadFromFile("models/glow_mushroom_tall/glow_mushroom_tall.png");
    texGolem.LoadFromFile("models/golem/golem.png");
    texSorcerer.LoadFromFile("models/sorcerer/sorcerer.png");
    texHound.LoadFromFile("models/void_hound/void_hound.png");

    // 6. Wczytanie modeli .obj oraz reczne utworzenie podlogi (36x36) i malej sfery (r=0.14)
    Mesh meshFloor    = Mesh::CreateFloor(18.0f, 10.0f);
    sphereMesh        = Mesh::CreateSphere(0.14f);
    Mesh meshTower    = Mesh::LoadOBJ("models/dark_wizard_tower/dark_wizard_tower.obj");
    Mesh meshBoulder  = Mesh::LoadOBJ("models/boulder/boulder.obj");
    Mesh meshMushroom = Mesh::LoadOBJ("models/glow_mushroom_tall/glow_mushroom_tall.obj");
    Mesh meshGolem    = Mesh::LoadOBJ("models/golem/golem.obj");
    Mesh meshSorcerer = Mesh::LoadOBJ("models/sorcerer/sorcerer.obj");
    Mesh meshHound    = Mesh::LoadOBJ("models/void_hound/void_hound.obj");

    // 7. Przygotowanie materialow: wyrazny podzial na MATOWE vs BLYSZCZACE (Zadanie 1.3 i 1.4)
    //    Matowe maja Specular bliskie 0 i niski Shininess (brak odblasku).
    //    Blyszczace maja Specular = 1.0 i wysoki Shininess (wyrazny, blyszczacy punkt swiatla).
    MaterialParam matMatteFloor;
    matMatteFloor.Ambient   = glm::vec3(0.25f);
    matMatteFloor.Diffuse   = glm::vec3(0.85f);
    matMatteFloor.Specular  = glm::vec3(0.00f); // calkowicie matowa ziemia
    matMatteFloor.Shininess = 4.0f;

    MaterialParam matMatteStone;
    matMatteStone.Ambient   = glm::vec3(0.25f);
    matMatteStone.Diffuse   = glm::vec3(0.85f);
    matMatteStone.Specular  = glm::vec3(0.03f); // prawie zerowy odblysk dla kamienia/grzyba
    matMatteStone.Shininess = 4.0f;

    MaterialParam matShinyGolem;
    matShinyGolem.Ambient   = glm::vec3(0.20f);
    matShinyGolem.Diffuse   = glm::vec3(0.95f);
    matShinyGolem.Specular  = glm::vec3(1.00f); // mocny odblysk
    matShinyGolem.Shininess = 32.0f;            // srednio szeroki polysk

    MaterialParam matShinySorcerer;
    matShinySorcerer.Ambient   = glm::vec3(0.20f);
    matShinySorcerer.Diffuse   = glm::vec3(0.95f);
    matShinySorcerer.Specular  = glm::vec3(1.00f); // bardzo ostry, skupiony odblysk
    matShinySorcerer.Shininess = 96.0f;

    MaterialParam matShinyHound;
    matShinyHound.Ambient   = glm::vec3(0.20f);
    matShinyHound.Diffuse   = glm::vec3(0.90f);
    matShinyHound.Specular  = glm::vec3(1.00f);
    matShinyHound.Shininess = 64.0f;

    // 8. Rozmieszczenie obiektow na scenie z duzymi odstepami, zeby nic nie przenikalo (Zadanie 1)
    {
        SceneObject floorObj;
        floorObj.name     = "Podloga (Matowa)";
        floorObj.mesh     = &meshFloor;
        floorObj.texture  = &texSoil;
        floorObj.material = matMatteFloor;
        sceneObjects.push_back(floorObj);

        SceneObject towerObj;
        towerObj.name     = "Wieza (Matowa)";
        towerObj.mesh     = &meshTower;
        towerObj.texture  = &texTower;
        towerObj.material = matMatteStone;
        towerObj.position = glm::vec3(0.0f, 0.0f, -7.0f);
        towerObj.scale    = glm::vec3(0.35f);
        sceneObjects.push_back(towerObj);

        SceneObject boulderObj;
        boulderObj.name     = "Glaz (Matowy)";
        boulderObj.mesh     = &meshBoulder;
        boulderObj.texture  = &texBoulder;
        boulderObj.material = matMatteStone;
        boulderObj.position = glm::vec3(-6.2f, 0.0f, -3.5f);
        boulderObj.scale    = glm::vec3(1.8f);
        sceneObjects.push_back(boulderObj);

        SceneObject mushroomObj;
        mushroomObj.name          = "Grzyb (Matowy, obraca sie)";
        mushroomObj.mesh          = &meshMushroom;
        mushroomObj.texture       = &texMushroom;
        mushroomObj.material      = matMatteStone;
        mushroomObj.position      = glm::vec3(6.0f, 0.0f, -3.5f);
        mushroomObj.scale         = glm::vec3(2.0f);
        mushroomObj.animateRotate = true; // obraca sie w miejscu
        mushroomObj.rotateSpeed   = 30.0f;
        sceneObjects.push_back(mushroomObj);

        SceneObject golemObj;
        golemObj.name          = "Golem (Blyszczacy, obraca sie)";
        golemObj.mesh          = &meshGolem;
        golemObj.texture       = &texGolem;
        golemObj.material      = matShinyGolem;
        golemObj.position      = glm::vec3(-4.5f, 0.0f, -0.2f);
        golemObj.scale         = glm::vec3(1.0f);
        golemObj.animateRotate = true; // obraca sie w miejscu (latwo zobaczyc przesuwajacy sie blysk)
        golemObj.rotateSpeed   = 40.0f;
        sceneObjects.push_back(golemObj);

        SceneObject sorcererObj;
        sorcererObj.name          = "Czarownik (Blyszczacy, obraca sie)";
        sorcererObj.mesh          = &meshSorcerer;
        sorcererObj.texture       = &texSorcerer;
        sorcererObj.material      = matShinySorcerer;
        sorcererObj.position      = glm::vec3(4.5f, 0.0f, -0.2f);
        sorcererObj.scale         = glm::vec3(1.2f);
        sorcererObj.animateRotate = true;
        sorcererObj.rotateSpeed   = -35.0f;
        sceneObjects.push_back(sorcererObj);

        SceneObject houndObj;
        houndObj.name         = "Ogar (Blyszczacy, porusza sie i obraca)";
        houndObj.mesh         = &meshHound;
        houndObj.texture      = &texHound;
        houndObj.material     = matShinyHound;
        houndObj.basePosition = glm::vec3(0.0f, 0.0f, 2.8f); // Srodek orbity z bezpiecznym dystansem od Golema i Czarownika
        houndObj.position     = houndObj.basePosition;
        houndObj.scale        = glm::vec3(1.15f);
        houndObj.animateOrbit = true; // Porusza sie po okregu i obraca jednoczesnie
        houndObj.orbitRadius  = 1.8f;
        houndObj.orbitSpeed   = 0.9f;
        sceneObjects.push_back(houndObj);
    }

    InitLights();

    float lastFrame     = static_cast<float>(glfwGetTime());
    float lightAnimTime = 0.0f;

    // 9. Glowna petla programu - kreci sie ok. 60 razy na sekunde az do zamkniecia okna
    while (!glfwWindowShouldClose(window))
    {
        // Liczymy czas trwania ostatniej klatki (deltaTime), zeby ruch kamery i swiatla byl plynny
        float currentFrame = static_cast<float>(glfwGetTime());
        float deltaTime    = currentFrame - lastFrame;
        lastFrame          = currentFrame;

        // Zegar animacji swiatel idzie do przodu tylko wtedy, gdy animacja jest wlaczona
        if (animateLights)
            lightAnimTime += deltaTime;

        glfwPollEvents();                             // Odbieramy zdarzenia klawiatury i myszki
        camera.ProcessKeyboard(window, deltaTime);    // Przesuwamy kamere (WSAD / QE)

        UpdateScene(currentFrame, lightAnimTime);     // Przeliczamy nowe pozycje obiektow i swiatel
        DisplayScene(shader);                         // Rysujemy caly swiat 3D
        RenderUI();                                   // Rysujemy okienko ImGui na wierzchu

        glfwSwapBuffers(window);                      // Pokazujemy gotowa klatke na ekranie
    }

    // 10. Sprzatanie zasobow przed zamknieciem programu
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();

    glfwTerminate();
    return 0;
}
