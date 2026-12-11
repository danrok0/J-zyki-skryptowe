// ============================================================================
// Mesh.hpp
// Klasa reprezentujaca siatke 3D (ksztalt obiektu zbudowany z trojkatow).
// Odpowiada za:
//   - Przechowanie buforow VAO i VBO na karcie graficznej.
//   - Wczytanie modeli z plikow .obj (LoadOBJ).
//   - Reczne wygenerowanie podlogi (CreateFloor) oraz sfery do Zadania 3 (CreateSphere).
//   - Narysowanie obiektu jednym wywolaniem Draw().
// ============================================================================
#pragma once

#include "Common.hpp"
#include <cmath>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

// Kazdy pojedynczy wierzcholek trojkata sklada sie z 3 informacji:
// 1) Position (gdzie lezy w 3D), 2) UV (ktory piksel tekstury), 3) Normal (kierunek powierzchni).
struct Vertex
{
    glm::vec3 Position;
    glm::vec2 UV;
    glm::vec3 Normal;
};

class Mesh
{
public:
    GLuint  vao = 0;         // VAO (Vertex Array Object) - zapamietuje uklad atrybutow wierzcholka
    GLuint  vbo = 0;         // VBO (Vertex Buffer Object) - bufor z surowymi danymi wierzcholkow na GPU
    GLsizei vertexCount = 0; // Ile lacznie wierzcholkow ma ta siatka (liczba trojkatow * 3)

    Mesh() = default;
    ~Mesh() { Destroy(); }

    // Blokujemy kopiowanie, zeby dwa obiekty Mesh nie skasowaly tego samego VAO/VBO
    Mesh(const Mesh&) = delete;
    Mesh& operator=(const Mesh&) = delete;

    // Obsluga przenoszenia (std::move), dzieki czemu funkcje takie jak LoadOBJ moga zwracac Mesh
    Mesh(Mesh&& other) noexcept
        : vao(other.vao), vbo(other.vbo), vertexCount(other.vertexCount)
    {
        other.vao = 0;
        other.vbo = 0;
        other.vertexCount = 0;
    }

    Mesh& operator=(Mesh&& other) noexcept
    {
        if (this != &other)
        {
            Destroy();
            vao = other.vao;
            vbo = other.vbo;
            vertexCount = other.vertexCount;
            other.vao = 0;
            other.vbo = 0;
            other.vertexCount = 0;
        }
        return *this;
    }

    // Wysyla liste wierzcholkow z pamieci RAM na karte graficzna (do VAO i VBO)
    void Upload(const std::vector<Vertex>& vertices)
    {
        Destroy();
        vertexCount = static_cast<GLsizei>(vertices.size());

        glGenVertexArrays(1, &vao);
        glGenBuffers(1, &vbo);

        // Aktywujemy VAO - wszystkie ponizsze ustawienia zapisza sie w tym VAO
        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex), vertices.data(), GL_STATIC_DRAW);

        // Tlumaczymy karcie graficznej jak wyciagac pola ze struktury Vertex:
        // layout(location = 0) w vertex.glsl -> Position (3 floaty, zaczyna sie od poczatku Vertex)
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, Position));
        glEnableVertexAttribArray(0);

        // layout(location = 1) w vertex.glsl -> UV (2 floaty, przesuniecie = offsetof(Vertex, UV))
        glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, UV));
        glEnableVertexAttribArray(1);

        // layout(location = 2) w vertex.glsl -> Normal (3 floaty, przesuniecie = offsetof(Vertex, Normal))
        glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, Normal));
        glEnableVertexAttribArray(2);

        glBindVertexArray(0); // Odpinamy VAO na koniec konfiguracji
    }

    // Rysuje wszystkie trojkaty tej siatki na ekranie
    void Draw() const
    {
        if (vao == 0 || vertexCount == 0)
            return;
        glBindVertexArray(vao);
        glDrawArrays(GL_TRIANGLES, 0, vertexCount);
        glBindVertexArray(0);
    }

    // Zwalnia bufory VAO i VBO z pamieci GPU
    void Destroy()
    {
        if (vbo != 0)
        {
            glDeleteBuffers(1, &vbo);
            vbo = 0;
        }
        if (vao != 0)
        {
            glDeleteVertexArrays(1, &vao);
            vao = 0;
        }
        vertexCount = 0;
    }

    // ------------------------------------------------------------------------
    // Prosty parser plikow .obj (slajd 8 wspomina o loadOBJ wczytujacym tez normalne).
    // Plik .obj to zwykly plik tekstowy, w ktorym linie zaczynaja sie od:
    //   "v  x y z"          -> wspolrzedne punktu (pozycja)
    //   "vt u v"            -> wspolrzedne tekstury (UV)
    //   "vn nx ny nz"       -> wektor normalny
    //   "f  a/b/c d/e/f g/h/i" -> jeden trojkat zlozony z 3 wierzcholkow (indeksy od 1!)
    // ------------------------------------------------------------------------
    static Mesh LoadOBJ(const std::string& path)
    {
        std::vector<glm::vec3> positions;
        std::vector<glm::vec2> uvs;
        std::vector<glm::vec3> normals;
        std::vector<Vertex> vertices;

        std::ifstream file(path);
        if (!file.is_open())
        {
            std::cerr << "Nie mozna otworzyc pliku OBJ: " << path << "\n";
            return Mesh{};
        }

        std::string line;
        while (std::getline(file, line))
        {
            if (line.empty() || line[0] == '#') // Pomijamy puste linie i komentarze
                continue;

            std::istringstream ss(line);
            std::string prefix;
            ss >> prefix;

            if (prefix == "v")
            {
                glm::vec3 p;
                ss >> p.x >> p.y >> p.z;
                positions.push_back(p);
            }
            else if (prefix == "vt")
            {
                glm::vec2 uv;
                ss >> uv.x >> uv.y;
                uvs.push_back(uv);
            }
            else if (prefix == "vn")
            {
                glm::vec3 n;
                ss >> n.x >> n.y >> n.z;
                normals.push_back(n);
            }
            else if (prefix == "f")
            {
                // Kazda sciana trojkatna ma 3 grupy indeksow w formacie v/vt/vn
                for (int i = 0; i < 3; i++)
                {
                    std::string token;
                    ss >> token;
                    int vIdx = 0, vtIdx = 0, vnIdx = 0;
                    sscanf(token.c_str(), "%d/%d/%d", &vIdx, &vtIdx, &vnIdx);

                    // W plikach .obj numeracja zaczyna sie od 1, a w C++ od 0 -> stad "- 1"
                    Vertex vert{};
                    vert.Position = positions[vIdx - 1];
                    vert.UV       = uvs[vtIdx - 1];
                    vert.Normal   = normals[vnIdx - 1];
                    vertices.push_back(vert);
                }
            }
        }

        Mesh mesh;
        mesh.Upload(vertices);
        return mesh;
    }

    // ------------------------------------------------------------------------
    // Reczne utworzenie podlogi (wymaganie z polecenia uzytkownika).
    // Tworzymy duzy kwadrat na wysokosci y = 0 zbudowany z 2 trojkatow (6 wierzcholkow).
    // Wektor normalny wskazuje pionowo w gore (0, 1, 0).
    // uvRepeat mowi ile razy tekstura ziemi ma sie powtorzyc na calej podlodze.
    // ------------------------------------------------------------------------
    static Mesh CreateFloor(float halfSize, float uvRepeat)
    {
        glm::vec3 up(0.0f, 1.0f, 0.0f);
        std::vector<Vertex> vertices = {
            // Pierwszy trojkat kwadratu
            {{-halfSize, 0.0f, -halfSize}, {0.0f,     uvRepeat}, up},
            {{-halfSize, 0.0f,  halfSize}, {0.0f,     0.0f},     up},
            {{ halfSize, 0.0f,  halfSize}, {uvRepeat, 0.0f},     up},

            // Drugi trojkat kwadratu
            {{-halfSize, 0.0f, -halfSize}, {0.0f,     uvRepeat}, up},
            {{ halfSize, 0.0f,  halfSize}, {uvRepeat, 0.0f},     up},
            {{ halfSize, 0.0f, -halfSize}, {uvRepeat, uvRepeat}, up}
        };

        Mesh mesh;
        mesh.Upload(vertices);
        return mesh;
    }

    // ------------------------------------------------------------------------
    // Generator prostej sfery (kulki) uzywanej w Zadaniu 3 do pokazywania pozycji swiatel.
    // Dzieli kule na poziome pierscienie (stacks) i pionowe paski (slices) za pomoca sin/cos,
    // a kazdy czworokat na powierzchni dzieli na 2 trojkaty.
    // ------------------------------------------------------------------------
    static Mesh CreateSphere(float radius, int stacks = 12, int slices = 18)
    {
        std::vector<Vertex> vertices;
        const float PI = 3.14159265359f;

        // Funkcja pomocnicza liczaca jeden punkt na powierzchni sfery jednostkowej
        auto makePoint = [&](int i, int j) -> Vertex
        {
            float phi   = PI * float(i) / float(stacks);        // kat od bieguna gornego do dolnego (0..PI)
            float theta = 2.0f * PI * float(j) / float(slices); // kat dookola osi Y (0..2*PI)

            glm::vec3 normal(
                std::sin(phi) * std::cos(theta),
                std::cos(phi),
                std::sin(phi) * std::sin(theta)
            );
            Vertex v;
            v.Position = normal * radius; // skalujemy kierunek przez promien kulki
            v.UV       = glm::vec2(float(j) / slices, float(i) / stacks);
            v.Normal   = normal;
            return v;
        };

        for (int i = 0; i < stacks; i++)
        {
            for (int j = 0; j < slices; j++)
            {
                Vertex v00 = makePoint(i, j);
                Vertex v10 = makePoint(i + 1, j);
                Vertex v11 = makePoint(i + 1, j + 1);
                Vertex v01 = makePoint(i, j + 1);

                // Trojkat 1
                vertices.push_back(v00);
                vertices.push_back(v10);
                vertices.push_back(v11);

                // Trojkat 2
                vertices.push_back(v00);
                vertices.push_back(v11);
                vertices.push_back(v01);
            }
        }

        Mesh mesh;
        mesh.Upload(vertices);
        return mesh;
    }
};
