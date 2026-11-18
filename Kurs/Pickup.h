#pragma once
#include <SFML/Graphics.hpp>
#include <vector>

enum class PickupType { Ammo, Health };

class Pickup {
public:
    Pickup(float x, float y, PickupType type);
    void Draw(sf::RenderWindow& window, sf::Vector2f playerPos, float playerAngle,
        const std::vector<float>& depthBuffer);
    bool IsCollected(sf::Vector2f playerPos) const;

    sf::Vector2f position;
    PickupType type;
    bool isCollected = false;
    sf::Sprite sprite;
};