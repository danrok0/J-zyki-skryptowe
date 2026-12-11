#version 330 core

// ============================================================================
// VERTEX SHADER (Shader wierzcholkow)
// Uruchamia sie osobno dla KAZDEGO WIERZCHOLKA (rogu trojkata) w modelu 3D.
// Jego glowne zadania to:
//   1. Obliczyc gdzie wierzcholek znajduje sie w swiecie 3D i na ekranie.
//   2. Przekazac dalej do fragment shadera wspolrzedne tekstury (UV)
//      oraz obrocony wektor normalny, zeby mozna bylo policzyc oswietlenie.
// ============================================================================

// --- WEJSCIE Z PAMIECI KARTY GRAFICZNEJ (VAO/VBO z klasy Mesh) ---
// Kazdy wierzcholek ma 3 paczki danych przypisane w Mesh::Upload():
layout(location = 0) in vec4 inPosition; // Pozycja wierzcholka w lokalnym ukladzie modelu (x, y, z, w=1)
layout(location = 1) in vec2 inUV;       // Wspolrzedne na obrazku tekstury (od 0.0 do 1.0)
layout(location = 2) in vec3 inNormal;   // Wektor normalny = strzalka prostopadla do powierzchni (mowi w ktora strone patrzy scianka)

// --- ZMIENNE JEDNORODNE (UNIFORM) WYSYLANE Z KODU C++ ---
// "uniform" oznacza wartosc wspolna dla wszystkich wierzcholkow danego obiektu.
uniform mat4 matModel;   // Macierz modelu: przesuwa, obraca i skaluje obiekt na scenie
uniform mat4 matView;    // Macierz widoku: ustawia caly swiat wzgledem pozycji i obrotu kamery
uniform mat4 matProj;    // Macierz projekcji: nadaje perspektywe 3D (dalekie rzeczy sa mniejsze)
uniform mat3 matNormal;  // Macierz normalna: obraca wektory normalne tak samo jak model (liczona na CPU: mat3(transpose(inverse(matModel))))

// --- WYJSCIE DO FRAGMENT SHADERA ---
// Karta graficzna automatycznie wylicza wartosci posrednie (interpoluje)
// dla kazdego piksela wewnatrz trojkata. Dzieki temu mamy cieniowanie Phonga.
out vec3 fragPosition;   // Pozycja tego punktu w swiecie sceny (potrzebna do liczenia odleglosci od swiatla)
out vec2 fragUV;         // Wspolrzedna tekstury przekazana bez zmian
out vec3 fragNormal;     // Obrocony wektor normalny w swiecie sceny

void main()
{
    // 1. Przenosimy wierzcholek z lokalnych wspolrzednych modelu do swiata sceny (slajd 34).
    //    Przyklad: Golem stoi na (-4.5, 0, -0.2), wiec jego wierzcholki dostaja te wspolrzedne.
    fragPosition = vec3(matModel * inPosition);

    // 2. Wspolrzedne UV przekazujemy dalej bez zmian, zeby fragment shader wiedzial jaki piksel tekstury pobrac.
    fragUV = inUV;

    // 3. Gdy obiekt sie obraca, jego wektory normalne tez musza sie obrocic!
    //    Bez tego swiatlo oswietlaloby zawsze "stara" strone obiektu.
    //    normalize(...) skraca wektor tak, aby mial dlugosc dokladnie 1.0 (wymagane we wzorach na kat).
    fragNormal = normalize(matNormal * inNormal);

    // 4. Specjalna wbudowana zmienna OpenGL "gl_Position" mowi karcie graficznej,
    //    gdzie dokladnie na ekranie (w 2D + glebia) narysowac ten wierzcholek.
    //    Mnozenie idzie od prawej do lewej: model -> swiat -> kamera -> ekran.
    gl_Position = matProj * matView * matModel * inPosition;
}
