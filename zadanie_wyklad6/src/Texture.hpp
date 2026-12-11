// ============================================================================
// Texture.hpp
// Klasa odpowiedzialna za wczytanie obrazka (.png) z dysku i wyslanie go
// na karte graficzna jako teksture 2D OpenGL.
// Korzysta z biblioteki stb_image.h (jeden plik naglowkowy do dekodowania PNG/JPG).
// ============================================================================
#pragma once

#include "Common.hpp"
#include <stb_image.h>
#include <iostream>
#include <string>

class Texture
{
public:
    GLuint id = 0; // Numer (uchwyt) tekstury w pamieci karty graficznej

    Texture() = default;
    ~Texture() { Destroy(); }

    // Blokujemy kopiowanie, zeby dwie zmienne nie skasowaly tej samej tekstury
    Texture(const Texture&) = delete;
    Texture& operator=(const Texture&) = delete;

    // Pozwalamy za to na przenoszenie (std::move), przydatne przy zwracaniu obiektu lub vectorach
    Texture(Texture&& other) noexcept : id(other.id) { other.id = 0; }
    Texture& operator=(Texture&& other) noexcept
    {
        if (this != &other)
        {
            Destroy();
            id = other.id;
            other.id = 0;
        }
        return *this;
    }

    // Wczytuje obrazek z pliku i tworzy z niego teksture OpenGL
    bool LoadFromFile(const std::string& path)
    {
        // W plikach PNG gora obrazka jest na poczatku pliku, a OpenGL liczy wspolrzedna V od dolu.
        // Dlatego przed wczytaniem odwracamy obrazek w pionie, zeby tekstura nie byla "do gory nogami".
        stbi_set_flip_vertically_on_load(true);

        int width = 0, height = 0, channels = 0;
        unsigned char* data = stbi_load(path.c_str(), &width, &height, &channels, 0);
        if (!data)
        {
            std::cerr << "Nie mozna wczytac tekstury: " << path << "\n";
            return false;
        }

        // Sprawdzamy czy obrazek ma 4 kanaly (RGBA - z przezroczystoscia) czy 3 (RGB)
        GLenum format = (channels == 4) ? GL_RGBA : GL_RGB;

        // Rezerwujemy numer tekstury i ustawiamy ja jako aktywna do konfiguracji
        glGenTextures(1, &id);
        glBindTexture(GL_TEXTURE_2D, id);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1); // Bezpieczne wyrównanie bajtow dla dowolnej szerokosci obrazka

        // Wysylamy piksele obrazka z pamieci RAM na karte graficzna (GPU)
        glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);
        // Generujemy tzw. mipmapy (pomniejszone wersje tekstury, zeby z daleka nie migotala)
        glGenerateMipmap(GL_TEXTURE_2D);

        // GL_REPEAT sprawia, ze gdy wspolrzedne UV przekrocza 1.0 (np. na podlodze 0..10),
        // tekstura powtarza sie kafelkowo jak kafelki na podlodze!
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

        // Wygladzanie (filtrowanie) pikseli przy oddalaniu i przyblizaniu kamery
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

        // Zwalniamy juz niepotrzebne dane z pamieci RAM (tekstura siedzi juz na karcie graficznej)
        stbi_image_free(data);
        return true;
    }

    // Podpina te teksture pod wskazany slot (domyslnie slot 0 = "tex_diffuse" w shaderze)
    void Bind(GLuint unit = 0) const
    {
        glActiveTexture(GL_TEXTURE0 + unit);
        glBindTexture(GL_TEXTURE_2D, id);
    }

    // Usuwa teksture z karty graficznej
    void Destroy()
    {
        if (id != 0)
        {
            glDeleteTextures(1, &id);
            id = 0;
        }
    }
};
