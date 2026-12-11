#version 330 core

// ============================================================================
// FRAGMENT SHADER (Shader fragmentow / pikseli)
// Uruchamia sie osobno dla KAZDEGO PIKSELA (fragmentu) na ekranie.
// Poniewaz wszystkie wzory na swiatlo liczymy tutaj (a nie w vertex shaderze),
// realizujemy tzw. CIENIOWANIE PHONGA - bardzo gladkie i dokladne swiatlo.
// ============================================================================

// --- DANE PRZYSZLY Z VERTEX SHADERA (wygladzone dla tego konkretnego piksela) ---
in vec3 fragPosition; // Gdzie ten piksel lezy w swiecie 3D
in vec2 fragUV;       // Ktory punkt tekstury mu odpowiada
in vec3 fragNormal;   // W ktora strone patrzy powierzchnia w tym pikselu

// --- STRUKTURA OPISUJACA ZRODLO SWIATLA (slajd 10, 11, 26) ---
struct LightParam
{
    vec3 Ambient;     // La: swiatlo otoczenia (delikatnie oswietla nawet w cieniu)
    vec3 Diffuse;     // Ld: glowny kolor swiatla rozproszonego (np. biale, rozowe, turkusowe)
    vec3 Specular;    // Ls: kolor blysku / refleksow na blyszczacych obiektach
    vec3 Attenuation; // Parametry tlumienia swiatla z odlegloscia: (stala x, liniowa y, kwadratowa z)
    vec3 Position;    // Pozycja w swiecie 3D (uzywana przez swiatlo punktowe - jak zarowka)
    vec3 Direction;   // Kierunek padania promieni (uzywany przez swiatlo kierunkowe - jak Slonce)
};

// --- STRUKTURA OPISUJACA MATERIAL OBIEKTU (slajd 13, 27) ---
// Okresla, jak dany obiekt reaguje na swiatlo (czy jest matowy, czy blyszczacy).
struct MaterialParam
{
    vec3 Ambient;     // Ma: jak mocno obiekt lapie swiatlo otoczenia
    vec3 Diffuse;     // Md: jak mocno odbija swiatlo rozproszone
    vec3 Specular;    // Ms: jak mocno robi blyski (0 = matowy, 1 = blyszczacy)
    float Shininess;  // MSh: skupienie blysku (od 1 do 128; im wieksze, tym mniejsza i ostrzejsza kropka odblysku)
};

// Maksymalna liczba swiatel punktowych obslugiwana przez tablice (slajd 37)
#define NUMBER_OF_POINT_LIGHTS 3

// --- ZMIENNE JEDNORODNE (UNIFORM) Z C++ ---
uniform sampler2D tex_diffuse; // Obrazek tekstury nalozony na obiekt
uniform vec3 cameraPos;        // Gdzie w swiecie 3D znajduje sie oko obserwatora / kamera

uniform MaterialParam myMaterial;                    // Material aktualnie rysowanego obiektu
uniform LightParam dirLight;                         // Parametry swiatla kierunkowego (Slonca)
uniform LightParam pointLight[NUMBER_OF_POINT_LIGHTS]; // Tablica 3 swiatel punktowych (zarowek)
uniform int activePointLights;                       // Ile swiatel punktowych jest teraz wlaczonych (0..3)

// Flagi sterujace trybem rysowania (z jednego potoku obslugujemy 3 rozne scenariusze - slajd 35)
uniform int renderMode;     // 0 = bez oswietlenia (sama tekstura), 1 = normalnie z oswietleniem, 2 = jednolity kolor (sfera swiatla)
uniform int lightType;      // 0 = swiatlo punktowe (zarowki), 1 = swiatlo kierunkowe (Slonce)
uniform int specularModel;  // 0 = model odbiciowy Phonga, 1 = model odbiciowy Blinna-Phonga
uniform vec3 solidColor;    // Kolor uzywany przy renderMode == 2 (kolor Diffuse malej sfery w Zadaniu 3)

// Wyjscie shadera: ostateczny kolor tego piksela (R, G, B, Alpha)
out vec4 outColor;

// ----------------------------------------------------------------------------
// FUNKCJA POMOCNICZA: oblicza wspolczynnik blysku "spec" (od 0.0 do 1.0)
//   L   - wektor od piksela do swiatla (znormalizowany)
//   n   - wektor normalny powierzchni (znormalizowany)
//   E   - wektor od piksela do kamery / oka (znormalizowany)
//   MSh - wykladnik polysku materialu (Shininess)
// ----------------------------------------------------------------------------
float calculateSpec(vec3 L, vec3 n, vec3 E, float MSh)
{
    if (specularModel == 0)
    {
        // MODEL PHONGA (slajd 21):
        // Odbijamy promien z kamery (-E) wzgledem normalnej n -> dostajemy kierunek odbicia R.
        // Jesli R pokrywa sie z kierunkiem do swiatla L (dot(R, L) blisko 1), mamy silny blysk.
        vec3 R = reflect(-E, n);
        return pow(max(dot(R, L), 0.0), MSh);
    }
    else
    {
        // MODEL BLINNA-PHONGA (slajd 22):
        // Liczymy wektor polowkowy H dokladnie w polowie miedzy kierunkiem do swiatla L a kamera E.
        // Jesli H pokrywa sie z normalna powierzchni n (dot(H, n) blisko 1), mamy blysk.
        vec3 H = normalize(L + E);
        return pow(max(dot(H, n), 0.0), MSh);
    }
}

// ----------------------------------------------------------------------------
// OBLICZENIE SWIATLA PUNKTOWEGO (slajd 17, 19, 20, 23)
// Zwraca wspolczynnik jasnosci "lightCoef" (vec3 RGB) dla jednego swiatla.
// ----------------------------------------------------------------------------
vec3 calculatePointLight(LightParam myLight, MaterialParam mat)
{
    // Wszystkie wektory musza miec dlugosc 1 (normalizacja), zeby iloczyn skalarny dawal cosinus kata!
    vec3 n = normalize(fragNormal);

    // Wektor LV od piksela (fragPosition) do zarowki (myLight.Position)
    vec3 LV = myLight.Position - fragPosition;
    float dist = length(LV);          // Odleglosc od zarowki do piksela |LV|
    vec3 L = normalize(LV);           // Kierunek do swiatla (slajd 23)
    vec3 E = normalize(cameraPos - fragPosition); // Kierunek do oka/kamery

    // Wspolczynnik tlumienia Latt (slajd 19): im dalej od zarowki, tym swiatlo slabsze
    float Latt = 1.0 / (myLight.Attenuation.x + myLight.Attenuation.y * dist + myLight.Attenuation.z * dist * dist);

    // Wspolczynnik swiatla rozproszonego diff (model Lamberta, slajd 20):
    // dot(L, n) = cos(kata) miedzy swiatlem a normalna. max(..., 0.0) ucina ujemne wartosci (tyl obiektu).
    float diff = max(dot(L, n), 0.0);

    // Wspolczynnik blysku spec (slajd 21 / 22)
    float spec = calculateSpec(L, n, E, mat.Shininess);

    // Glowny wzor z wykladu (slajd 17, 19):
    // lightCoef = (La * Ma) + Latt * (diff * Ld * Md + spec * Ls * Ms)
    vec3 lightCoef = (myLight.Ambient * mat.Ambient)
                   + Latt * (diff * myLight.Diffuse * mat.Diffuse + spec * myLight.Specular * mat.Specular);

    return lightCoef;
}

// ----------------------------------------------------------------------------
// OBLICZENIE SWIATLA KIERUNKOWEGO (slajd 19, 23, 37)
// Dziala jak Slonce: promienie sa rownolegle i nie slabna z odlegloscia.
// ----------------------------------------------------------------------------
vec3 calculateDirectionalLight(LightParam myLight, MaterialParam mat)
{
    vec3 n = normalize(fragNormal);
    vec3 L = normalize(-myLight.Direction); // Slajd 23: wektor L jest przeciwny do kierunku padania promieni D
    vec3 E = normalize(cameraPos - fragPosition);

    // Swiatlo kierunkowe nie zanika z odlegloscia, wiec Latt = 1.0 (slajd 19)
    float Latt = 1.0;

    float diff = max(dot(L, n), 0.0);
    float spec = calculateSpec(L, n, E, mat.Shininess);

    // Ten sam wzor na lightCoef z wykladu
    vec3 lightCoef = (myLight.Ambient * mat.Ambient)
                   + Latt * (diff * myLight.Diffuse * mat.Diffuse + spec * myLight.Specular * mat.Specular);

    return lightCoef;
}

void main()
{
    // SCENARIUSZ 2 (Zadanie 3): rysujemy mala sfere pokazujaca pozycje zrodla swiatla.
    // Nie liczymy na niej oswietlenia ani tekstury - ma swiecic swoim kolorem Diffuse.
    if (renderMode == 2)
    {
        outColor = vec4(solidColor, 1.0);
        return;
    }

    // Pobieramy oryginalny kolor piksela z obrazka tekstury w punkcie fragUV (slajd 18)
    vec3 fragColor = texture(tex_diffuse, fragUV).rgb;

    // SCENARIUSZ 0 (Zadanie 1.5): rendering BEZ oswietlenia.
    // Zwracamy sama teksture w 100% jasnosci (jak na slajdzie 4).
    if (renderMode == 0)
    {
        outColor = vec4(fragColor, 1.0);
        return;
    }

    // SCENARIUSZ 1: normalny rendering Z oswietleniem (slajd 18 i 37).
    // Zaczynamy od zera i dodajemy swiatlo z wybranych zrodel.
    vec3 lightCoef = vec3(0.0);

    if (lightType == 1)
    {
        // Zadanie 4: wlaczone jest swiatlo kierunkowe (Slonce)
        lightCoef += calculateDirectionalLight(dirLight, myMaterial);
    }
    else
    {
        // Zadanie 5: sumujemy wklad od tylu swiatel punktowych, ile ustawil uzytkownik (0..3)
        for (int i = 0; i < activePointLights && i < NUMBER_OF_POINT_LIGHTS; i++)
        {
            lightCoef += calculatePointLight(pointLight[i], myMaterial);
        }
    }

    // Ostateczny wzor ze slajdu 18: mnozymy jasnosc swiatla przez kolor tekstury!
    outColor = vec4(lightCoef * fragColor, 1.0);
}
