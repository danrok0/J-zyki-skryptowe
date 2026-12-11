# Szczegółowe wyjaśnienie teorii, zadań oraz całego kodu

Ten dokument tłumaczy krok po kroku **jak działa oświetlenie w OpenGL**, **jak zrealizowano każde z zadań (Zadanie 1–6)** oraz **co robi każda klasa, funkcja i zmienna w kodzie** (zgodnie z **Wykładem 6 i 7**).

---

## Część 1: Teoria oświetlenia z wykładu — prostym językiem

### 1. Po co nam wektor normalny ($\vec{n}$)?
Wyobraź sobie, że latarka świeci na kartkę papieru:
- jeśli kartka jest skierowana **prosto na latarkę**, jest bardzo jasna,
- jeśli ją **przechylisz**, światła pada mniej,
- jeśli obrócisz ją **tyłem**, światło nie pada na nią wcale.

Skąd karta graficzna ma wiedzieć, w którą stronę „patrzy” dany kawałek modelu 3D?
Właśnie od tego jest **wektor normalny** $\vec{n}$ (`inNormal` / `fragNormal`) — strzałka prostopadła do powierzchni w danym punkcie o długości `1` (wektor znormalizowany).

### 2. Dlaczego potrzebujemy `matModel` i `matNormal` (obiekty ruchome i obracane)?
Wierzchołki modelu w pliku `.obj` są zapisane w **lokalnym układzie modelu** (np. Golem stoi w punkcie `(0,0,0)` i patrzy przed siebie).
Gdy ustawiamy go na scenie, przesuwamy lub obracamy go macierzą `matModel`:
- Pozycję wierzchołka na scenie liczymy w vertex shaderze:
  ```glsl
  fragPosition = vec3(matModel * inPosition);
  ```
- A co z wektorem normalnym $\vec{n}$? Jeśli obiekt się obraca (albo nierównomiernie skaluje), jego normalne też muszą się obrócić! Gdybyśmy tego nie zrobili, światło oświetlałoby zawsze „starą” stronę obiektu, mimo że model już się obrócił.
  Dlatego mnożymy wektor normalny przez **macierz normalną** (`matNormal`):
  $$\text{matNormal} = (\text{mat3})(\text{transpose}(\text{inverse}(\text{matModel})))$$
  W naszym projekcie (zgodnie ze wskazówką ze slajdu 34 wykładu) liczymy ją **raz na obiekt po stronie CPU** w `SceneObject::Draw()`, a następnie wysyłamy do shadera jako `uniform mat3 matNormal`, dzięki czemu karta graficzna nie musi liczyć kosztownej odwrotności macierzy dla każdego wierzchołka.

### 3. Cieniowanie Gourauda vs Cieniowanie Phonga (slajd 24)
- **Cieniowanie Gourauda**: jasność `lightCoef` liczona jest tylko w **vertex shaderze** (dla wierzchołków), a potem wygładzana między wierzchołkami. Przy dużych trójkątach (np. podłoga) wygląda to słabo i kanciasto, a błyski (specular) mogą znikać.
- **Cieniowanie Phonga** *(użyte w Zadaniu 1)*: vertex shader tylko przekazuje dalej pozycję `fragPosition`, `fragUV` i wektor normalny `fragNormal`, a wszystkie wzory na `lightCoef` są liczone **w fragment shaderze — osobno dla każdego piksela (fragmentu)**. Dzięki temu nawet duża płaska podłoga ma idealnie gładkie plamy światła.

### 4. Cztery składniki modelu oświetlenia z wykładu (slajd 10, 13, 17, 19)
Każde światło (`LightParam`) i każdy materiał obiektu (`MaterialParam`) ma trzy składowe kolorystyczne RGB:
1. **Ambient ($L_a, M_a$)** — *światło otoczenia*: udaje światło odbite wielokrotnie w pomieszczeniu. Dzięki niemu miejsca w cieniu nie są idealnie czarne.
2. **Diffuse ($L_d, M_d$)** — *światło rozproszone* (model Lamberta): im bardziej powierzchnia jest skierowana w stronę światła, tym jest jaśniejsza.
   $$\vec{L} \text{ — wektor od punktu do źródła światła (znormalizowany)}$$
   $$\text{diff} = \max(\vec{L} \cdot \vec{n},\; 0.0)$$
   *(Iloczyn skalarny `dot(L, n)` daje $\cos\alpha$ kąta między wektorem światła a normalną. `max(..., 0.0)` sprawia, że światło z tyłu nie daje ujemnej jasności).*
3. **Specular ($L_s, M_s, M_{Sh}$)** — *światło odbiciowe (połysk / blik)*: jasna plamka odbicia zależna od tego, gdzie stoi kamera ($\vec{E}$). Im większy wykładnik `Shininess` ($M_{Sh}$, od `1` do `128`), tym mniejszy i ostrzejszy punktowy błysk.
4. **Attenuation ($L_{att}$)** — *tłumienie światła z odległością*: obiekty dalej od żarówki są ciemniejsze.
   $$L_{att} = \frac{1}{\text{Att.x} + \text{Att.y} \cdot d + \text{Att.z} \cdot d^2}$$
   gdzie $d = |\vec{LV}|$ to odległość od źródła światła do punktu na obiekcie.
   - `Att.x` — składowa stała (zwykle `1.0`, żeby nie dzielić przez `0`),
   - `Att.y` — tłumienie liniowe,
   - `Att.z` — tłumienie kwadratowe (realistyczne słabnięcie światła).

Wszystkie składniki łączą się we **współczynnik jasności `lightCoef`** (wzór (1)/(2) ze slajdu 17 i 19):
$$\text{lightCoef} = (L_a \cdot M_a) + L_{att} \cdot \left(\text{diff} \cdot L_d \cdot M_d + \text{spec} \cdot L_s \cdot M_s\right)$$

A ostateczny kolor piksela (slajd 18):
$$\text{outColor} = \text{vec4}(\text{lightCoef} \cdot \text{fragColor},\; 1.0)$$
gdzie `fragColor` to kolor pobrany z tekstury obiektu!

### 5. Model Phonga vs Model Blinna-Phonga (slajdy 21–22)
Różnią się **tylko sposobem liczenia połysku (`spec`)**:
- **Model Phonga**:
  Liczymy wektor odbicia promienia patrzenia $\vec{E} = \text{normalize}(\text{cameraPos} - \text{fragPosition})$ względem normalnej:
  $$\vec{R} = \text{reflect}(-\vec{E}, \vec{n}), \qquad \text{spec} = \left(\max(\vec{R} \cdot \vec{L},\; 0.0)\right)^{M_{Sh}}$$
- **Model Blinna-Phonga**:
  Zamiast odbicia liczymy **wektor połówkowy** $\vec{H}$ leżący dokładnie w połowie między kierunkiem do światła $\vec{L}$ a kierunkiem do kamery $\vec{E}$:
  $$\vec{H} = \text{normalize}(\vec{L} + \vec{E}), \qquad \text{spec} = \left(\max(\vec{H} \cdot \vec{n},\; 0.0)\right)^{M_{Sh}}$$
  Blinn-Phong jest szybszy obliczeniowo i nie ma problemu z obcięciem odbicia przy bardzo ostrych kątach patrzenia (daje nieco szerszy, łagodniejszy błysk przy tej samej wartości `Shininess`).

### 6. Światło punktowe vs Światło kierunkowe (slajdy 19, 23, 37)
- **Światło punktowe** (jak żarówka / pochodnia):
  - Ma pozycję `Position` w przestrzeni sceny.
  - Wektor $\vec{L}$ jest inny dla każdego fragmentu: $\vec{L} = \text{normalize}(\text{Position} - \text{fragPosition})$.
  - Działa tłumienie $L_{att}$ zależne od odległości `d`.
- **Światło kierunkowe** (jak Słońce):
  - Jest tak daleko, że wszystkie promienie są równoległe — ma tylko kierunek `Direction` ($\vec{D}$).
  - Wektor $\vec{L}$ jest stały: $\vec{L} = \text{normalize}(-\vec{D})$.
  - Nie słabnie z odległością, więc $L_{att} = 1.0$.

### 7. Skąd znamy pozycję kamery `cameraPos` (slajd 28)?
W macierzy widoku `matView` zaszyte jest przesunięcie i obrót świata względem kamery. Jej odwrotność `glm::inverse(matView)` przenosi nas z układu kamery z powrotem do układu sceny, a 4. kolumna (`[3]`) to dokładnie współrzędne kamery w świecie:
```cpp
glm::vec3 cameraPos = glm::vec3(glm::inverse(matView)[3]);
```

### 8. Makro `CHECK_GL_ERRORS()` (slajd 3)
OpenGL nie rzuca wyjątków w C++ — błędy zapisuje w wewnętrznym buforze. Makro `CHECK_GL_ERRORS()` w pętli wywołuje `glGetError()` i jeśli pojawił się jakiś błąd (np. zły typ uniforma), wypisuje jego kod oraz numer linii w konsoli. Wywołujemy je na początku i na końcu `DisplayScene()`.

---

## Część 2: Szczegółowe omówienie wszystkich zadań (Zadania 1–6)

### Zadanie 1 (podstawowe)
1. **Scena z teksturowanymi obiektami i własną podłogą**:
   - Wczytujemy wszystkie 6 modeli `.obj` i ich tekstury `.png` z folderu `models/` (`dark_wizard_tower`, `boulder`, `glow_mushroom_tall`, `golem`, `sorcerer`, `void_hound`).
   - Podłogę tworzy funkcja `Mesh::CreateFloor(15.0f, 8.0f)` jako prostokąt z dwóch trójkątów na wysokości `y = 0` z normalną skierowaną w górę `(0, 1, 0)` i powtarzającą się 8×8 razy teksturą `models/soil_1024.png`.
2. **Obiekty obracające się i przesuwające**:
   - `Grzyb`, `Golem` i `Czarownik` obracają się wokół osi Y (`animateRotate = true`).
   - `Ogar` (`void_hound`) porusza się po okręgu i jednocześnie obraca (`animateOrbit = true`).
   - Dzięki temu, że w `SceneObject::Draw()` przeliczamy `matModel` oraz `matNormal`, oświetlenie i odblaski na tych obiektach cały czas zachowują się poprawnie.
3. **Oświetlenie punktowe w cieniowaniu Phonga (punkt 1)**:
   - Cała funkcja `calculatePointLight(...)` wykonuje się w `shaders/fragment.glsl` dla każdego fragmentu.
4. **Dwa modele światła odbiciowego: Phong i Blinn-Phong (punkt 2)**:
   - W `shaders/fragment.glsl` funkcja `calculateSpec(...)` sprawdza `uniform int specularModel`:
     - `0` → model Phonga (`reflect(-E, n)`),
     - `1` → model Blinna-Phonga (`normalize(L + E)`).
   - Przełączamy w ImGui lub klawiszem `B` (albo `M`).
5. **Każdy obiekt ma swój materiał + obiekty matowe i błyszczące (punkty 3 i 4)**:
   - Każdy `SceneObject` posiada własną strukturę `MaterialParam material`.
   - **Matowe obiekty** (`Podloga`, `Wieza`, `Glaz`, `Grzyb`): `Specular` ustawiony na `(0, 0, 0)` lub `(0.03, 0.03, 0.03)`, `Shininess = 4.0`. Nie mają połyskliwych plamek.
   - **Błyszczące obiekty** (`Golem`, `Czarownik`, `Ogar`): `Specular = (1.0, 1.0, 1.0)` i wysoki `Shininess` (`32.0`, `96.0`, `64.0`), dzięki czemu na ich powierzchni wyraźnie widać przesuwające się refleksy świetlne.
6. **Rendering z oświetleniem i bez oświetlenia (punkt 5)**:
   - Zmienna `lightingEnabled` (klawisz `L` lub checkbox w ImGui) wysyła `renderMode = 1` (z oświetleniem) albo `renderMode = 0` (czysty kolor tekstury `fragColor` bez mnożenia przez `lightCoef`).
7. **Kod obiektowy**:
   - Podzielony na czytelne klasy w folderze `src/`: `Shader`, `Texture`, `Mesh`, `Camera`, `SceneObject`.

### Zadanie 2 — Animowane światło z włącznikiem
- W funkcji `UpdateScene(totalTime, lightAnimTime)` aktualizujemy pozycje wszystkich 3 świateł punktowych (krążą nad sceną po krzywych trygonometrycznych `sin`/`cos`) oraz kierunek światła kierunkowego `dirLight.Direction`.
- Zegar `lightAnimTime` rośnie tylko wtedy, gdy `animateLights == true`. Po wyłączeniu animacji (checkbox w ImGui lub klawisz `P`) światła zatrzymują się dokładnie w swoim aktualnym miejscu, a po ponownym włączeniu płynnie kontynuują ruch bez przeskoku.

### Zadanie 3 — Sfery w pozycji źródeł światła w kolorze `Diffuse`
- Generujemy prostą siatkę sfery funkcją `Mesh::CreateSphere(0.14f)`.
- W `DisplayScene()`, jeśli aktywne jest światło punktowe i `showLightSpheres == true`:
  1. Przełączamy ten sam potok na trzeci scenariusz: `shader.SetInt("renderMode", 2)` (zgodnie z propozycją z zadania oraz slajdem 35 wykładu).
  2. Dla każdego aktywnego światła `i` od `0` do `activePointLights - 1` ustawiamy `matModel` przesuniętą do `pointLights[i].Position` oraz `solidColor = pointLights[i].Diffuse`.
  3. W fragment shaderze dla `renderMode == 2` od razu zwracamy `outColor = vec4(solidColor, 1.0);` — dzięki temu sfera świeci dokładnie kolorem `Diffuse` danego światła i nie jest przyciemniana przez oświetlenie.

### Zadanie 4 — Światło kierunkowe i przełączanie punktowe/kierunkowe
- W `shaders/fragment.glsl` mamy funkcję `calculateDirectionalLight(dirLight, myMaterial)`, która liczy $\vec{L} = \text{normalize}(-\text{myLight.Direction})$ oraz $L_{att} = 1.0$.
- Zmienna `lightType` (`0 = punktowe`, `1 = kierunkowe`) przełączana jest w ImGui lub klawiszem `T`.

### Zadanie 5 — Wiele źródeł światła i przełączanie liczby aktywnych źródeł
- W aplikacji mamy tablicę `LightParam pointLights[3]` (złote, różowe, turkusowe światło o różnych parametrach `Ambient`, `Diffuse`, `Specular`, `Attenuation`, `Position`).
- W `DisplayScene()` przesyłamy je do shadera pętlą jako `pointLight[0]`, `pointLight[1]`, `pointLight[2]` oraz liczbę `activePointLights` (od `0` do `3`).
- W `shaders/fragment.glsl` pętla `for (int i = 0; i < activePointLights && i < NUMBER_OF_POINT_LIGHTS; i++)` sumuje wkład tylko aktywnych źródeł światła do `lightCoef`.
- Liczbę aktywnych świateł zmieniamy suwakiem w ImGui lub klawiszami `0`, `1`, `2`, `3`.

### Zadanie 6 — Interfejs ImGui
- W funkcji `RenderUI()` używamy biblioteki **Dear ImGui** (`imgui_impl_glfw` + `imgui_impl_opengl3`).
- W jednym oknie mamy:
  - włącznik oświetlenia,
  - wybór modelu odbiciowego (Phong / Blinn-Phong),
  - wybór typu światła (Punktowe / Kierunkowe),
  - włącznik animacji światła,
  - wybór liczby aktywnych świateł punktowych (`0–3`) i widoczności sfer,
  - edycję wszystkich parametrów wybranego światła (`Position` / `Direction`, `Ambient`, `Diffuse`, `Specular`, `Attenuation`),
  - edycję materiałów dowolnego obiektu (`Ambient`, `Diffuse`, `Specular`, `Shininess`), żeby od razu zobaczyć różnicę między matowym a błyszczącym materiałem!

---

## Część 3: Przewodnik po plikach i kodzie

| Plik | Rola w projekcie |
|---|---|
| `shaders/vertex.glsl` | Odbiera z VAO `inPosition`, `inUV`, `inNormal`. Przelicza pozycję w świecie `fragPosition = vec3(matModel * inPosition)` i normalną `fragNormal = normalize(matNormal * inNormal)`. |
| `shaders/fragment.glsl` | Definiuje `LightParam`, `MaterialParam`, `calculateSpec`, `calculatePointLight`, `calculateDirectionalLight`. W `main()` obsługuje 3 tryby `renderMode` (`0`: bez światła, `1`: z oświetleniem, `2`: sfera światła). |
| `src/Common.hpp` | Dołącza nagłówki OpenGL/GLM, definiuje makro `CHECK_GL_ERRORS()` oraz struktury C++ `MaterialParam` i `LightParam`. |
| `src/Shader.hpp` | Klasa `Shader`: wczytuje i kompiluje pliki `.glsl`, dostarcza metody `Use()`, `SetInt()`, `SetVec3()`, `SetMat3()`, `SetMat4()`, `SetMaterial()`, `SetLight()`. |
| `src/Texture.hpp` | Klasa `Texture`: ładuje obrazek `.png` przez `stb_image.h` (z odwróceniem w pionie `stbi_set_flip_vertically_on_load(true)`), tworzy teksturę OpenGL z mipmapami i powtarzaniem `GL_REPEAT`. |
| `src/Mesh.hpp` | Klasa `Mesh`: przechowuje `VAO`/`VBO`. Ma 3 metody statyczne: `LoadOBJ()` (prosty parser `.obj`), `CreateFloor()` (podłoga), `CreateSphere()` (sfera do Zadania 3) oraz metodę `Draw()`. |
| `src/Camera.hpp` | Klasa `Camera`: pozycja i kąty `yaw`/`pitch`, obsługa `WSAD`/`Q`/`E` i przeciągania myszką, wyliczanie macierzy widoku `GetViewMatrix()`. |
| `src/SceneObject.hpp` | Klasa `SceneObject`: przechowuje wskaźniki na `Mesh` i `Texture`, `MaterialParam`, transformację (`position`, `rotationDeg`, `scale`), logikę animacji (`Update`) oraz `Draw()`, gdzie liczy `matModel` i `matNormal`. |
| `app.cpp` | Główny plik: inicjalizuje okno GLFW, GLAD i ImGui, ładuje zasoby, tworzy obiekty i światła, zawiera `DisplayScene()` i `RenderUI()` oraz pętlę główną. |

---

## Część 4: Szybkie odpowiedzi na pytania przy oddawaniu zadania

1. **„Dlaczego w `SceneObject::Draw()` liczysz `matNormal` jako `transpose(inverse(matModel))`?”**
   Bo wektor normalny opisuje orientację powierzchni — samo pomnożenie przez `matModel` zepsułoby kąt prostopadłości przy nierównomiernym skalowaniu, a dodatkowo w ten sposób usuwamy translację (z `mat4` bierzemy `mat3`). Liczymy to na CPU raz na obiekt (zgodnie ze slajdem 34), żeby oszczędzić pracę GPU.
2. **„Czym różni się cieniowanie Phonga od modelu odbiciowego Phonga?”**
   *Cieniowanie Phonga* mówi **gdzie** liczymy oświetlenie (w fragment shaderze, czyli per-piksel, w odróżnieniu od Gourauda w vertex shaderze). *Model Phonga* mówi **jak** liczymy składową odbiciową `spec` (przez wektor odbicia `reflect(-E, n)`, w odróżnieniu od modelu Blinna-Phonga używającego wektora połówkowego `H = normalize(L + E)`).
3. **„Jak sprawiłeś, że widać różnicę między obiektem matowym a błyszczącym?”**
   Obiekty matowe mają `Specular` bliski `(0, 0, 0)` i niski `Shininess`, więc składnik `spec * Ls * Ms` znika. Obiekty błyszczące mają `Specular = (1, 1, 1)` oraz duży `Shininess` (`32–96`), co daje wyraźne, skupione refleksy światła.
4. **„Jak narysowałeś sfery dla świateł (Zadanie 3), żeby same nie były zaciemnione?”**
   Użyłem jednej flagi `renderMode = 2` w tym samym programie shaderowym (zgodnie ze slajdem 35), która pomija obliczanie oświetlenia i teksturę, a od razu zwraca kolor `solidColor` ustawiony na `pointLights[i].Diffuse`.
5. **„Jak wyliczasz pozycję kamery w świecie?”**
   Z macierzy widoku `matView` wzorem z wykładu (slajd 28): `glm::vec3(glm::inverse(matView)[3])`.
