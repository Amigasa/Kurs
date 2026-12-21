#pragma once
#include <SFML/Graphics.hpp>
#include <vector>
#include <cstdint>
#include "Constants.h"
#include "Level.h"

// Что нужно знать рендеру о камере
struct Camera {
    float x = 0, y = 0;
    float angle = 0;
    float pitch = 0; // наклон взгляда (доли высоты экрана), >0 = вверх
    float bob = 0; // покачивание камеры при ходьбе (в пикселях буфера среднего качества)
};

// Billboard-спрайт в мире (монстр, предмет, лампа)
struct SpriteDraw {
    float x = 0, y = 0;
    float zBottom = 0, zTop = 0.5f; // высота над полом: пол = 0, потолок = 1
    float width = 0.5f; // ширина в мировых единицах
    const sf::Image* image = nullptr;
    float tintR = 1, tintG = 1, tintB = 1;
    bool fullbright = false; // не затемнять освещением
    bool additive = false; // складывать с фоном (свечение)
};

// Уровни качества графики
enum Quality { QUALITY_LOW = 0, QUALITY_MEDIUM = 1, QUALITY_HIGH = 2 };

// Программный рендер: стены с текстурами, пол/потолок, освещение, спрайты.
// Рисует в массив RGBA, который потом заливается в sf::Texture.
class Renderer {
public:
    Renderer();

    // Меняет разрешение кадра, дальность прорисовки и точность освещения пола.
    // После вызова нужно пересоздать текстуру кадра под Width() x Height().
    void SetQuality(int quality);
    int Width() const { return renderW; }
    int Height() const { return renderH; }

    // lantern - яркость "фонаря" игрока (1 = обычно, >1 = вспышка выстрела)
    void Render(const Camera& cam, const Level& level, std::vector<SpriteDraw>& sprites,
        float time, float lantern);

    const std::uint8_t* Pixels() const { return frame.data(); }

private:
    struct Tex { const std::uint8_t* px; int w, h; };
    static Tex MakeTex(const sf::Image& img);

    int renderW = 512, renderH = 288;
    float viewDist = 24.f;
    int lightStride = 1; // как часто (в пикселях) брать освещение на полу: 1 = каждый пиксель

    std::vector<std::uint8_t> frame; // renderW * renderH * 4
    std::vector<float> zbuf; // глубина стен по столбцам
    Tex walls[4];
    Tex floorT, ceilT, exitT;
};