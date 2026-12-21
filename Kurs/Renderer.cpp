#include "Renderer.h"
#include "Assets.h"
#include <cmath>
#include <algorithm>

namespace {
    // Ambient - слабый общий свет, чтобы углы не были абсолютно чёрными
    const float AMB_R = 0.045f, AMB_G = 0.045f, AMB_B = 0.065f;
    // Цвет фонаря игрока (тёплый)
    const float LAN_R = 1.0f, LAN_G = 0.92f, LAN_B = 0.80f;

    // Пресеты качества: размер кадра (16:9), дальность прорисовки, шаг освещения пола
    struct Preset { int w, h; float viewDist; int lightStride; };
    const Preset PRESETS[3] = {
        { 320, 180, 14.f, 4 },   // LOW
        { 512, 288, 24.f, 1 },   // MEDIUM
        { 1024, 576, 24.f, 1 },  // HIGH
    };

    inline float LanternFalloff(float lantern, float depth) {
        return lantern * 0.9f / (1.f + 0.3f * depth * depth);
    }

    inline std::uint8_t ToByte(float v) {
        return (std::uint8_t)(v < 0.f ? 0.f : (v > 255.f ? 255.f : v));
    }
}

Renderer::Tex Renderer::MakeTex(const sf::Image& img) {
    return { img.getPixelsPtr(), (int)img.getSize().x, (int)img.getSize().y };
}

Renderer::Renderer() {
    const Assets& a = Assets::Get();
    walls[0] = MakeTex(a.wallBrick);
    walls[1] = MakeTex(a.wallStone);
    walls[2] = MakeTex(a.wallMetal);
    walls[3] = MakeTex(a.wallSecret);
    floorT = MakeTex(a.floorTex);
    ceilT = MakeTex(a.ceilTex);
    exitT = MakeTex(a.exitFloorTex);
    SetQuality(QUALITY_MEDIUM);
}

void Renderer::SetQuality(int quality) {
    quality = std::max(0, std::min(2, quality));
    const Preset& p = PRESETS[quality];
    renderW = p.w;
    renderH = p.h;
    viewDist = p.viewDist;
    lightStride = p.lightStride;
    frame.assign((size_t)renderW * renderH * 4, 0);
    zbuf.assign(renderW, viewDist);
}

void Renderer::Render(const Camera& cam, const Level& level, std::vector<SpriteDraw>& sprites,
    float time, float lantern) {
    const int W = renderW, H = renderH;
    const float dirX = std::cos(cam.angle), dirY = std::sin(cam.angle);
    const float planeLen = std::tan(FOV * 0.5f);
    const float planeX = -dirY * planeLen, planeY = dirX * planeLen;
    const float proj = (W * 0.5f) / planeLen;
    const float bobPx = cam.bob * W / 512.f; // покачивание не зависит от качества
    const float horizon = H * 0.5f + cam.pitch * H + bobPx;
    const float flicker = 0.93f + 0.07f * std::sin(time * 11.f) * std::sin(time * 5.3f + 1.f);
    const float exitPulse = 0.6f + 0.4f * std::sin(time * 3.f);
    const int strideMask = lightStride - 1; // lightStride - степень двойки

    // ПОЛ И ПОТОЛОК
    for (int y = 0; y < H; y++) {
        std::uint8_t* row = &frame[(size_t)y * W * 4];
        float dy = y + 0.5f - horizon;
        if (std::fabs(dy) < 0.5f) {
            for (int x = 0; x < W; x++) { row[x * 4] = 0; row[x * 4 + 1] = 0; row[x * 4 + 2] = 0; row[x * 4 + 3] = 255; }
            continue;
        }
        bool isFloor = dy > 0.f;
        float rowDist = 0.5f * proj / std::fabs(dy);
        if (rowDist > viewDist) {
            for (int x = 0; x < W; x++) { row[x * 4] = 0; row[x * 4 + 1] = 0; row[x * 4 + 2] = 0; row[x * 4 + 3] = 255; }
            continue;
        }
        float lant = LanternFalloff(lantern, rowDist);
        float stepX = rowDist * 2.f * planeX / W, stepY = rowDist * 2.f * planeY / W;
        float fx = cam.x + rowDist * (dirX - planeX) + stepX * 0.5f;
        float fy = cam.y + rowDist * (dirY - planeY) + stepY * 0.5f;

        float baseR = 0.f, baseG = 0.f, baseB = 0.f;
        for (int x = 0; x < W; x++, fx += stepX, fy += stepY) {
            int cx = (int)std::floor(fx), cy = (int)std::floor(fy);
            bool exitTile = isFloor && level.Tile(cx, cy) == TILE_EXIT;
            const Tex& T = isFloor ? (exitTile ? exitT : floorT) : ceilT;
            int tx = (int)((fx - cx) * T.w), ty = (int)((fy - cy) * T.h);
            if (tx >= T.w) tx = T.w - 1;
            if (ty >= T.h) ty = T.h - 1;
            const std::uint8_t* p = T.px + ((size_t)ty * T.w + tx) * 4;

            // освещение берём не в каждом пикселе (на низком качестве - реже)
            if ((x & strideMask) == 0) {
                const float* lm = level.LightAt(fx, fy);
                baseR = AMB_R + lant * LAN_R + lm[0] * flicker;
                baseG = AMB_G + lant * LAN_G + lm[1] * flicker;
                baseB = AMB_B + lant * LAN_B + lm[2] * flicker;
            }
            float lr = baseR, lg = baseG, lb = baseB;
            if (exitTile) { lr += 0.15f * exitPulse; lg += 0.9f * exitPulse; lb += 0.3f * exitPulse; }
            row[x * 4 + 0] = ToByte(p[0] * lr);
            row[x * 4 + 1] = ToByte(p[1] * lg);
            row[x * 4 + 2] = ToByte(p[2] * lb);
            row[x * 4 + 3] = 255;
        }
    }

    // СТЕНЫ (DDA)
    for (int x = 0; x < W; x++) {
        float camX = 2.f * (x + 0.5f) / W - 1.f;
        float rdx = dirX + planeX * camX, rdy = dirY + planeY * camX;
        int mapX = (int)std::floor(cam.x), mapY = (int)std::floor(cam.y);
        float ddx = (rdx == 0.f) ? 1e30f : std::fabs(1.f / rdx);
        float ddy = (rdy == 0.f) ? 1e30f : std::fabs(1.f / rdy);
        int stepX, stepY;
        float sdx, sdy;
        if (rdx < 0) { stepX = -1; sdx = (cam.x - mapX) * ddx; }
        else { stepX = 1; sdx = (mapX + 1.f - cam.x) * ddx; }
        if (rdy < 0) { stepY = -1; sdy = (cam.y - mapY) * ddy; }
        else { stepY = 1; sdy = (mapY + 1.f - cam.y) * ddy; }

        int side = 0, hitTile = TILE_BRICK;
        bool hit = false;
        for (int guard = 0; guard < 80 && !hit; guard++) {
            if (sdx < sdy) { sdx += ddx; mapX += stepX; side = 0; }
            else { sdy += ddy; mapY += stepY; side = 1; }
            int t = level.Tile(mapX, mapY);
            if (Level::IsWallTile(t)) { hit = true; hitTile = t; }
        }
        float perp = side == 0 ? (sdx - ddx) : (sdy - ddy);
        if (!hit) perp = viewDist;
        if (perp < 0.05f) perp = 0.05f;
        zbuf[x] = perp;
        if (perp >= viewDist) continue;

        float lineH = proj / perp;
        float topF = horizon - lineH * 0.5f;
        float botF = horizon + lineH * 0.5f;
        int y0 = std::max(0, (int)std::ceil(topF));
        int y1 = std::min(H - 1, (int)std::floor(botF));
        if (y1 < y0) continue;

        float wallX = side == 0 ? cam.y + perp * rdy : cam.x + perp * rdx;
        wallX -= std::floor(wallX);

        int wi = hitTile == TILE_BRICK ? 0 : hitTile == TILE_STONE ? 1 : hitTile == TILE_METAL ? 2 : 3;
        const Tex& T = walls[wi];
        int texX = (int)(wallX * T.w);
        if ((side == 0 && rdx > 0) || (side == 1 && rdy < 0)) texX = T.w - 1 - texX;
        texX = std::max(0, std::min(T.w - 1, texX));

        // освещение берём чуть впереди стены (в свободной клетке)
        float hx = cam.x + rdx * perp, hy = cam.y + rdy * perp;
        if (side == 0) hx -= (rdx > 0 ? 1.f : -1.f) * 0.1f; else hy -= (rdy > 0 ? 1.f : -1.f) * 0.1f;
        const float* lm = level.LightAt(hx, hy);
        float lant = LanternFalloff(lantern, perp);
        float sideShade = side == 1 ? 0.78f : 1.f;
        float lr = (AMB_R + lant * LAN_R + lm[0] * flicker) * sideShade;
        float lg = (AMB_G + lant * LAN_G + lm[1] * flicker) * sideShade;
        float lb = (AMB_B + lant * LAN_B + lm[2] * flicker) * sideShade;

        float step = (float)T.h / lineH;
        float texPos = (y0 - topF) * step;
        for (int y = y0; y <= y1; y++, texPos += step) {
            int ty = (int)texPos;
            if (ty >= T.h) ty = T.h - 1;
            const std::uint8_t* p = T.px + ((size_t)ty * T.w + texX) * 4;
            std::uint8_t* o = &frame[((size_t)y * W + x) * 4];
            o[0] = ToByte(p[0] * lr);
            o[1] = ToByte(p[1] * lg);
            o[2] = ToByte(p[2] * lb);
            o[3] = 255;
        }
    }

    // СПРАЙТЫ
    auto dist2 = [&](const SpriteDraw& s) {
        float dx = s.x - cam.x, dy = s.y - cam.y;
        return dx * dx + dy * dy;
        };
    std::sort(sprites.begin(), sprites.end(), [&](const SpriteDraw& a, const SpriteDraw& b) { return dist2(a) > dist2(b); });

    const float invDet = 1.f / (planeX * dirY - dirX * planeY);
    for (const SpriteDraw& s : sprites) {
        if (!s.image) continue;
        float rx = s.x - cam.x, ry = s.y - cam.y;
        float tx = invDet * (dirY * rx - dirX * ry);
        float ty = invDet * (-planeY * rx + planeX * ry); // глубина
        if (ty < 0.1f || ty > viewDist) continue;

        float scale = proj / ty;
        float screenX = W * 0.5f + tx * scale;
        float wPx = s.width * scale;
        float top = horizon + (0.5f - s.zTop) * scale;
        float bot = horizon + (0.5f - s.zBottom) * scale;
        float hPx = bot - top;
        if (wPx < 1.f || hPx < 1.f) continue;
        float left = screenX - wPx * 0.5f;

        int xs = std::max(0, (int)std::floor(left));
        int xe = std::min(W - 1, (int)std::ceil(left + wPx) - 1);
        int ys = std::max(0, (int)std::floor(top));
        int ye = std::min(H - 1, (int)std::ceil(bot) - 1);
        if (xs > xe || ys > ye) continue;

        float lr = 1.f, lg = 1.f, lb = 1.f;
        if (!s.fullbright) {
            const float* lm = level.LightAt(s.x, s.y);
            float lant = LanternFalloff(lantern, ty);
            lr = AMB_R + lant * LAN_R + lm[0] * flicker;
            lg = AMB_G + lant * LAN_G + lm[1] * flicker;
            lb = AMB_B + lant * LAN_B + lm[2] * flicker;
        }
        lr *= s.tintR; lg *= s.tintG; lb *= s.tintB;

        const std::uint8_t* img = s.image->getPixelsPtr();
        int iw = (int)s.image->getSize().x, ih = (int)s.image->getSize().y;

        for (int x = xs; x <= xe; x++) {
            if (ty >= zbuf[x]) continue;
            int texX = (int)((x + 0.5f - left) / wPx * iw);
            texX = std::max(0, std::min(iw - 1, texX));
            for (int y = ys; y <= ye; y++) {
                int texY = (int)((y + 0.5f - top) / hPx * ih);
                texY = std::max(0, std::min(ih - 1, texY));
                const std::uint8_t* p = img + ((size_t)texY * iw + texX) * 4;
                int a = p[3];
                if (a < 8) continue;
                std::uint8_t* o = &frame[((size_t)y * W + x) * 4];
                float cr = p[0] * lr, cg = p[1] * lg, cb = p[2] * lb;
                if (s.additive) {
                    float k = a / 255.f;
                    o[0] = ToByte(o[0] + cr * k);
                    o[1] = ToByte(o[1] + cg * k);
                    o[2] = ToByte(o[2] + cb * k);
                }
                else {
                    float k = a / 255.f;
                    o[0] = ToByte(cr * k + o[0] * (1.f - k));
                    o[1] = ToByte(cg * k + o[1] * (1.f - k));
                    o[2] = ToByte(cb * k + o[2] * (1.f - k));
                }
            }
        }
    }
}