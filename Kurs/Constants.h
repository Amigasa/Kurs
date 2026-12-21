#pragma once
#include <cmath>

// Логический размер экрана (16:9). Интерфейс, миникарта и 3D-кадр считаются в нём,
// а окно просто растягивает картинку, так что всё масштабируется само.
const int SCREEN_WIDTH = 1024;
const int SCREEN_HEIGHT = 576;

// Реальное окно
const int WINDOW_WIDTH = 1920;
const int WINDOW_HEIGHT = 1080;
const bool FULLSCREEN = true;      // false = обычное окно WINDOWED_WIDTH x WINDOWED_HEIGHT
const int WINDOWED_WIDTH = 1280;
const int WINDOWED_HEIGHT = 720;

// 3D-сцена рисуется в уменьшенном буфере и растягивается на окно.
// Это быстрее и даёт приятный "ретро" пиксельный вид. Поставь 1 для полного разрешения.
const int RENDER_SCALE = 2;
const int RENDER_WIDTH = SCREEN_WIDTH / RENDER_SCALE;
const int RENDER_HEIGHT = SCREEN_HEIGHT / RENDER_SCALE;

// Карта
const int MAP_WIDTH = 31;   // ОБЯЗАТЕЛЬНО нечётные числа (лабиринт строится по клеткам 2x2)
const int MAP_HEIGHT = 31;
const int LIGHT_RES = 4;    // разрешение карты освещения: подклеток на одну клетку карты
const unsigned FIXED_SEED = 0; // 0 = каждый раз новый лабиринт, иначе - всегда один и тот же

// Камера
const float PI_F = 3.14159265f;
const float FOV = 66.f * PI_F / 180.f;
const float MAX_VIEW_DIST = 24.f;

// сколько пикселей буфера занимает объект высотой 1 на расстоянии 1
inline float ProjectionScale() { return (RENDER_WIDTH * 0.5f) / std::tan(FOV * 0.5f); }

// Игрок
const float PLAYER_SPEED = 3.0f;
const float PLAYER_SPRINT_MULT = 1.6f;
const float PLAYER_ROT_SPEED = 2.2f;
const float PLAYER_RADIUS = 0.22f;
const float MOUSE_SENS_X = 0.0022f;
const float MOUSE_SENS_Y = 0.0016f;
const float MAX_PITCH = 0.35f; // максимальный наклон взгляда вверх/вниз (в долях высоты экрана)

const float MAX_HEALTH = 100.0f;
const int MAX_AMMO = 50;

// Дробовик
const int SHOTGUN_PELLETS = 8;
const float SHOTGUN_PELLET_DAMAGE = 9.f;
const float SHOTGUN_SPREAD = 0.07f;
const float SHOTGUN_RANGE = 14.f;
const float SHOTGUN_COOLDOWN = 0.8f;
const int MAG_SIZE = 2; // патронов в магазине
const float RELOAD_TIME = 1.8f; // длительность перезарядки (сек)

// Подбираемые предметы
const int AMMO_PICKUP_AMOUNT = 8;
const float HEALTH_PICKUP_AMOUNT = 30.f;

// Типы клеток карты
enum Tile {
    TILE_FLOOR = 0,
    TILE_BRICK = 1,
    TILE_EXIT = 2, // проходимая клетка выхода
    TILE_STONE = 3,
    TILE_METAL = 4,
    TILE_SECRET = 5 // стены секретных комнат
};

enum class GameState {
    Menu,
    Playing,
    Paused,
    GameOver,
    Settings
};