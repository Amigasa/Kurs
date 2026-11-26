#pragma once
#include <SFML/Graphics.hpp>
#include "Constants.h"
#include "Types.h"
#include "Renderer.h"

class Level;
struct FlowField;

enum class EnemyState { Idle, Chase, Dying, Dead };

class Enemy {
public:
    Enemy(float startX, float startY, EnemyType type);

    // Возвращает урон, нанесённый игроку за этот кадр
    float Update(float dt, sf::Vector2f playerPos, const Level& level, const FlowField& flow);

    // Монстр просыпается (увидел игрока / услышал выстрел)
    void Wake();
    // true, если монстр убит этим уроном
    bool TakeDamage(float amount);

    bool CanBeHit() const { return state == EnemyState::Idle || state == EnemyState::Chase; }
    bool IsIdle() const { return state == EnemyState::Idle; }
    bool IsRemovable() const { return state == EnemyState::Dead; }

    float HitRadius() const;
    float ZBottom() const;
    float ZTop() const;
    int ScoreValue() const;

    SpriteDraw MakeSprite() const;

    sf::Vector2f position;
    EnemyType type;
    EnemyState state = EnemyState::Idle;
    float health;

private:
    float animTime = 0.f;
    float hitTimer = 0.f;
    float attackTimer = 0.f;
    float reaction = 0.f;
    float deathTimer = 0.f;
    float phase = 0.f;      // чтобы летающие монстры не двигались синхронно
};
