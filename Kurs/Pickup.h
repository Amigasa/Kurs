#pragma once
#include <SFML/Graphics.hpp>
#include "Types.h"
#include "Renderer.h"

class Pickup {
public:
    Pickup(float x, float y, PickupType type);

    // Игрок стоит достаточно близко, чтобы подобрать
    bool IsTouching(sf::Vector2f playerPos) const;
    SpriteDraw MakeSprite(float time) const;

    sf::Vector2f position;
    PickupType type;
    bool isCollected = false;

private:
    float phase = 0.f;
};
