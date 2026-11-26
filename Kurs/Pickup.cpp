#include "Pickup.h"
#include "Assets.h"
#include <cmath>

Pickup::Pickup(float x, float y, PickupType t) : position(x, y), type(t) {
    phase = std::fmod(x * 7.31f + y * 3.17f, 6.28f);
}

bool Pickup::IsTouching(sf::Vector2f playerPos) const {
    if (isCollected) return false;
    float dx = position.x - playerPos.x, dy = position.y - playerPos.y;
    return dx * dx + dy * dy < 0.6f * 0.6f;
}

SpriteDraw Pickup::MakeSprite(float time) const {
    const Assets& a = Assets::Get();
    SpriteDraw s;
    s.x = position.x; s.y = position.y;
    float height, lift;
    switch (type) {
    case PickupType::Ammo:   s.image = &a.ammoImg;   height = 0.22f; lift = 0.02f; break;
    case PickupType::Health: s.image = &a.healthImg; height = 0.24f; lift = 0.02f; break;
    default:                 s.image = &a.easterImg; height = 0.38f; lift = 0.12f + 0.05f * std::sin(time * 2.5f + phase); break;
    }
    // Предмет стоит прямо на полу (zBottom = 0), поэтому больше не "висит" и не уезжает при приближении
    s.zBottom = lift;
    s.zTop = lift + height;
    float aspect = (float)s.image->getSize().x / (float)s.image->getSize().y;
    s.width = height * aspect;
    if (type == PickupType::Easter) { s.fullbright = true; }
    return s;
}
