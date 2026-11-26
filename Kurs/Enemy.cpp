#include "Enemy.h"
#include "Assets.h"
#include "Level.h"
#include <cmath>
#include <algorithm>

namespace {
struct Stats {
    float health, speed, radius, damage, attackInterval, attackRange;
    float height, zBase, sight;
    int score;
};

const Stats& GetStats(EnemyType t) {
    //                      hp    speed radius dmg  atkInt atkRange height zBase sight score
    static const Stats walker{ 50,  1.3f, 0.25f, 10,  0.9f,  0.80f,  0.80f, 0.00f, 10.f, 100 };
    static const Stats brute { 140, 0.85f,0.35f, 25,  1.3f,  1.00f,  1.00f, 0.00f, 9.f,  250 };
    static const Stats flyer { 25,  2.4f, 0.20f, 6,   0.6f,  0.75f,  0.45f, 0.32f, 12.f, 150 };
    switch (t) {
    case EnemyType::Brute: return brute;
    case EnemyType::Flyer: return flyer;
    default: return walker;
    }
}
const float DEATH_TIME = 0.5f;
}

Enemy::Enemy(float startX, float startY, EnemyType t) : position(startX, startY), type(t) {
    health = GetStats(t).health;
    phase = std::fmod(startX * 12.9898f + startY * 78.233f, 6.28f);
    animTime = phase;
}

void Enemy::Wake() {
    if (state != EnemyState::Idle) return;
    state = EnemyState::Chase;
    reaction = 0.35f;
}

bool Enemy::TakeDamage(float amount) {
    if (!CanBeHit()) return false;
    health -= amount;
    hitTimer = 0.12f;
    Wake();
    reaction = 0.f;
    if (health <= 0.f) {
        state = EnemyState::Dying;
        deathTimer = 0.f;
        return true;
    }
    return false;
}

float Enemy::HitRadius() const { return GetStats(type).radius + 0.05f; }
float Enemy::ZBottom() const {
    const Stats& s = GetStats(type);
    if (type == EnemyType::Flyer) return s.zBase + 0.06f * std::sin(animTime * 4.f);
    return s.zBase;
}
float Enemy::ZTop() const { return ZBottom() + GetStats(type).height; }
int Enemy::ScoreValue() const { return GetStats(type).score; }

float Enemy::Update(float dt, sf::Vector2f playerPos, const Level& level, const FlowField& flow) {
    const Stats& st = GetStats(type);
    animTime += dt;
    if (hitTimer > 0.f) hitTimer -= dt;

    if (state == EnemyState::Dead) return 0.f;
    if (state == EnemyState::Dying) {
        deathTimer += dt;
        if (deathTimer >= DEATH_TIME) state = EnemyState::Dead;
        return 0.f;
    }

    attackTimer -= dt;
    float dx = playerPos.x - position.x, dy = playerPos.y - position.y;
    float dist = std::sqrt(dx * dx + dy * dy);

    if (state == EnemyState::Idle) {
        if (dist < st.sight && level.HasLineOfSight(position, playerPos)) Wake();
        return 0.f;
    }

    if (reaction > 0.f) { reaction -= dt; return 0.f; }

    // атака вплотную
    if (dist <= st.attackRange) {
        if (attackTimer <= 0.f) {
            attackTimer = st.attackInterval;
            return st.damage;
        }
        return 0.f;
    }

    // выбираем направление: напрямую, если путь свободен, иначе по полю расстояний
    sf::Vector2f dir(0.f, 0.f);
    if (dist > 0.001f && level.HasClearPath(position, playerPos, st.radius)) {
        dir = { dx / dist, dy / dist };
    } else {
        sf::Vector2f target;
        if (flow.NextStep(level, (int)position.x, (int)position.y, target)) {
            float tx = target.x - position.x, ty = target.y - position.y;
            float td = std::sqrt(tx * tx + ty * ty);
            if (td > 0.001f) dir = { tx / td, ty / td };
        }
    }
    if (dir.x == 0.f && dir.y == 0.f) return 0.f;

    // летающие "виляют" из стороны в сторону
    if (type == EnemyType::Flyer) {
        float w = std::sin(animTime * 3.f + phase) * 0.6f;
        float nx = dir.x - dir.y * w, ny = dir.y + dir.x * w;
        float nd = std::sqrt(nx * nx + ny * ny);
        dir = { nx / nd, ny / nd };
    }

    float speed = st.speed * (hitTimer > 0.f ? 0.4f : 1.f);   // при попадании монстр "спотыкается"
    float stepX = dir.x * speed * dt, stepY = dir.y * speed * dt;
    if (level.CanStand(position.x + stepX, position.y, st.radius)) position.x += stepX;
    if (level.CanStand(position.x, position.y + stepY, st.radius)) position.y += stepY;
    return 0.f;
}

SpriteDraw Enemy::MakeSprite() const {
    const Assets& a = Assets::Get();
    const Stats& st = GetStats(type);
    SpriteDraw s;
    s.x = position.x; s.y = position.y;
    s.image = type == EnemyType::Brute ? &a.bruteImg : (type == EnemyType::Flyer ? &a.flyerImg : &a.walkerImg);

    float zb = ZBottom();
    float h = st.height;
    if (state == EnemyState::Dying) {
        float k = 1.f - deathTimer / DEATH_TIME;              // 1 -> 0
        h *= std::max(0.f, k);
        if (type == EnemyType::Flyer) zb *= k;                // летающий падает на пол
        s.tintR = 0.8f; s.tintG = 0.3f; s.tintB = 0.3f;
    }
    s.zBottom = zb;
    s.zTop = zb + h;
    float aspect = (float)s.image->getSize().x / (float)s.image->getSize().y;
    s.width = st.height * aspect;

    if (hitTimer > 0.f && state != EnemyState::Dying) { s.tintR = 3.0f; s.tintG = 0.5f; s.tintB = 0.5f; }
    return s;
}
