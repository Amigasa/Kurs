#pragma once
#include <SFML/Graphics.hpp>
#include <vector>
#include <memory>
#include "Constants.h"

class Enemy {
public:
    Enemy(float startX, float startY);
    // Добавлен параметр map для проверки стен
    void Update(float dt, sf::Vector2f playerPos, int map[MAP_HEIGHT][MAP_WIDTH]);
    void Draw(sf::RenderWindow& window, sf::Vector2f playerPos, float playerAngle, const std::vector<float>& depthBuffer);

    sf::Vector2f position;
    int health;
    bool isAlive;
    sf::Sprite sprite;

    float hitTimer = 0.f;
};