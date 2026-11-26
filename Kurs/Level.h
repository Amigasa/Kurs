#pragma once
#include <SFML/Graphics.hpp>
#include <vector>
#include <cmath>
#include <algorithm>
#include "Constants.h"
#include "Types.h"

enum class RoomType { Ambush, Treasure, Secret };

struct Room {
    int x0, y0, x1, y1;   // границы комнаты в клетках карты (включительно)
    RoomType type;
    sf::Vector2f Center() const { return { (x0 + x1 + 1) * 0.5f, (y0 + y1 + 1) * 0.5f }; }
};

struct Light {
    float x, y;
    float r, g, b;
    float radius;
    float strength;
    bool visible;          // рисовать ли лампу как спрайт под потолком
};

struct EnemySpawn  { float x, y; EnemyType type; };
struct PickupSpawn { float x, y; PickupType type; };

class Level {
public:
    // Генерация нового лабиринта по seed (один seed = один и тот же лабиринт)
    void Generate(unsigned seed);

    int Tile(int x, int y) const {
        if (x < 0 || y < 0 || x >= MAP_WIDTH || y >= MAP_HEIGHT) return TILE_BRICK;
        return map[y][x];
    }
    static bool IsWallTile(int t) { return t != TILE_FLOOR && t != TILE_EXIT; }
    bool IsWall(int x, int y) const { return IsWallTile(Tile(x, y)); }
    bool IsWallAt(float x, float y) const {
        return IsWall((int)std::floor(x), (int)std::floor(y));
    }

    // Можно ли стоять в точке (x,y) телом с радиусом r
    bool CanStand(float x, float y, float r) const;

    // Расстояние до ближайшей стены вдоль луча (dx,dy - единичный вектор)
    float CastRay(float ox, float oy, float dx, float dy, float maxDist) const;
    bool HasLineOfSight(sf::Vector2f a, sf::Vector2f b) const;
    // "Толстая" проверка: свободен ли путь для тела радиуса r
    bool HasClearPath(sf::Vector2f a, sf::Vector2f b, float r) const;

    // Освещение (RGB) в точке мира, запечено при генерации
    const float* LightAt(float x, float y) const {
        int ix = (int)(x * LIGHT_RES), iy = (int)(y * LIGHT_RES);
        ix = std::max(0, std::min(ix, MAP_WIDTH * LIGHT_RES - 1));
        iy = std::max(0, std::min(iy, MAP_HEIGHT * LIGHT_RES - 1));
        return &lightmap[(iy * MAP_WIDTH * LIGHT_RES + ix) * 3];
    }

    sf::Vector2f playerStart{ 1.5f, 1.5f };
    sf::Vector2f exitPos{ 1.5f, 1.5f };
    std::vector<Room> rooms;
    std::vector<Light> lights;
    std::vector<EnemySpawn> enemySpawns;
    std::vector<PickupSpawn> pickupSpawns;
    unsigned seed = 0;

private:
    void BakeLighting();

    int map[MAP_HEIGHT][MAP_WIDTH];
    std::vector<float> lightmap;
};

// Поле расстояний от игрока до каждой клетки (для поиска пути монстрами)
struct FlowField {
    int d[MAP_HEIGHT][MAP_WIDTH];

    void Build(const Level& level, int targetX, int targetY);
    int Dist(int x, int y) const {
        if (x < 0 || y < 0 || x >= MAP_WIDTH || y >= MAP_HEIGHT) return -1;
        return d[y][x];
    }
    // Центр соседней клетки, которая ближе к игроку
    bool NextStep(const Level& level, int x, int y, sf::Vector2f& out) const;
};
