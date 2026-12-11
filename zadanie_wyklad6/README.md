# Programowanie grafiki 3D w OpenGL — Oświetlenie (Zadania 1–6)

Projekt realizuje wszystkie zadania z laboratorium dotyczącego oświetlenia w OpenGL (C++17, GLFW, GLAD, GLM, stb_image, Dear ImGui) w oparciu o wzory i nazewnictwo z **Wykładu 6 i 7**.

## Zrealizowane zadania

- **Zadanie 1 (podstawowe)**:
  - Scena 3D z teksturami (`models/`) i własnoręcznie wygenerowaną podłogą (`models/soil_1024.png`).
  - Obiekty statyczne oraz ruchome/obracające się (Golem, Czarownik, Grzyb, Ogar), z poprawną transformacją wektorów normalnych przez macierz `matNormal`.
  - Oświetlenie punktowe w **cieniowaniu Phonga** (obliczanie `lightCoef` dla każdego fragmentu).
  - Dwa modele światła odbiciowego: **Phong** oraz **Blinn-Phong** z możliwością przełączania w ImGui oraz klawiszem `B`.
  - Osobny materiał (`MaterialParam`) dla każdego obiektu — wyraźne rozróżnienie obiektów **matowych** (Podłoga, Wieża, Głaz, Grzyb) i **błyszczących** (Golem, Czarownik, Ogar).
  - Przełączanie renderingu **z oświetleniem** oraz **bez oświetlenia** (ImGui / klawisz `L`).
- **Zadanie 2**:
  - Animacja pozycji źródeł światła punktowego oraz kierunku światła kierunkowego z opcją włączenia/wyłączenia (ImGui / klawisz `P`).
- **Zadanie 3**:
  - Małe sfery w położeniu aktywnych źródeł światła punktowego w kolorze ich składowej `Diffuse` (bez oświetlenia, flaga `renderMode = 2` w shaderze).
- **Zadanie 4**:
  - Światło kierunkowe (`calculateDirectionalLight`) oraz przełączanie pomiędzy oświetleniem **punktowym** a **kierunkowym** (ImGui / klawisz `T`).
- **Zadanie 5**:
  - Wiele źródeł światła punktowego (3 źródła o różnych parametrach `Ambient`, `Diffuse`, `Specular`, `Attenuation`, `Position`) przekazywanych przez zmienne jednorodne (`pointLight[i]`), z przełączaniem liczby aktywnych świateł (`0–3`) w trakcie działania programu.
- **Zadanie 6**:
  - Panel **Dear ImGui** umożliwiający włączanie/wyłączanie wszystkich opcji oraz edycję parametrów świateł i materiałów na żywo.

## Klawiszologia (Sterowanie)

| Klawisz / Mysz | Działanie |
|---|---|
| `W`, `S`, `A`, `D` / Strzałki | Poruszanie kamerą (przód, tył, lewo, prawo) |
| `Q` / `E` | Ruch kamery w dół / w górę |
| Przeciągnięcie myszką (poza oknem ImGui) | Obracanie kamery |
| `L` | Włącz / wyłącz oświetlenie |
| `B` lub `M` | Przełącz model odbiciowy: **Phong** / **Blinn-Phong** |
| `T` | Przełącz typ oświetlenia: **Punktowe** / **Kierunkowe** |
| `P` | Włącz / wyłącz animację światła |
| `0`, `1`, `2`, `3` | Liczba aktywnych świateł punktowych (`0–3`) |
| `ESC` | Zamknięcie aplikacji |

## Struktura projektu

- `app.cpp` — inicjalizacja OpenGL/ImGui, konfiguracja sceny, `DisplayScene()`, `RenderUI()`, pętla główna
- `src/Common.hpp` — `CHECK_GL_ERRORS()`, struktury `MaterialParam` i `LightParam`
- `src/Shader.hpp` — ładowanie, kompilacja i obsługa shaderów oraz uniformów
- `src/Texture.hpp` — ładowanie tekstur przez `stb_image.h`
- `src/Mesh.hpp` — siatki 3D: loader `.obj`, generator podłogi i sfery
- `src/Camera.hpp` — kamera swobodna i macierz widoku `matView`
- `src/SceneObject.hpp` — obiekt sceny łączący siatkę, teksturę, materiał i macierz modelu/normalną
- `shaders/vertex.glsl`, `shaders/fragment.glsl` — potok graficzny z wzorami z wykładu
- `WYJASNIENIE.md` — szczegółowe wyjaśnienie teorii, wzorów i całego kodu
