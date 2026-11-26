#include "Player.h"
#include "Level.h"
#include <cmath>
#include <algorithm>
#include <iostream>

namespace {
const float WEAPON_BASE_X = SCREEN_WIDTH / 2.f - 100.f;
const float WEAPON_BASE_Y = SCREEN_HEIGHT - 200.f;
}

Player::Player() {
    position = { 1.5f, 1.5f };
    angle = 0.0f;
    health = MAX_HEALTH;
    ammo = MAX_AMMO;

    static sf::Texture weaponTex;
    static sf::Texture flashTex;
    static bool loaded = false;

    if (!loaded) {
        if (!weaponTex.loadFromFile("Resources/shotgun.png")) {
            std::cout << "Error: shotgun.png not found!" << std::endl;
        }
        if (!flashTex.loadFromFile("Resources/muzzle_flash.png")) {
            std::cout << "Error: muzzle_flash.png not found!" << std::endl;
        }
        loaded = true;
    }

    weaponSprite.setTexture(weaponTex);
    weaponSprite.setScale(0.5f, 0.5f);
    weaponSprite.setPosition(WEAPON_BASE_X, WEAPON_BASE_Y);

    flashSprite.setTexture(flashTex);
    flashSprite.setScale(0.5f, 0.5f);
    flashSprite.setPosition(SCREEN_WIDTH / 2.f - 150.f, SCREEN_HEIGHT - 350.f);
}

void Player::Look(float dyaw, float dpitch) {
    angle += dyaw;
    pitch = std::max(-MAX_PITCH, std::min(MAX_PITCH, pitch + dpitch));
}

void Player::Update(float dt, const Level& level) {
    // Поворот и наклон клавишами-стрелками (на случай игры без мыши)
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Left))  angle -= PLAYER_ROT_SPEED * dt;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Right)) angle += PLAYER_ROT_SPEED * dt;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Up))    Look(0.f, 0.8f * dt);
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Down))  Look(0.f, -0.8f * dt);

    float fx = std::cos(angle), fy = std::sin(angle);        // вперёд
    float rx = -std::sin(angle), ry = std::cos(angle);       // вправо

    float mx = 0.f, my = 0.f;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::W)) { mx += fx; my += fy; }
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::S)) { mx -= fx; my -= fy; }
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::A)) { mx -= rx; my -= ry; }
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::D)) { mx += rx; my += ry; }

    float len = std::sqrt(mx * mx + my * my);
    bool moving = len > 0.01f;
    if (moving) {
        bool sprint = sf::Keyboard::isKeyPressed(sf::Keyboard::LShift);
        float speed = PLAYER_SPEED * (sprint ? PLAYER_SPRINT_MULT : 1.f) * dt;
        float stepX = mx / len * speed, stepY = my / len * speed;
        // двигаемся по осям отдельно -> скольжение вдоль стен
        if (level.CanStand(position.x + stepX, position.y, PLAYER_RADIUS)) position.x += stepX;
        if (level.CanStand(position.x, position.y + stepY, PLAYER_RADIUS)) position.y += stepY;
        bobTimer += dt * (sprint ? 1.4f : 1.f);
    }
    float target = moving ? 1.f : 0.f;
    bobAmount += (target - bobAmount) * std::min(1.f, dt * 8.f);

    if (!canShoot) {
        shootTimer += dt;
        if (shootTimer >= SHOTGUN_COOLDOWN) {
            canShoot = true;
            shootTimer = 0.f;
        }
    }
    if (flashTimer > 0.f) flashTimer -= dt;

    // Перезарядка: автоматически, когда магазин пуст, или по клавише R
    if (magAmmo == 0 && canShoot) StartReload();
    if (reloading) {
        reloadTimer += dt;
        if (reloadTimer >= RELOAD_TIME) {
            int take = std::min(MAG_SIZE - magAmmo, ammo);
            magAmmo += take; ammo -= take;
            reloading = false;
        }
    }

    // Оружие: покачивание при ходьбе + отдача
    float swayX = std::sin(bobTimer * 4.5f * 2.f) * 12.f * bobAmount;
    float swayY = std::fabs(std::sin(bobTimer * 4.5f * 2.f)) * 8.f * bobAmount;
    float recoil = canShoot ? 0.f : std::max(0.f, 1.f - shootTimer / 0.3f) * 45.f;
    // анимация перезарядки: оружие уходит вниз, задерживается, возвращается
    float t = reloading ? reloadTimer / RELOAD_TIME : 0.f;
    float down = t < 0.25f ? t / 0.25f : (t < 0.75f ? 1.f : (1.f - t) / 0.25f);
    down = down * down * (3.f - 2.f * down);
    weaponSprite.setPosition(WEAPON_BASE_X + swayX + down * 40.f,
                             WEAPON_BASE_Y + swayY + recoil + down * 260.f);
}

void Player::Shoot() {
    magAmmo--;
    canShoot = false;
    shootTimer = 0.f;
    flashTimer = 0.1f;
    Look(0.f, 0.02f);   // небольшой "подброс" прицела вверх
}

float Player::ViewBob() const {
    return std::sin(bobTimer * 4.5f * 2.f) * 1.6f * bobAmount;
}
