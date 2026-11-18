#include "Pickup.h"
#include "Constants.h"
#include <cmath>
#include <iostream>

Pickup::Pickup(float x, float y, PickupType t) : position(x, y), type(t) {
    static sf::Texture ammoTex;
    static sf::Texture healthTex;
    static bool texturesLoaded = false;

    if (!texturesLoaded) {
        if (!ammoTex.loadFromFile("Resources/ammo.png")) {
            std::cout << "Error: ammo.png not found!" << std::endl;
            sf::Image img; img.create(50, 50, sf::Color::Yellow);
            ammoTex.loadFromImage(img);
        }
        if (!healthTex.loadFromFile("Resources/health.png")) {
            std::cout << "Error: health.png not found!" << std::endl;
            sf::Image img; img.create(50, 50, sf::Color::Green);
            healthTex.loadFromImage(img);
        }
        texturesLoaded = true;
    }
    sprite.setTexture(type == PickupType::Ammo ? ammoTex : healthTex);
}

bool Pickup::IsCollected(sf::Vector2f playerPos) const {
    if (isCollected) return false;
    float dx = position.x - playerPos.x;
    float dy = position.y - playerPos.y;
    return std::sqrt(dx * dx + dy * dy) < 0.8f; // Увеличенный радиус сбора
}

void Pickup::Draw(sf::RenderWindow& window, sf::Vector2f playerPos, float playerAngle,
    const std::vector<float>& depthBuffer) {
    if (isCollected) return;

    float dx = position.x - playerPos.x;
    float dy = position.y - playerPos.y;
    float distance = std::sqrt(dx * dx + dy * dy);

    float angleToPickup = std::atan2(dy, dx);
    float angleDiff = angleToPickup - playerAngle;

    while (angleDiff > 3.14159f) angleDiff -= 2.0f * 3.14159f;
    while (angleDiff < -3.14159f) angleDiff += 2.0f * 3.14159f;

    if (std::abs(angleDiff) < FOV / 2.f + 0.1f) {
        float distCorrected = distance * std::cos(angleDiff);
        if (distCorrected < 0.1f) distCorrected = 0.1f;

        int screenX = (int)((angleDiff / (FOV / 2.f) + 1.0f) * (SCREEN_WIDTH / 2.0f));

        if (screenX >= 0 && screenX < SCREEN_WIDTH) {
            float spriteHeight = SCREEN_HEIGHT / distCorrected;
            float scale = (spriteHeight / 100.0f) * 0.4f;
            sprite.setScale(scale, scale);

            float posX = screenX - (50.0f * scale) / 2.0f;
            float posY = (SCREEN_HEIGHT / 2.0f) + (spriteHeight * 0.1f);
            sprite.setPosition(sf::Vector2f(posX, posY));

            if (distCorrected < depthBuffer[screenX]) {
                window.draw(sprite);
            }
        }
    }
}