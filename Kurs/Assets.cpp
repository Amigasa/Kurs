#include "Assets.h"
#include "Constants.h"
#include <cmath>
#include <algorithm>
#include <iostream>

namespace {

// ---------------- шум ----------------
float Hash(int x, int y, int s) {
    unsigned h = (unsigned)x * 374761393u + (unsigned)y * 668265263u + (unsigned)s * 2147483647u;
    h = (h ^ (h >> 13)) * 1274126177u;
    h ^= h >> 16;
    return (h & 0xFFFF) / 65535.f;
}

// Бесшовный шум значений: u,v в [0,1), cells - число узлов решётки на текстуру
float TNoise(float u, float v, int cells, int seed) {
    float x = u * cells, y = v * cells;
    int xi = (int)std::floor(x), yi = (int)std::floor(y);
    float xf = x - xi, yf = y - yi;
    xf = xf * xf * (3.f - 2.f * xf);
    yf = yf * yf * (3.f - 2.f * yf);
    auto h = [&](int a, int b) { return Hash(((a % cells) + cells) % cells, ((b % cells) + cells) % cells, seed); };
    float a = h(xi, yi), b = h(xi + 1, yi), c = h(xi, yi + 1), d = h(xi + 1, yi + 1);
    return (a + (b - a) * xf) + ((c + (d - c) * xf) - (a + (b - a) * xf)) * yf;
}

float Fbm(float u, float v, int cells, int seed) {
    float sum = 0, amp = 0.5f, norm = 0;
    for (int o = 0; o < 4; o++) {
        sum += amp * TNoise(u, v, cells << o, seed + o);
        norm += amp; amp *= 0.5f;
    }
    return sum / norm;
}

inline sf::Color Rgb(float r, float g, float b, float a = 255.f) {
    auto c = [](float v) { return (sf::Uint8)std::max(0.f, std::min(255.f, v)); };
    return sf::Color(c(r), c(g), c(b), c(a));
}

// ---------------- рисование фигур для спрайтов ----------------
void FillEllipse(sf::Image& im, float cx, float cy, float rx, float ry, sf::Color col, float top = 1.15f, float bot = 0.65f) {
    int w = im.getSize().x, h = im.getSize().y;
    for (int y = std::max(0, (int)(cy - ry - 1)); y <= std::min(h - 1, (int)(cy + ry + 1)); y++) {
        for (int x = std::max(0, (int)(cx - rx - 1)); x <= std::min(w - 1, (int)(cx + rx + 1)); x++) {
            float nx = (x + 0.5f - cx) / rx, ny = (y + 0.5f - cy) / ry;
            if (nx * nx + ny * ny > 1.f) continue;
            float t = (ny + 1.f) * 0.5f;
            float shade = top + (bot - top) * t - 0.18f * nx;
            float n = 0.92f + 0.16f * Hash(x, y, 5);
            im.setPixel(x, y, Rgb(col.r * shade * n, col.g * shade * n, col.b * shade * n));
        }
    }
}

void FillRect(sf::Image& im, int x0, int y0, int x1, int y1, sf::Color col, float shade = 1.f) {
    int w = im.getSize().x, h = im.getSize().y;
    for (int y = std::max(0, y0); y <= std::min(h - 1, y1); y++)
        for (int x = std::max(0, x0); x <= std::min(w - 1, x1); x++) {
            float n = 0.94f + 0.12f * Hash(x, y, 9);
            im.setPixel(x, y, Rgb(col.r * shade * n, col.g * shade * n, col.b * shade * n));
        }
}

void FillTriangle(sf::Image& im, float ax, float ay, float bx, float by, float cx, float cy, sf::Color col, float shade = 1.f) {
    int w = im.getSize().x, h = im.getSize().y;
    int minX = (int)std::floor(std::min({ ax, bx, cx })), maxX = (int)std::ceil(std::max({ ax, bx, cx }));
    int minY = (int)std::floor(std::min({ ay, by, cy })), maxY = (int)std::ceil(std::max({ ay, by, cy }));
    float den = (by - cy) * (ax - cx) + (cx - bx) * (ay - cy);
    if (std::fabs(den) < 1e-5f) return;
    for (int y = std::max(0, minY); y <= std::min(h - 1, maxY); y++)
        for (int x = std::max(0, minX); x <= std::min(w - 1, maxX); x++) {
            float px = x + 0.5f, py = y + 0.5f;
            float l1 = ((by - cy) * (px - cx) + (cx - bx) * (py - cy)) / den;
            float l2 = ((cy - ay) * (px - cx) + (ax - cx) * (py - cy)) / den;
            float l3 = 1.f - l1 - l2;
            if (l1 < 0 || l2 < 0 || l3 < 0) continue;
            float n = 0.94f + 0.12f * Hash(x, y, 11);
            im.setPixel(x, y, Rgb(col.r * shade * n, col.g * shade * n, col.b * shade * n));
        }
}

// тёмный контур вокруг спрайта
void Outline(sf::Image& im) {
    int w = im.getSize().x, h = im.getSize().y;
    sf::Image src = im;
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            if (src.getPixel(x, y).a > 0) continue;
            bool edge = false;
            for (int dy = -1; dy <= 1 && !edge; dy++)
                for (int dx = -1; dx <= 1; dx++) {
                    int nx = x + dx, ny = y + dy;
                    if (nx < 0 || ny < 0 || nx >= w || ny >= h) continue;
                    if (src.getPixel(nx, ny).a > 0) { edge = true; break; }
                }
            if (edge) im.setPixel(x, y, sf::Color(15, 8, 8, 255));
        }
}

// ---------------- стены ----------------
sf::Image GenBrick() {
    const int S = 64;
    sf::Image im; im.create(S, S);
    for (int y = 0; y < S; y++) {
        for (int x = 0; x < S; x++) {
            float u = x / (float)S, v = y / (float)S;
            int row = y / 8, off = (row & 1) * 8;
            int xo = (x + off) % 16, yo = y % 8;
            int col = ((x + off) / 16) % 4;
            float n = Fbm(u, v, 8, 1);
            float fine = Hash(x, y, 3);
            float r, g, b;
            if (xo == 0 || yo == 0) {
                float k = 0.55f + 0.5f * n;
                r = 78 * k; g = 72 * k; b = 66 * k;
            } else {
                float id = Hash(col, row, 7);
                float k = (0.7f + 0.55f * id) * (0.78f + 0.4f * n) * (0.93f + 0.14f * fine);
                r = 158 * k; g = 66 * k; b = 50 * k;
                if (yo == 1) { r *= 1.18f; g *= 1.18f; b *= 1.18f; }
                if (yo == 7) { r *= 0.78f; g *= 0.78f; b *= 0.78f; }
                if (xo == 1) { r *= 1.1f; g *= 1.1f; b *= 1.1f; }
                if (xo == 15) { r *= 0.85f; g *= 0.85f; b *= 0.85f; }
            }
            float grime = std::max(0.f, (y - 38) / 26.f) * (0.5f + 0.7f * Fbm(u, v, 4, 9));
            float k = 1.f - 0.45f * std::min(1.f, grime);
            im.setPixel(x, y, Rgb(r * k, g * k, b * k));
        }
    }
    return im;
}

sf::Image GenStone() {
    const int S = 64;
    sf::Image im; im.create(S, S);
    for (int y = 0; y < S; y++) {
        for (int x = 0; x < S; x++) {
            float u = x / (float)S, v = y / (float)S;
            int row = y / 16, off = (row & 1) * 16;
            int xo = (x + off) % 32, yo = y % 16;
            int col = ((x + off) / 32) % 2;
            float n = Fbm(u, v, 6, 21);
            float fine = Hash(x, y, 4);
            float k = (0.65f + 0.6f * n) * (0.92f + 0.16f * fine) * (0.85f + 0.3f * Hash(col, row, 13));
            float r = 112 * k, g = 118 * k, b = 128 * k;
            if (xo == 0 || yo == 0) { r *= 0.45f; g *= 0.45f; b *= 0.5f; }
            else if (xo == 1 || yo == 1) { r *= 1.25f; g *= 1.25f; b *= 1.25f; }
            else if (xo == 31 || yo == 15) { r *= 0.75f; g *= 0.75f; b *= 0.78f; }
            float moss = Fbm(u, v, 5, 33) * (0.4f + 0.9f * (y / (float)S));
            if (moss > 0.62f) {
                float m = std::min(1.f, (moss - 0.62f) * 5.f);
                r = r * (1 - m) + 50 * m * k; g = g * (1 - m) + 105 * m * k; b = b * (1 - m) + 40 * m * k;
            }
            im.setPixel(x, y, Rgb(r, g, b));
        }
    }
    return im;
}

sf::Image GenMetal() {
    const int S = 64;
    sf::Image im; im.create(S, S);
    for (int y = 0; y < S; y++) {
        for (int x = 0; x < S; x++) {
            float u = x / (float)S, v = y / (float)S;
            float brushed = TNoise(u, v * 0.25f + 0.f, 32, 41);
            float n = Fbm(u, v, 4, 43);
            float k = 0.8f + 0.25f * brushed + 0.15f * (Hash(x, y, 6) - 0.5f);
            float r = 78 * k, g = 88 * k, b = 100 * k;
            int px = x % 32, py = y % 32;
            if (px < 2 || py < 2) { r *= 0.45f; g *= 0.45f; b *= 0.5f; }
            else if (px == 2 || py == 2) { r *= 1.3f; g *= 1.3f; b *= 1.3f; }
            // заклёпки
            int cx[4] = { 6, 26, 6, 26 }, cy[4] = { 6, 6, 26, 26 };
            for (int i = 0; i < 4; i++) {
                float dx = px - cx[i], dy = py - cy[i];
                float d = std::sqrt(dx * dx + dy * dy);
                if (d < 2.5f) { float h = 1.2f - d * 0.25f - 0.15f * dx - 0.15f * dy; r = 120 * h; g = 125 * h; b = 135 * h; }
            }
            // ржавчина
            float rust = Fbm(u, v, 5, 47) * (0.5f + 0.8f * v);
            if (rust > 0.55f) {
                float m = std::min(1.f, (rust - 0.55f) * 4.f);
                r = r * (1 - m) + 150 * m * k; g = g * (1 - m) + 80 * m * k; b = b * (1 - m) + 40 * m * k;
            }
            (void)n;
            im.setPixel(x, y, Rgb(r, g, b));
        }
    }
    return im;
}

sf::Image GenSecret() {
    const int S = 64;
    sf::Image im; im.create(S, S);
    for (int y = 0; y < S; y++) {
        for (int x = 0; x < S; x++) {
            float u = x / (float)S, v = y / (float)S;
            float n = Fbm(u, v, 6, 51);
            float k = 0.7f + 0.5f * n;
            float r = 38 * k, g = 22 * k, b = 66 * k;
            int px = x % 32, py = y % 32;
            float glow = 0.f;
            if (px < 2 || py < 2) glow = 0.5f;                                  // рамка плитки
            float dd = std::fabs(px - 16) + std::fabs(py - 16);                  // ромб-руна
            if (std::fabs(dd - 9) < 1.2f) glow = 1.f;
            if (std::fabs(px - 16) < 1.f && std::fabs(py - 16) < 4.f) glow = 0.9f;
            r += glow * 130; g += glow * 70; b += glow * 235;
            im.setPixel(x, y, Rgb(r, g, b));
        }
    }
    return im;
}

// ---------------- пол и потолок ----------------
sf::Image GenFloor() {
    const int S = 64;
    sf::Image im; im.create(S, S);
    for (int y = 0; y < S; y++) {
        for (int x = 0; x < S; x++) {
            float u = x / (float)S, v = y / (float)S;
            int tx = x / 32, ty = y / 32;
            float n = Fbm(u, v, 6, 61);
            float k = (0.7f + 0.55f * n) * (0.93f + 0.14f * Hash(x, y, 8)) * (0.88f + 0.24f * Hash(tx, ty, 17));
            float r = 100 * k, g = 94 * k, b = 90 * k;
            int px = x % 32, py = y % 32;
            if (px == 0 || py == 0) { r *= 0.35f; g *= 0.35f; b *= 0.35f; }
            else if (px == 1 || py == 1) { r *= 1.15f; g *= 1.15f; b *= 1.15f; }
            float crack = std::fabs(Fbm(u, v, 3, 71) - 0.5f);
            if (crack < 0.012f) { r *= 0.5f; g *= 0.5f; b *= 0.5f; }
            im.setPixel(x, y, Rgb(r, g, b));
        }
    }
    return im;
}

sf::Image GenCeiling() {
    const int S = 64;
    sf::Image im; im.create(S, S);
    for (int y = 0; y < S; y++) {
        for (int x = 0; x < S; x++) {
            float u = x / (float)S, v = y / (float)S;
            float n = Fbm(u, v, 5, 81);
            float k = (0.7f + 0.5f * n) * (0.94f + 0.12f * Hash(x, y, 10));
            float r = 62 * k, g = 64 * k, b = 72 * k;
            int px = x % 32, py = y % 32;
            if (px < 2 || py < 2) { r *= 0.4f; g *= 0.4f; b *= 0.45f; }
            // труба
            if (y > 26 && y < 36) {
                float t = (y - 26) / 10.f;
                float sh = 0.6f + 0.7f * std::sin(t * 3.14159f);
                r = 90 * sh * k; g = 82 * sh * k; b = 78 * sh * k;
                if (x % 32 < 2) { r *= 0.5f; g *= 0.5f; b *= 0.5f; }
            }
            im.setPixel(x, y, Rgb(r, g, b));
        }
    }
    return im;
}

sf::Image GenExitFloor() {
    const int S = 64;
    sf::Image im; im.create(S, S);
    for (int y = 0; y < S; y++) {
        for (int x = 0; x < S; x++) {
            float dx = x + 0.5f - 32.f, dy = y + 0.5f - 32.f;
            float d = std::sqrt(dx * dx + dy * dy);
            float n = 0.8f + 0.3f * Hash(x, y, 12);
            float r = 28 * n, g = 52 * n, b = 34 * n;
            float ring = 1.f - std::min(1.f, std::fabs(d - 22.f) / 3.f);
            float ring2 = 1.f - std::min(1.f, std::fabs(d - 12.f) / 2.f);
            float cross = (std::fabs(dx) < 2.f || std::fabs(dy) < 2.f) && d < 22.f ? 0.6f : 0.f;
            float glow = std::max({ ring, ring2 * 0.8f, cross });
            r += glow * 60; g += glow * 220; b += glow * 90;
            if (d > 28.f) { r *= 0.6f; g *= 0.6f; b *= 0.6f; }
            im.setPixel(x, y, Rgb(r, g, b));
        }
    }
    return im;
}

// ---------------- спрайты ----------------
sf::Image GenWalker() {
    sf::Image im; im.create(64, 96, sf::Color(0, 0, 0, 0));
    sf::Color skin(120, 160, 95), shirt(110, 50, 48), pants(55, 70, 105);
    FillEllipse(im, 24, 80, 7, 15, pants);
    FillEllipse(im, 40, 80, 7, 15, pants);
    FillEllipse(im, 32, 52, 16, 22, shirt);
    FillEllipse(im, 11, 50, 6, 15, skin);                       // руки вперёд
    FillEllipse(im, 53, 50, 6, 15, skin);
    FillEllipse(im, 11, 64, 5, 5, skin, 1.1f, 0.8f);
    FillEllipse(im, 53, 64, 5, 5, skin, 1.1f, 0.8f);
    FillEllipse(im, 32, 22, 12, 13, skin);                      // голова
    FillEllipse(im, 32, 31, 6, 3, sf::Color(40, 10, 10), 1.f, 1.f);
    FillEllipse(im, 27, 20, 3, 2.4f, sf::Color(255, 50, 25), 1.4f, 1.f);
    FillEllipse(im, 37, 20, 3, 2.4f, sf::Color(255, 50, 25), 1.4f, 1.f);
    FillRect(im, 28, 31, 29, 32, sf::Color(230, 225, 200));     // зубы
    FillRect(im, 33, 31, 34, 32, sf::Color(230, 225, 200));
    FillEllipse(im, 22, 44, 5, 5, sf::Color(150, 20, 20), 1.f, 0.8f);  // кровь
    Outline(im);
    return im;
}

sf::Image GenBrute() {
    sf::Image im; im.create(96, 110, sf::Color(0, 0, 0, 0));
    sf::Color skin(150, 95, 75), body(125, 55, 45);
    FillEllipse(im, 34, 96, 13, 14, sf::Color(70, 50, 60));
    FillEllipse(im, 62, 96, 13, 14, sf::Color(70, 50, 60));
    FillEllipse(im, 48, 62, 30, 34, body);
    FillEllipse(im, 13, 62, 11, 27, skin);
    FillEllipse(im, 83, 62, 11, 27, skin);
    FillEllipse(im, 13, 86, 10, 10, skin, 1.1f, 0.8f);
    FillEllipse(im, 83, 86, 10, 10, skin, 1.1f, 0.8f);
    FillEllipse(im, 48, 28, 14, 13, skin);
    FillTriangle(im, 36, 20, 28, 2, 42, 17, sf::Color(235, 225, 195));   // рога
    FillTriangle(im, 60, 20, 68, 2, 54, 17, sf::Color(235, 225, 195));
    FillEllipse(im, 42, 26, 3.2f, 2.6f, sf::Color(255, 225, 20), 1.5f, 1.f);
    FillEllipse(im, 54, 26, 3.2f, 2.6f, sf::Color(255, 225, 20), 1.5f, 1.f);
    FillEllipse(im, 48, 36, 8, 3, sf::Color(35, 8, 8), 1.f, 1.f);
    FillEllipse(im, 48, 70, 20, 18, sf::Color(100, 40, 35), 1.f, 0.7f); // живот
    Outline(im);
    return im;
}

sf::Image GenFlyer() {
    sf::Image im; im.create(64, 64, sf::Color(0, 0, 0, 0));
    sf::Color membrane(120, 45, 150), bodyC(80, 35, 100);
    FillTriangle(im, 27, 28, 1, 8, 3, 36, membrane);
    FillTriangle(im, 27, 34, 3, 36, 14, 54, membrane, 0.85f);
    FillTriangle(im, 37, 28, 63, 8, 61, 36, membrane);
    FillTriangle(im, 37, 34, 61, 36, 50, 54, membrane, 0.85f);
    FillEllipse(im, 32, 36, 11, 14, bodyC);
    FillEllipse(im, 32, 22, 10, 9, bodyC, 1.2f, 0.8f);
    FillTriangle(im, 25, 17, 22, 3, 30, 14, bodyC);                      // уши
    FillTriangle(im, 39, 17, 42, 3, 34, 14, bodyC);
    FillEllipse(im, 28, 21, 3, 2.6f, sf::Color(255, 235, 40), 1.5f, 1.f);
    FillEllipse(im, 36, 21, 3, 2.6f, sf::Color(255, 235, 40), 1.5f, 1.f);
    FillTriangle(im, 28, 27, 31, 27, 29.5f, 33, sf::Color(240, 240, 230)); // клыки
    FillTriangle(im, 33, 27, 36, 27, 34.5f, 33, sf::Color(240, 240, 230));
    Outline(im);
    return im;
}

sf::Image GenAmmo() {
    sf::Image im; im.create(48, 48, sf::Color(0, 0, 0, 0));
    FillRect(im, 6, 18, 41, 43, sf::Color(95, 105, 60));
    FillRect(im, 6, 18, 41, 21, sf::Color(130, 140, 85));
    FillRect(im, 6, 40, 41, 43, sf::Color(60, 66, 38));
    FillRect(im, 12, 26, 35, 36, sf::Color(235, 200, 40));
    for (int i = 0; i < 3; i++) {
        int cx = 17 + i * 7;
        FillRect(im, cx - 2, 27, cx + 2, 35, sf::Color(190, 40, 30));
        FillRect(im, cx - 2, 27, cx + 2, 29, sf::Color(210, 170, 60));
    }
    Outline(im);
    return im;
}

sf::Image GenHealth() {
    sf::Image im; im.create(48, 48, sf::Color(0, 0, 0, 0));
    FillRect(im, 6, 12, 41, 43, sf::Color(228, 228, 228));
    FillRect(im, 6, 12, 41, 15, sf::Color(255, 255, 255));
    FillRect(im, 6, 40, 41, 43, sf::Color(160, 160, 165));
    FillRect(im, 20, 18, 27, 37, sf::Color(205, 25, 25));
    FillRect(im, 14, 24, 33, 31, sf::Color(205, 25, 25));
    Outline(im);
    return im;
}

sf::Image GenEaster() {
    sf::Image im; im.create(48, 48, sf::Color(0, 0, 0, 0));
    for (int y = 0; y < 48; y++)
        for (int x = 0; x < 48; x++) {
            float dx = x + 0.5f - 24.f, dy = y + 0.5f - 25.f;
            float r = std::sqrt(dx * dx + dy * dy);
            float ang = std::atan2(dy, dx) + 1.5708f;
            float limit = 22.f * (0.42f + 0.58f * std::pow(std::fabs(std::cos(2.5f * ang)), 2.5f));
            if (r > limit) continue;
            float sh = 1.25f - 0.6f * (r / 22.f) - 0.2f * (dx / 22.f);
            float n = 0.92f + 0.16f * Hash(x, y, 14);
            im.setPixel(x, y, Rgb(255 * sh * n, 205 * sh * n, 50 * sh * n));
        }
    Outline(im);
    return im;
}

sf::Image GenLamp() {
    sf::Image im; im.create(32, 32, sf::Color(0, 0, 0, 0));
    for (int y = 0; y < 32; y++)
        for (int x = 0; x < 32; x++) {
            float dx = x + 0.5f - 16.f, dy = y + 0.5f - 16.f;
            float d = std::sqrt(dx * dx + dy * dy) / 15.f;
            if (d >= 1.f) continue;
            float a = std::pow(1.f - d, 1.6f);
            float core = std::max(0.f, 1.f - d * 3.f);
            im.setPixel(x, y, Rgb(255, 215 + core * 40, 150 + core * 105, a * 255.f));
        }
    return im;
}

// Загрузка из файла или генерация
void LoadOr(sf::Image& dst, const char* file, sf::Image (*gen)()) {
    if (dst.loadFromFile(std::string("Resources/") + file)) return;
    dst = gen();
}

} // namespace

const Assets& Assets::Get() {
    static Assets instance;
    return instance;
}

Assets::Assets() {
    LoadOr(wallBrick, "wall_brick.png", GenBrick);
    LoadOr(wallStone, "wall_stone.png", GenStone);
    LoadOr(wallMetal, "wall_metal.png", GenMetal);
    LoadOr(wallSecret, "wall_secret.png", GenSecret);
    LoadOr(floorTex, "floor.png", GenFloor);
    LoadOr(ceilTex, "ceiling.png", GenCeiling);
    LoadOr(exitFloorTex, "exit_floor.png", GenExitFloor);
    LoadOr(walkerImg, "enemy.png", GenWalker);
    LoadOr(bruteImg, "enemy_brute.png", GenBrute);
    LoadOr(flyerImg, "enemy_flyer.png", GenFlyer);
    LoadOr(ammoImg, "ammo.png", GenAmmo);
    LoadOr(healthImg, "health.png", GenHealth);
    LoadOr(easterImg, "easter.png", GenEaster);
    LoadOr(lampImg, "lamp.png", GenLamp);
}
