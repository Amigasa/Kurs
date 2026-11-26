#pragma once
#include <SFML/Graphics.hpp>
#include "Constants.h"

class Level;

class Player {
public:
    Player();
    void Update(float dt, const Level& level);
    void Look(float dyaw, float dpitch);   // поворот мышью
    void Shoot();
    float ViewBob() const;                 // вертикальное покачивание камеры (пиксели буфера)

    sf::Vector2f position;
    float angle;
    float pitch = 0.f;                     // >0 = смотрим вверх
    float health;
    int ammo;

    sf::Sprite weaponSprite;
    bool canShoot = true;
    float shootTimer = 0.f;

    sf::Sprite flashSprite;
    float flashTimer = 0.f;

private:
    float bobTimer = 0.f;
    float bobAmount = 0.f;   // 0..1 сглаженная "интенсивность ходьбы"
};
