#include "Level.h"
#include <random>
#include <queue>
#include <set>
#include <algorithm>
#include <utility>

namespace {
constexpr int CW = (MAP_WIDTH - 1) / 2;   // число клеток лабиринта по X
constexpr int CH = (MAP_HEIGHT - 1) / 2;  // число клеток лабиринта по Y
const int DX4[4] = { 1, -1, 0, 0 };
const int DY4[4] = { 0, 0, 1, -1 };

struct BuildRoom {
    int cx0, cy0, cx1, cy1;      // в клетках лабиринта
    int x0, y0, x1, y1;          // в клетках карты
    RoomType type;
    bool valid = true;
};
}

bool Level::CanStand(float x, float y, float r) const {
    return !IsWallAt(x - r, y - r) && !IsWallAt(x + r, y - r) &&
           !IsWallAt(x - r, y + r) && !IsWallAt(x + r, y + r);
}

float Level::CastRay(float ox, float oy, float dx, float dy, float maxDist) const {
    int mapX = (int)std::floor(ox), mapY = (int)std::floor(oy);
    float deltaX = (dx == 0.f) ? 1e30f : std::fabs(1.f / dx);
    float deltaY = (dy == 0.f) ? 1e30f : std::fabs(1.f / dy);
    int stepX, stepY;
    float sideX, sideY;
    if (dx < 0) { stepX = -1; sideX = (ox - mapX) * deltaX; }
    else        { stepX = 1;  sideX = (mapX + 1.f - ox) * deltaX; }
    if (dy < 0) { stepY = -1; sideY = (oy - mapY) * deltaY; }
    else        { stepY = 1;  sideY = (mapY + 1.f - oy) * deltaY; }

    float dist = 0.f;
    while (dist < maxDist) {
        if (sideX < sideY) { dist = sideX; sideX += deltaX; mapX += stepX; }
        else               { dist = sideY; sideY += deltaY; mapY += stepY; }
        if (IsWall(mapX, mapY)) return std::min(dist, maxDist);
    }
    return maxDist;
}

bool Level::HasLineOfSight(sf::Vector2f a, sf::Vector2f b) const {
    float dx = b.x - a.x, dy = b.y - a.y;
    float dist = std::sqrt(dx * dx + dy * dy);
    if (dist < 0.001f) return true;
    return CastRay(a.x, a.y, dx / dist, dy / dist, dist) >= dist - 0.001f;
}

bool Level::HasClearPath(sf::Vector2f a, sf::Vector2f b, float r) const {
    float dx = b.x - a.x, dy = b.y - a.y;
    float dist = std::sqrt(dx * dx + dy * dy);
    if (dist < 0.001f) return true;
    float nx = -dy / dist * r, ny = dx / dist * r;
    return HasLineOfSight(a, b) &&
           HasLineOfSight({ a.x + nx, a.y + ny }, { b.x + nx, b.y + ny }) &&
           HasLineOfSight({ a.x - nx, a.y - ny }, { b.x - nx, b.y - ny });
}

// =====================================================================
//                         ГЕНЕРАЦИЯ ЛАБИРИНТА
// =====================================================================
void Level::Generate(unsigned s) {
    seed = s;
    std::mt19937 rng(s);
    auto rnd = [&](int a, int b) { return std::uniform_int_distribution<int>(a, b)(rng); };
    auto chance = [&](float p) { return std::uniform_real_distribution<float>(0.f, 1.f)(rng) < p; };

    rooms.clear(); lights.clear(); enemySpawns.clear(); pickupSpawns.clear();

    for (int y = 0; y < MAP_HEIGHT; y++)
        for (int x = 0; x < MAP_WIDTH; x++) map[y][x] = TILE_BRICK;

    // roomMask: -1 = не комната, 0..N = внутри комнаты N, 1000+N = её стена/дверь
    static int roomMask[MAP_HEIGHT][MAP_WIDTH];
    for (int y = 0; y < MAP_HEIGHT; y++)
        for (int x = 0; x < MAP_WIDTH; x++) roomMask[y][x] = -1;

    bool blocked[CH][CW] = {};

    // ---------- 1. Комнаты ----------
    std::vector<BuildRoom> br;
    const int wantRooms = 8;
    for (int attempt = 0; attempt < 300 && (int)br.size() < wantRooms; attempt++) {
        int cw = rnd(2, 4), ch = rnd(2, 3);        // размер в клетках лабиринта -> 3/5/7 x 3/5 тайлов
        int cx0 = rnd(0, CW - cw), cy0 = rnd(0, CH - ch);
        int cx1 = cx0 + cw - 1, cy1 = cy0 + ch - 1;
        if (cx0 <= 1 && cy0 <= 1) continue;       // не рядом со стартом
        bool bad = false;
        for (auto& r : br)
            if (cx0 <= r.cx1 + 1 && cx1 >= r.cx0 - 1 && cy0 <= r.cy1 + 1 && cy1 >= r.cy0 - 1) { bad = true; break; }
        if (bad) continue;

        BuildRoom r;
        r.cx0 = cx0; r.cy0 = cy0; r.cx1 = cx1; r.cy1 = cy1;
        r.x0 = 2 * cx0 + 1; r.x1 = 2 * cx1 + 1;
        r.y0 = 2 * cy0 + 1; r.y1 = 2 * cy1 + 1;
        r.type = RoomType::Ambush;
        br.push_back(r);
    }
    for (size_t i = 0; i < br.size(); i++) {
        if (i < 2 && br.size() >= 5) br[i].type = RoomType::Secret;
        else if (i == 0) br[i].type = RoomType::Secret;
        else if (i == 2 || i == 3) br[i].type = RoomType::Treasure;
        else br[i].type = RoomType::Ambush;
    }
    for (size_t i = 0; i < br.size(); i++) {
        auto& r = br[i];
        for (int y = r.y0 - 1; y <= r.y1 + 1; y++)
            for (int x = r.x0 - 1; x <= r.x1 + 1; x++)
                if (x >= 0 && y >= 0 && x < MAP_WIDTH && y < MAP_HEIGHT) roomMask[y][x] = 1000 + (int)i;
        for (int y = r.y0; y <= r.y1; y++)
            for (int x = r.x0; x <= r.x1; x++) { map[y][x] = TILE_FLOOR; roomMask[y][x] = (int)i; }
        for (int cy = r.cy0; cy <= r.cy1; cy++)
            for (int cx = r.cx0; cx <= r.cx1; cx++) blocked[cy][cx] = true;
    }

    // ---------- 2. Лабиринт (поиск в глубину) ----------
    bool visited[CH][CW] = {};
    std::vector<std::pair<int, int>> stack;
    stack.push_back({ 0, 0 });
    visited[0][0] = true;
    map[1][1] = TILE_FLOOR;
    while (!stack.empty()) {
        auto [cx, cy] = stack.back();
        std::vector<int> dirs;
        for (int d = 0; d < 4; d++) {
            int nx = cx + DX4[d], ny = cy + DY4[d];
            if (nx < 0 || ny < 0 || nx >= CW || ny >= CH) continue;
            if (visited[ny][nx] || blocked[ny][nx]) continue;
            dirs.push_back(d);
        }
        if (dirs.empty()) { stack.pop_back(); continue; }
        int d = dirs[rnd(0, (int)dirs.size() - 1)];
        int nx = cx + DX4[d], ny = cy + DY4[d];
        map[2 * cy + 1 + DY4[d]][2 * cx + 1 + DX4[d]] = TILE_FLOOR;
        map[2 * ny + 1][2 * nx + 1] = TILE_FLOOR;
        visited[ny][nx] = true;
        stack.push_back({ nx, ny });
    }

    // ---------- 3. Двери комнат ----------
    for (size_t i = 0; i < br.size(); i++) {
        auto& r = br[i];
        struct Cand { int x, y, side; };
        std::vector<Cand> cands;
        for (int y = r.y0; y <= r.y1; y += 2) {
            if (r.x0 - 2 >= 1 && map[y][r.x0 - 2] == TILE_FLOOR && roomMask[y][r.x0 - 2] == -1) cands.push_back({ r.x0 - 1, y, 0 });
            if (r.x1 + 2 <= MAP_WIDTH - 2 && map[y][r.x1 + 2] == TILE_FLOOR && roomMask[y][r.x1 + 2] == -1) cands.push_back({ r.x1 + 1, y, 1 });
        }
        for (int x = r.x0; x <= r.x1; x += 2) {
            if (r.y0 - 2 >= 1 && map[r.y0 - 2][x] == TILE_FLOOR && roomMask[r.y0 - 2][x] == -1) cands.push_back({ x, r.y0 - 1, 2 });
            if (r.y1 + 2 <= MAP_HEIGHT - 2 && map[r.y1 + 2][x] == TILE_FLOOR && roomMask[r.y1 + 2][x] == -1) cands.push_back({ x, r.y1 + 1, 3 });
        }
        if (cands.empty()) continue;
        int doors = (r.type == RoomType::Secret) ? 1 : 2;
        int firstSide = -1;
        for (int k = 0; k < doors && !cands.empty(); k++) {
            std::vector<int> pool;
            for (int c = 0; c < (int)cands.size(); c++)
                if (k == 0 || cands[c].side != firstSide) pool.push_back(c);
            if (pool.empty()) for (int c = 0; c < (int)cands.size(); c++) pool.push_back(c);
            int pick = pool[rnd(0, (int)pool.size() - 1)];
            map[cands[pick].y][cands[pick].x] = TILE_FLOOR;
            if (k == 0) firstSide = cands[pick].side;
            cands.erase(cands.begin() + pick);
        }
    }

    // ---------- 4. Петли (чтобы лабиринт был не только деревом) ----------
    for (int y = 1; y < MAP_HEIGHT - 1; y++) {
        for (int x = 1; x < MAP_WIDTH - 1; x++) {
            if (((x + y) & 1) == 0 || map[y][x] != TILE_BRICK || roomMask[y][x] != -1) continue;
            int ax, ay, bx, by;
            if ((x & 1) == 0) { ax = x - 1; ay = y; bx = x + 1; by = y; }
            else              { ax = x; ay = y - 1; bx = x; by = y + 1; }
            if (map[ay][ax] != TILE_FLOOR || map[by][bx] != TILE_FLOOR) continue;
            if (roomMask[ay][ax] != -1 || roomMask[by][bx] != -1) continue;
            if (chance(0.10f)) map[y][x] = TILE_FLOOR;
        }
    }

    auto openNeighbors = [&](int x, int y) {
        int n = 0;
        for (int d = 0; d < 4; d++) if (map[y + DY4[d]][x + DX4[d]] == TILE_FLOOR) n++;
        return n;
    };

    // ---------- 5. Часть тупиков прорубаем (оставляем остальные под награды) ----------
    for (int cy = 0; cy < CH; cy++) {
        for (int cx = 0; cx < CW; cx++) {
            int x = 2 * cx + 1, y = 2 * cy + 1;
            if (map[y][x] != TILE_FLOOR || roomMask[y][x] != -1) continue;
            if (openNeighbors(x, y) != 1 || !chance(0.30f)) continue;
            std::vector<int> dirs;
            for (int d = 0; d < 4; d++) {
                int wx = x + DX4[d], wy = y + DY4[d], fx = x + 2 * DX4[d], fy = y + 2 * DY4[d];
                if (wx < 1 || wy < 1 || wx > MAP_WIDTH - 2 || wy > MAP_HEIGHT - 2) continue;
                if (fx < 1 || fy < 1 || fx > MAP_WIDTH - 2 || fy > MAP_HEIGHT - 2) continue;
                if (map[wy][wx] != TILE_BRICK || roomMask[wy][wx] != -1) continue;
                if (map[fy][fx] != TILE_FLOOR || roomMask[fy][fx] != -1) continue;
                dirs.push_back(d);
            }
            if (dirs.empty()) continue;
            int d = dirs[rnd(0, (int)dirs.size() - 1)];
            map[y + DY4[d]][x + DX4[d]] = TILE_FLOOR;
        }
    }

    // ---------- 6. Достижимость: недостижимое заливаем стеной ----------
    static int dist[MAP_HEIGHT][MAP_WIDTH];
    auto bfs = [&]() {
        for (int y = 0; y < MAP_HEIGHT; y++) for (int x = 0; x < MAP_WIDTH; x++) dist[y][x] = -1;
        std::queue<std::pair<int, int>> q;
        dist[1][1] = 0; q.push({ 1, 1 });
        while (!q.empty()) {
            auto [x, y] = q.front(); q.pop();
            for (int d = 0; d < 4; d++) {
                int nx = x + DX4[d], ny = y + DY4[d];
                if (nx < 0 || ny < 0 || nx >= MAP_WIDTH || ny >= MAP_HEIGHT) continue;
                if (map[ny][nx] != TILE_FLOOR || dist[ny][nx] != -1) continue;
                dist[ny][nx] = dist[y][x] + 1;
                q.push({ nx, ny });
            }
        }
    };
    bfs();
    for (auto& r : br) {
        int cx = (r.x0 + r.x1) / 2, cy = (r.y0 + r.y1) / 2;
        if (dist[cy][cx] == -1) {
            r.valid = false;
            for (int y = r.y0; y <= r.y1; y++)
                for (int x = r.x0; x <= r.x1; x++) { map[y][x] = TILE_BRICK; roomMask[y][x] = -1; }
        }
    }
    bfs();
    for (int y = 0; y < MAP_HEIGHT; y++)
        for (int x = 0; x < MAP_WIDTH; x++)
            if (map[y][x] == TILE_FLOOR && dist[y][x] == -1) map[y][x] = TILE_BRICK;

    // ---------- 7. Выход: самая дальняя клетка коридора ----------
    int bestD = -1, ex = 1, ey = 1, maxDist = 1;
    for (int cy = 0; cy < CH; cy++) {
        for (int cx = 0; cx < CW; cx++) {
            int x = 2 * cx + 1, y = 2 * cy + 1;
            if (map[y][x] != TILE_FLOOR || roomMask[y][x] != -1) continue;
            if (dist[y][x] > bestD) { bestD = dist[y][x]; ex = x; ey = y; }
        }
    }
    map[ey][ex] = TILE_EXIT;
    exitPos = { ex + 0.5f, ey + 0.5f };
    playerStart = { 1.5f, 1.5f };
    for (int y = 0; y < MAP_HEIGHT; y++) for (int x = 0; x < MAP_WIDTH; x++) maxDist = std::max(maxDist, dist[y][x]);

    // ---------- 8. Типы стен: зоны + секретные комнаты ----------
    for (int y = 0; y < MAP_HEIGHT; y++) {
        for (int x = 0; x < MAP_WIDTH; x++) {
            if (map[y][x] != TILE_BRICK) continue;
            int zone = (x / 11 + y / 11) % 3;
            map[y][x] = (zone == 0) ? TILE_BRICK : (zone == 1 ? TILE_STONE : TILE_METAL);
        }
    }
    for (auto& r : br) {
        if (!r.valid) continue;
        rooms.push_back({ r.x0, r.y0, r.x1, r.y1, r.type });
        if (r.type != RoomType::Secret) continue;
        for (int y = r.y0 - 1; y <= r.y1 + 1; y++)
            for (int x = r.x0 - 1; x <= r.x1 + 1; x++)
                if (x >= 0 && y >= 0 && x < MAP_WIDTH && y < MAP_HEIGHT && Level::IsWallTile(map[y][x]))
                    map[y][x] = TILE_SECRET;
    }

    // ---------- 9. Свет ----------
    auto addLight = [&](float x, float y, float r, float g, float b, float radius, float str, bool vis) {
        lights.push_back({ x, y, r, g, b, radius, str, vis });
    };
    addLight(1.5f, 1.5f, 1.0f, 0.65f, 0.3f, 5.f, 0.9f, true);
    addLight(exitPos.x, exitPos.y, 0.2f, 1.0f, 0.4f, 6.f, 1.6f, false);
    for (auto& r : rooms) {
        sf::Vector2f c = r.Center();
        if (r.type == RoomType::Ambush)        addLight(c.x, c.y, 1.0f, 0.22f, 0.15f, 7.f, 1.3f, true);
        else if (r.type == RoomType::Treasure) addLight(c.x, c.y, 1.0f, 0.85f, 0.35f, 7.f, 1.4f, true);
        else                                   addLight(c.x, c.y, 0.6f, 0.35f, 1.0f, 7.f, 1.6f, true);
    }
    for (int attempt = 0; attempt < 400 && lights.size() < 34; attempt++) {
        int cx = rnd(0, CW - 1), cy = rnd(0, CH - 1);
        int x = 2 * cx + 1, y = 2 * cy + 1;
        if (map[y][x] != TILE_FLOOR || roomMask[y][x] != -1) continue;
        bool near = false;
        for (auto& l : lights) {
            float dx = l.x - (x + 0.5f), dy = l.y - (y + 0.5f);
            if (dx * dx + dy * dy < 25.f) { near = true; break; }
        }
        if (near) continue;
        if (chance(0.25f)) addLight(x + 0.5f, y + 0.5f, 0.45f, 0.65f, 1.0f, 6.f, 1.1f, true);
        else               addLight(x + 0.5f, y + 0.5f, 1.0f, 0.62f, 0.3f, 6.5f, 1.2f, true);
    }

    // ---------- 10. Спавн монстров и предметов ----------
    std::set<std::pair<int, int>> used;
    used.insert({ 1, 1 }); used.insert({ ex, ey });

    struct Cell { int x, y, d; };
    std::vector<Cell> corridor, deadEnds;
    for (int cy = 0; cy < CH; cy++) {
        for (int cx = 0; cx < CW; cx++) {
            int x = 2 * cx + 1, y = 2 * cy + 1;
            if (map[y][x] != TILE_FLOOR || roomMask[y][x] != -1) continue;
            corridor.push_back({ x, y, dist[y][x] });
            if (openNeighbors(x, y) == 1 && dist[y][x] > 6) deadEnds.push_back({ x, y, dist[y][x] });
        }
    }
    auto pickEnemyType = [&](float t) {
        float r = std::uniform_real_distribution<float>(0.f, 1.f)(rng);
        if (t > 0.25f && r < 0.22f) return EnemyType::Flyer;
        if (t > 0.35f && r < 0.22f + 0.22f * t) return EnemyType::Brute;
        return EnemyType::Walker;
    };
    auto roomTile = [&](const Room& r, int& tx, int& ty) {
        for (int k = 0; k < 40; k++) {
            tx = rnd(r.x0, r.x1); ty = rnd(r.y0, r.y1);
            if (!used.count({ tx, ty })) { used.insert({ tx, ty }); return true; }
        }
        return false;
    };

    for (auto& r : rooms) {
        sf::Vector2f c = r.Center();
        float t = (float)dist[(int)c.y][(int)c.x] / (float)maxDist;
        int tx, ty;
        if (r.type == RoomType::Ambush) {
            int n = 3 + ((r.x1 - r.x0 >= 6) ? 1 : 0);
            for (int i = 0; i < n; i++)
                if (roomTile(r, tx, ty)) enemySpawns.push_back({ tx + 0.5f, ty + 0.5f, pickEnemyType(t) });
            // награда в комнате с засадой
            if (roomTile(r, tx, ty)) pickupSpawns.push_back({ tx + 0.5f, ty + 0.5f, PickupType::Ammo });
        }
        else if (r.type == RoomType::Treasure) {
            if (roomTile(r, tx, ty)) enemySpawns.push_back({ tx + 0.5f, ty + 0.5f, t > 0.4f ? EnemyType::Brute : EnemyType::Walker });
            for (int i = 0; i < 3; i++)
                if (roomTile(r, tx, ty)) pickupSpawns.push_back({ tx + 0.5f, ty + 0.5f, PickupType::Ammo });
            for (int i = 0; i < 2; i++)
                if (roomTile(r, tx, ty)) pickupSpawns.push_back({ tx + 0.5f, ty + 0.5f, PickupType::Health });
        }
        else {
            // секретная комната: пасхалка в центре + немного припасов
            int cx = (r.x0 + r.x1) / 2, cy = (r.y0 + r.y1) / 2;
            used.insert({ cx, cy });
            pickupSpawns.push_back({ cx + 0.5f, cy + 0.5f, PickupType::Easter });
            for (int i = 0; i < 2; i++)
                if (roomTile(r, tx, ty)) pickupSpawns.push_back({ tx + 0.5f, ty + 0.5f, PickupType::Ammo });
            if (roomTile(r, tx, ty)) pickupSpawns.push_back({ tx + 0.5f, ty + 0.5f, PickupType::Health });
        }
    }

    // монстры в коридорах (дальше от старта - сильнее)
    int placed = 0;
    for (int attempt = 0; attempt < 500 && placed < 11; attempt++) {
        const Cell& c = corridor[rnd(0, (int)corridor.size() - 1)];
        if (c.d < 10 || used.count({ c.x, c.y })) continue;
        bool tooClose = false;
        for (auto& e : enemySpawns) {
            float dx = e.x - (c.x + 0.5f), dy = e.y - (c.y + 0.5f);
            if (dx * dx + dy * dy < 16.f) { tooClose = true; break; }
        }
        if (tooClose) continue;
        used.insert({ c.x, c.y });
        enemySpawns.push_back({ c.x + 0.5f, c.y + 0.5f, pickEnemyType((float)c.d / maxDist) });
        placed++;
    }

    // предметы в тупиках
    std::shuffle(deadEnds.begin(), deadEnds.end(), rng);
    int idx = 0;
    for (auto& c : deadEnds) {
        if (idx >= 14) break;
        if (used.count({ c.x, c.y })) continue;
        used.insert({ c.x, c.y });
        PickupType t = (idx % 3 == 0) ? PickupType::Health : PickupType::Ammo;
        pickupSpawns.push_back({ c.x + 0.5f, c.y + 0.5f, t });
        idx++;
    }
    // гарантируем патроны недалеко от старта
    for (int attempt = 0; attempt < 200; attempt++) {
        const Cell& c = corridor[rnd(0, (int)corridor.size() - 1)];
        if (c.d < 6 || c.d > 14 || used.count({ c.x, c.y })) continue;
        used.insert({ c.x, c.y });
        pickupSpawns.push_back({ c.x + 0.5f, c.y + 0.5f, PickupType::Ammo });
        break;
    }

    BakeLighting();
}

// =====================================================================
//                         ЗАПЕКАНИЕ ОСВЕЩЕНИЯ
// =====================================================================
void Level::BakeLighting() {
    const int LW = MAP_WIDTH * LIGHT_RES, LH = MAP_HEIGHT * LIGHT_RES;
    lightmap.assign((size_t)LW * LH * 3, 0.f);
    for (int sy = 0; sy < LH; sy++) {
        for (int sx = 0; sx < LW; sx++) {
            float wx = (sx + 0.5f) / LIGHT_RES, wy = (sy + 0.5f) / LIGHT_RES;
            if (IsWallAt(wx, wy)) continue;
            float r = 0, g = 0, b = 0;
            for (const Light& l : lights) {
                float dx = wx - l.x, dy = wy - l.y;
                float d2 = dx * dx + dy * dy;
                float rad2 = l.radius * l.radius;
                if (d2 > rad2) continue;
                if (!HasLineOfSight({ l.x, l.y }, { wx, wy })) continue;
                float t = 1.f - d2 / rad2;
                float att = t * t / (1.f + 0.25f * d2) * l.strength;
                r += l.r * att; g += l.g * att; b += l.b * att;
            }
            float* p = &lightmap[((size_t)sy * LW + sx) * 3];
            p[0] = r; p[1] = g; p[2] = b;
        }
    }
}

// =====================================================================
//                         ПОИСК ПУТИ
// =====================================================================
void FlowField::Build(const Level& level, int tx, int ty) {
    for (int y = 0; y < MAP_HEIGHT; y++) for (int x = 0; x < MAP_WIDTH; x++) d[y][x] = -1;
    if (level.IsWall(tx, ty)) return;
    std::queue<std::pair<int, int>> q;
    d[ty][tx] = 0; q.push({ tx, ty });
    while (!q.empty()) {
        auto [x, y] = q.front(); q.pop();
        for (int k = 0; k < 4; k++) {
            int nx = x + DX4[k], ny = y + DY4[k];
            if (nx < 0 || ny < 0 || nx >= MAP_WIDTH || ny >= MAP_HEIGHT) continue;
            if (level.IsWall(nx, ny) || d[ny][nx] != -1) continue;
            d[ny][nx] = d[y][x] + 1;
            q.push({ nx, ny });
        }
    }
}

bool FlowField::NextStep(const Level& level, int x, int y, sf::Vector2f& out) const {
    int cur = Dist(x, y);
    if (cur <= 0) return false;
    int best = cur, bx = x, by = y;
    for (int ny = y - 1; ny <= y + 1; ny++) {
        for (int nx = x - 1; nx <= x + 1; nx++) {
            if (nx == x && ny == y) continue;
            int v = Dist(nx, ny);
            if (v < 0) continue;
            if (nx != x && ny != y && (level.IsWall(nx, y) || level.IsWall(x, ny))) continue; // не режем углы
            if (v < best) { best = v; bx = nx; by = ny; }
        }
    }
    if (best == cur) return false;
    out = { bx + 0.5f, by + 0.5f };
    return true;
}
