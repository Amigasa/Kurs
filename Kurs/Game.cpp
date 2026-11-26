#include "Game.h"
#include <iostream>
#include <cmath>
#include <algorithm>

namespace {
sf::Vector2f CenterOfScreen() { return sf::Vector2f(SCREEN_WIDTH / 2.f, SCREEN_HEIGHT / 2.f); }
}

Game::Game() : window(sf::VideoMode(SCREEN_WIDTH, SCREEN_HEIGHT), "RootEvil - Raycaster"), rng(std::random_device{}()) {
    window.setFramerateLimit(60);

    // Кадр 3D-сцены: рисуем в маленький буфер и растягиваем на окно
    frameTex.create(RENDER_WIDTH, RENDER_HEIGHT);
    frameTex.setSmooth(false);
    frameSprite.setTexture(frameTex);
    frameSprite.setScale((float)RENDER_SCALE, (float)RENDER_SCALE);

    if (!font.loadFromFile("Resources/arial.ttf")) std::cout << "Error font!" << std::endl;

    hudText.setFont(font);
    hudText.setCharacterSize(24);
    hudText.setFillColor(sf::Color::White);
    hudText.setOutlineColor(sf::Color::Black);
    hudText.setOutlineThickness(2.f);
    hudText.setPosition(20.f, 20.f);

    messageText.setFont(font);
    messageText.setCharacterSize(30);
    messageText.setOutlineColor(sf::Color::Black);
    messageText.setOutlineThickness(2.f);

    if (!menuBgTexture.loadFromFile("Resources/menu_bg.png")) {
        std::cout << "Error menu_bg" << std::endl;
    }
    menuBgSprite.setTexture(menuBgTexture);
    sf::Vector2u bgSize = menuBgTexture.getSize();
    if (bgSize.x > 0 && bgSize.y > 0) {
        menuBgSprite.setScale((float)SCREEN_WIDTH / bgSize.x, (float)SCREEN_HEIGHT / bgSize.y);
    }

    darkOverlay.setSize(sf::Vector2f(SCREEN_WIDTH, SCREEN_HEIGHT));
    darkOverlay.setFillColor(sf::Color(0, 0, 0, 150));
    damageOverlay.setSize(sf::Vector2f(SCREEN_WIDTH, SCREEN_HEIGHT));
    damageOverlay.setFillColor(sf::Color(200, 0, 0, 0));

    auto centerText = [](sf::Text& text, float yOffset) {
        sf::FloatRect bounds = text.getLocalBounds();
        text.setOrigin(bounds.left + bounds.width / 2.0f, bounds.top + bounds.height / 2.0f);
        text.setPosition(SCREEN_WIDTH / 2.0f, SCREEN_HEIGHT / 2.0f + yOffset);
    };

    menuTitle.setFont(font);
    menuTitle.setCharacterSize(90);
    menuTitle.setFillColor(sf::Color::Red);
    menuTitle.setStyle(sf::Text::Bold);
    menuTitle.setString("ROOT EVIL");
    centerText(menuTitle, -180.f);

    menuHint.setFont(font);
    menuHint.setCharacterSize(36);
    menuHint.setFillColor(sf::Color::White);
    menuHint.setString("START GAME\nEXIT");
    centerText(menuHint, 20.f);

    pauseTitle.setFont(font);
    pauseTitle.setCharacterSize(80);
    pauseTitle.setFillColor(sf::Color::White);
    pauseTitle.setStyle(sf::Text::Bold);
    pauseTitle.setString("PAUSED");
    centerText(pauseTitle, -80.f);

    pauseHint.setFont(font);
    pauseHint.setCharacterSize(30);
    pauseHint.setFillColor(sf::Color::Yellow);
    pauseHint.setString("RESUME");
    centerText(pauseHint, 20.f);

    gameOverScoreText.setFont(font);
    gameOverScoreText.setCharacterSize(36);
    gameOverScoreText.setFillColor(sf::Color::White);
    centerText(gameOverScoreText, 100.f);

    healthBarBg.setSize(sf::Vector2f(200.f, 20.f));
    healthBarBg.setPosition(20.f, 56.f);
    healthBarBg.setFillColor(sf::Color(50, 50, 50));
    healthBarBg.setOutlineColor(sf::Color::Black);
    healthBarBg.setOutlineThickness(2.f);

    healthBarFill.setSize(sf::Vector2f(200.f, 20.f));
    healthBarFill.setPosition(20.f, 56.f);
    healthBarFill.setFillColor(sf::Color::Red);

    // прицел
    crossH.setSize(sf::Vector2f(14.f, 2.f));
    crossH.setOrigin(7.f, 1.f);
    crossH.setPosition(CenterOfScreen());
    crossH.setFillColor(sf::Color(255, 255, 255, 190));
    crossV.setSize(sf::Vector2f(2.f, 14.f));
    crossV.setOrigin(1.f, 7.f);
    crossV.setPosition(CenterOfScreen());
    crossV.setFillColor(sf::Color(255, 255, 255, 190));

    StartNewGame();
    audio.PlayMusic("menu");
}

// Новая игра: генерируем лабиринт, расставляем монстров и предметы
void Game::StartNewGame() {
    unsigned seed = FIXED_SEED ? FIXED_SEED : std::random_device{}();
    level.Generate(seed);
    std::cout << "Level seed: " << seed << std::endl;

    player = Player();
    player.position = level.playerStart;
    player.angle = level.IsWall(2, 1) ? PI_F / 2.f : 0.f;   // смотрим в сторону прохода

    enemies.clear();
    for (const auto& sp : level.enemySpawns) enemies.emplace_back(sp.x, sp.y, sp.type);
    pickups.clear();
    for (const auto& sp : level.pickupSpawns) pickups.emplace_back(sp.x, sp.y, sp.type);

    score = 0;
    isVictory = false;
    gameTime = 0.f;
    damageFlash = 0.f;
    messageTimer = 0.f;
    lastFlowX = lastFlowY = -1;
    explored.assign(MAP_WIDTH * MAP_HEIGHT, 0);
    prevReloading = false;
    emptyClickTimer = 0.f;
    audio.SetupAmbient(level);   // гул секретных комнат и выхода
}

void Game::ResetMouse() {
    sf::Mouse::setPosition(sf::Vector2i(SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2), window);
}

void Game::ShowMessage(const std::string& text, sf::Color color) {
    messageText.setString(text);
    messageText.setFillColor(color);
    sf::FloatRect b = messageText.getLocalBounds();
    messageText.setOrigin(b.left + b.width / 2.f, b.top + b.height / 2.f);
    messageText.setPosition(SCREEN_WIDTH / 2.f, SCREEN_HEIGHT / 2.f - 120.f);
    messageTimer = 2.0f;
}

void Game::UpdateExplored() {
    int px = (int)player.position.x, py = (int)player.position.y;
    for (int y = py - 3; y <= py + 3; y++) {
        for (int x = px - 3; x <= px + 3; x++) {
            if (x < 0 || y < 0 || x >= MAP_WIDTH || y >= MAP_HEIGHT) continue;
            if (explored[y * MAP_WIDTH + x]) continue;
            if (level.HasLineOfSight(player.position, sf::Vector2f(x + 0.5f, y + 0.5f)) ||
                (std::abs(x - px) <= 1 && std::abs(y - py) <= 1))
                explored[y * MAP_WIDTH + x] = 1;
        }
    }
}

void Game::Run() {
    window.setMouseCursorVisible(false);
    ResetMouse();

    while (window.isOpen()) {
        float dt = clock.restart().asSeconds();
        if (dt > 0.1f) dt = 0.1f;   // защита от больших скачков (перетаскивание окна и т.п.)

        sf::Event event;
        while (window.pollEvent(event)) {
            if (event.type == sf::Event::Closed) window.close();

            if (currentState == GameState::Menu) {
                if (event.type == sf::Event::KeyPressed) {
                    if (event.key.code == sf::Keyboard::Up || event.key.code == sf::Keyboard::W) {
                        menuSelection--;
                        audio.Play("menu_move");
                        if (menuSelection < 0) menuSelection = 1;
                    }
                    if (event.key.code == sf::Keyboard::Down || event.key.code == sf::Keyboard::S) {
                        menuSelection++;
                        audio.Play("menu_move");
                        if (menuSelection > 1) menuSelection = 0;
                    }
                    if (event.key.code == sf::Keyboard::Enter) {
                        if (menuSelection == 0) {
                            StartNewGame();
                            audio.Play("menu_select");
                            audio.PlayMusic("game");
                            currentState = GameState::Playing;
                            window.setMouseCursorVisible(false);
                            ResetMouse();
                        }
                        else {
                            window.close();
                        }
                    }
                }
            }
            else if (currentState == GameState::Paused) {
                if (event.type == sf::Event::KeyPressed) {
                    if (event.key.code == sf::Keyboard::Up || event.key.code == sf::Keyboard::W) {
                        pauseSelection--;
                        audio.Play("menu_move");
                        if (pauseSelection < 0) pauseSelection = 1;
                    }
                    if (event.key.code == sf::Keyboard::Down || event.key.code == sf::Keyboard::S) {
                        pauseSelection++;
                        audio.Play("menu_move");
                        if (pauseSelection > 1) pauseSelection = 0;
                    }
                    if (event.key.code == sf::Keyboard::Enter) {
                        if (pauseSelection == 0) {
                            audio.ResumeMusic();
                            audio.SetAmbientPaused(false);
                            currentState = GameState::Playing;
                            window.setMouseCursorVisible(false);
                            ResetMouse();
                        }
                        else {
                            audio.ClearAmbient();
                            audio.PlayMusic("menu");
                            currentState = GameState::Menu;
                            window.setMouseCursorVisible(true);
                        }
                    }
                    if (event.key.code == sf::Keyboard::Escape) {
                        audio.ResumeMusic();
                        audio.SetAmbientPaused(false);
                        currentState = GameState::Playing;
                        window.setMouseCursorVisible(false);
                        ResetMouse();
                    }
                }
            }
            else if (currentState == GameState::GameOver) {
                if (event.type == sf::Event::KeyPressed) {
                    if (event.key.code == sf::Keyboard::Up || event.key.code == sf::Keyboard::Down ||
                        event.key.code == sf::Keyboard::W || event.key.code == sf::Keyboard::S) {
                        gameOverSelection = 1 - gameOverSelection;
                        audio.Play("menu_move");
                    }
                    if (event.key.code == sf::Keyboard::Enter) {
                        if (gameOverSelection == 0) {
                            StartNewGame();
                            audio.Play("menu_select");
                            audio.PlayMusic("game");
                            currentState = GameState::Playing;
                            window.setMouseCursorVisible(false);
                            ResetMouse();
                        }
                        else {
                            currentState = GameState::Menu;
                            window.setMouseCursorVisible(true);
                            audio.PlayMusic("menu");
                            menuSelection = 0;
                        }
                    }
                }
            }
            else if (currentState == GameState::Playing) {
                if (event.type == sf::Event::KeyPressed) {
                    if (event.key.code == sf::Keyboard::Escape) {
                        audio.PauseMusic();
                        audio.SetAmbientPaused(true);
                        currentState = GameState::Paused;
                        window.setMouseCursorVisible(true);
                        pauseSelection = 0;
                    }
                    if (event.key.code == sf::Keyboard::M) showMinimap = !showMinimap;
                    if (event.key.code == sf::Keyboard::R) player.StartReload();
                }
            }
        }

        window.clear(sf::Color(30, 30, 30));

        if (currentState == GameState::Menu) {
            window.draw(menuBgSprite);
            window.draw(darkOverlay);
            window.draw(menuTitle);

            if (menuSelection == 0) {
                menuHint.setString("> START GAME <\n   EXIT   ");
                menuHint.setFillColor(sf::Color::Yellow);
            }
            else {
                menuHint.setString("   START GAME   \n> EXIT <");
                menuHint.setFillColor(sf::Color::White);
            }
            sf::FloatRect bounds = menuHint.getLocalBounds();
            menuHint.setOrigin(bounds.left + bounds.width / 2.0f, bounds.top + bounds.height / 2.0f);
            menuHint.setPosition(SCREEN_WIDTH / 2.0f, SCREEN_HEIGHT / 2.0f + 20.f);
            window.draw(menuHint);
        }
        else if (currentState == GameState::Playing) {
            UpdatePlaying(dt);
            // UpdatePlaying мог сменить состояние (смерть/победа) - рисуем мир в любом случае
            RenderWorld();
            window.draw(frameSprite);
            window.draw(player.weaponSprite);
            if (player.flashTimer > 0.f) window.draw(player.flashSprite);
            DrawHUD();
            if (showMinimap) DrawMinimap();
        }
        else if (currentState == GameState::Paused) {
            window.draw(frameSprite);          // последний кадр мира
            window.draw(player.weaponSprite);
            darkOverlay.setFillColor(sf::Color(0, 0, 0, 180));
            window.draw(darkOverlay);
            window.draw(pauseTitle);

            if (pauseSelection == 0) {
                pauseHint.setString("> RESUME <\n  EXIT  ");
                pauseHint.setFillColor(sf::Color::Yellow);
            }
            else {
                pauseHint.setString("  RESUME  \n> EXIT <");
                pauseHint.setFillColor(sf::Color::White);
            }
            sf::FloatRect b = pauseHint.getLocalBounds();
            pauseHint.setOrigin(b.left + b.width / 2.0f, b.top + b.height / 2.0f);
            pauseHint.setPosition(SCREEN_WIDTH / 2.0f, SCREEN_HEIGHT / 2.0f + 20.f);
            window.draw(pauseHint);
        }
        else if (currentState == GameState::GameOver) {
            window.draw(menuBgSprite);
            darkOverlay.setFillColor(isVictory ? sf::Color(0, 50, 0, 200) : sf::Color(50, 0, 0, 200));
            window.draw(darkOverlay);

            if (isVictory) {
                menuTitle.setString("VICTORY!");
                menuTitle.setFillColor(sf::Color::Green);
            }
            else {
                menuTitle.setString("YOU DIED");
                menuTitle.setFillColor(sf::Color::Red);
            }
            {
                sf::FloatRect tb = menuTitle.getLocalBounds();
                menuTitle.setOrigin(tb.left + tb.width / 2.0f, tb.top + tb.height / 2.0f);
                menuTitle.setPosition(SCREEN_WIDTH / 2.0f, SCREEN_HEIGHT / 2.0f - 180.f);
            }

            gameOverScoreText.setString("Your score: " + std::to_string(score));
            sf::FloatRect scoreBounds = gameOverScoreText.getLocalBounds();
            gameOverScoreText.setOrigin(scoreBounds.left + scoreBounds.width / 2.0f, scoreBounds.top + scoreBounds.height / 2.0f);
            gameOverScoreText.setPosition(SCREEN_WIDTH / 2.0f, SCREEN_HEIGHT / 2.0f + 100.f);

            if (gameOverSelection == 0) {
                menuHint.setString("> RESTART <\n  MAIN MENU  ");
                menuHint.setFillColor(sf::Color::Yellow);
            }
            else {
                menuHint.setString("  RESTART  \n> MAIN MENU <");
                menuHint.setFillColor(sf::Color::White);
            }
            sf::FloatRect bounds = menuHint.getLocalBounds();
            menuHint.setOrigin(bounds.left + bounds.width / 2.0f, bounds.top + bounds.height / 2.0f);
            menuHint.setPosition(SCREEN_WIDTH / 2.0f, SCREEN_HEIGHT / 2.0f + 20.f);

            window.draw(menuTitle);
            window.draw(gameOverScoreText);
            window.draw(menuHint);
        }

        window.display();
    }
}

// =====================================================================
//                         ИГРОВАЯ ЛОГИКА
// =====================================================================
void Game::UpdatePlaying(float dt) {
    gameTime += dt;
    if (damageFlash > 0.f) damageFlash = std::max(0.f, damageFlash - dt * 1.8f);
    if (messageTimer > 0.f) messageTimer -= dt;
    if (emptyClickTimer > 0.f) emptyClickTimer -= dt;

    // --- Мышь: поворот и наклон взгляда ---
    if (window.hasFocus()) {
        sf::Vector2i m = sf::Mouse::getPosition(window);
        float dx = (float)(m.x - SCREEN_WIDTH / 2);
        float dy = (float)(m.y - SCREEN_HEIGHT / 2);
        if (dx != 0.f || dy != 0.f) {
            player.Look(dx * MOUSE_SENS_X, -dy * MOUSE_SENS_Y);
            ResetMouse();
        }
    }

    player.Update(dt, level);
    audio.SetListener(player.position, player.angle);
    if (player.reloading && !prevReloading) audio.Play("shotgun_reload");   // и авто-, и ручная перезарядка
    prevReloading = player.reloading;

    // --- Стрельба (можно зажимать кнопку) ---
    bool wantFire = window.hasFocus() && sf::Mouse::isButtonPressed(sf::Mouse::Left);
    if (wantFire && player.CanFire()) {
        FireShotgun();
    }
    else if (wantFire && !player.reloading && player.magAmmo == 0 && player.ammo == 0 && emptyClickTimer <= 0.f) {
        audio.Play("shotgun_empty");   // патронов совсем нет
        emptyClickTimer = 0.5f;
    }

    // --- Поле расстояний для поиска пути монстрами ---
    int px = (int)player.position.x, py = (int)player.position.y;
    if (px != lastFlowX || py != lastFlowY) {
        flow.Build(level, px, py);
        lastFlowX = px; lastFlowY = py;
    }

    // --- Монстры ---
    float damage = 0.f;
    for (auto& e : enemies) {
        bool wasIdle = e.IsIdle();
        damage += e.Update(dt, player.position, level, flow);
        if (wasIdle && !e.IsIdle()) audio.PlayAt("enemy_alert", e.position);   // монстр заметил игрока
    }

    // монстры не должны слипаться в одну кучу
    for (size_t i = 0; i < enemies.size(); i++) {
        if (!enemies[i].CanBeHit()) continue;
        for (size_t j = i + 1; j < enemies.size(); j++) {
            if (!enemies[j].CanBeHit()) continue;
            float dx = enemies[j].position.x - enemies[i].position.x;
            float dy = enemies[j].position.y - enemies[i].position.y;
            float d2 = dx * dx + dy * dy;
            if (d2 > 0.0001f && d2 < 0.45f * 0.45f) {
                float d = std::sqrt(d2);
                float push = (0.45f - d) * 0.5f * std::min(1.f, dt * 8.f);
                float ox = dx / d * push, oy = dy / d * push;
                if (level.CanStand(enemies[i].position.x - ox, enemies[i].position.y - oy, 0.2f)) {
                    enemies[i].position.x -= ox; enemies[i].position.y -= oy;
                }
                if (level.CanStand(enemies[j].position.x + ox, enemies[j].position.y + oy, 0.2f)) {
                    enemies[j].position.x += ox; enemies[j].position.y += oy;
                }
            }
        }
    }
    enemies.erase(std::remove_if(enemies.begin(), enemies.end(), [](const Enemy& e) { return e.IsRemovable(); }), enemies.end());

    if (damage > 0.f) {
        player.health -= damage;
        damageFlash = std::min(1.f, damageFlash + 0.5f);
        audio.Play("player_hurt" + std::to_string(1 + (int)(rng() % 3)));
    }

    // --- Предметы: подбираем только если реально нужны ---
    for (auto& p : pickups) {
        if (!p.IsTouching(player.position)) continue;
        if (p.type == PickupType::Ammo) {
            if (player.ammo >= MAX_AMMO) continue;
            player.ammo = std::min(player.ammo + AMMO_PICKUP_AMOUNT, MAX_AMMO);
            audio.Play("pickup_ammo");
            ShowMessage("+" + std::to_string(AMMO_PICKUP_AMOUNT) + " AMMO", sf::Color(255, 220, 80));
            score += 50;
        }
        else if (p.type == PickupType::Health) {
            if (player.health >= MAX_HEALTH) continue;
            player.health = std::min(player.health + HEALTH_PICKUP_AMOUNT, MAX_HEALTH);
            audio.Play("pickup_health");
            ShowMessage("+" + std::to_string((int)HEALTH_PICKUP_AMOUNT) + " HP", sf::Color(120, 255, 120));
            score += 50;
        }
        else {
            audio.Play("pickup_star");
            ShowMessage("SECRET FOUND!  +500", sf::Color(255, 120, 255));
            score += 500;
        }
        p.isCollected = true;
    }
    pickups.erase(std::remove_if(pickups.begin(), pickups.end(), [](const Pickup& p) { return p.isCollected; }), pickups.end());

    UpdateExplored();

    // --- Конец игры ---
    if (player.health <= 0) {
        player.health = 0;
        isVictory = false;
        audio.StopMusic();
        audio.ClearAmbient();
        audio.Play("player_death");
        currentState = GameState::GameOver;
        window.setMouseCursorVisible(true);
        gameOverSelection = 0;
    }
    else if (level.Tile(px, py) == TILE_EXIT) {
        isVictory = true;
        score += 1000;
        audio.StopMusic();
        audio.ClearAmbient();
        audio.Play("victory");
        currentState = GameState::GameOver;
        window.setMouseCursorVisible(true);
        gameOverSelection = 0;
    }
}

// Выстрел дробовика: несколько дробинок с разбросом, каждая проверяется
// по стенам, горизонтали И высоте (поэтому летающих можно сбить, только целясь вверх)
void Game::FireShotgun() {
    player.Shoot();
    audio.Play("shotgun_fire");

    // Шум выстрела будит монстров поблизости (по длине пути, а не по прямой)
    int alerts = 0;
    for (auto& e : enemies) {
        if (!e.IsIdle()) continue;
        int d = flow.Dist((int)e.position.x, (int)e.position.y);
        if (d >= 0 && d <= 16) {
            e.Wake();
            if (alerts++ < 2) audio.PlayAt("enemy_alert", e.position, 70.f);   // не больше 2 рыков за выстрел
        }
    }

    // Высота луча над полом на расстоянии d: 0.5 + slope * d (глаза игрока на высоте 0.5)
    const float slope = player.pitch * RENDER_HEIGHT / ProjectionScale();
    std::uniform_real_distribution<float> rnd(-1.f, 1.f);

    for (int i = 0; i < SHOTGUN_PELLETS; i++) {
        float yaw = player.angle + rnd(rng) * SHOTGUN_SPREAD;
        float s = slope + rnd(rng) * SHOTGUN_SPREAD * 0.8f;
        float rdx = std::cos(yaw), rdy = std::sin(yaw);
        float wallDist = level.CastRay(player.position.x, player.position.y, rdx, rdy, SHOTGUN_RANGE);

        Enemy* best = nullptr;
        float bestAlong = wallDist;
        for (auto& e : enemies) {
            if (!e.CanBeHit()) continue;
            float ex = e.position.x - player.position.x, ey = e.position.y - player.position.y;
            float along = ex * rdx + ey * rdy;
            if (along < 0.15f || along >= bestAlong) continue;
            float perp = std::fabs(ex * rdy - ey * rdx);
            if (perp > e.HitRadius()) continue;
            float h = 0.5f + s * along;
            if (h < e.ZBottom() - 0.03f || h > e.ZTop() + 0.03f) continue;
            best = &e;
            bestAlong = along;
        }
        if (best) {
            float dmg = SHOTGUN_PELLET_DAMAGE * (1.f - 0.55f * bestAlong / SHOTGUN_RANGE);
            if (best->TakeDamage(dmg)) {
                score += best->ScoreValue();
                audio.PlayAt("enemy_death", best->position);
            }
        }
    }
}

// =====================================================================
//                         ОТРИСОВКА
// =====================================================================
void Game::RenderWorld() {
    Camera cam;
    cam.x = player.position.x; cam.y = player.position.y;
    cam.angle = player.angle;
    cam.pitch = player.pitch;
    cam.bob = player.ViewBob();

    const Assets& assets = Assets::Get();
    spriteList.clear();
    for (const auto& e : enemies) {
        if (e.state == EnemyState::Dead) continue;
        spriteList.push_back(e.MakeSprite());
    }
    for (const auto& p : pickups) spriteList.push_back(p.MakeSprite(gameTime));
    for (const auto& l : level.lights) {
        if (!l.visible) continue;
        SpriteDraw s;
        s.x = l.x; s.y = l.y;
        s.zBottom = 0.76f; s.zTop = 0.96f; s.width = 0.2f;
        s.image = &assets.lampImg;
        s.tintR = l.r; s.tintG = l.g; s.tintB = l.b;
        s.fullbright = true; s.additive = true;
        spriteList.push_back(s);
    }

    float lantern = 1.f + (player.flashTimer > 0.f ? 2.2f * (player.flashTimer / 0.1f) : 0.f);
    renderer.Render(cam, level, spriteList, gameTime, lantern);
    frameTex.update(renderer.Pixels());
}

void Game::DrawHUD() {
    // красная вспышка при уроне + пульсация при низком здоровье
    float alpha = damageFlash * 140.f;
    if (player.health < 30.f) alpha += 35.f * (0.5f + 0.5f * std::sin(gameTime * 6.f));
    if (alpha > 1.f) {
        damageOverlay.setFillColor(sf::Color(200, 0, 0, (sf::Uint8)std::min(200.f, alpha)));
        window.draw(damageOverlay);
    }

    window.draw(crossH);
    window.draw(crossV);

    float healthPercent = player.health / MAX_HEALTH;
    if (healthPercent < 0) healthPercent = 0;
    healthBarFill.setSize(sf::Vector2f(200.f * healthPercent, 20.f));
    healthBarFill.setFillColor(healthPercent > 0.5f ? sf::Color(60, 200, 60) : (healthPercent > 0.25f ? sf::Color(230, 180, 30) : sf::Color(220, 40, 40)));

    hudText.setFillColor(player.ammo + player.magAmmo <= 5 ? sf::Color(255, 120, 90) : sf::Color::White);
    hudText.setString("HP: " + std::to_string((int)std::ceil(player.health)) +
        "   AMMO: " + std::to_string(player.magAmmo) + " / " + std::to_string(player.ammo) +
        (player.reloading ? "  RELOADING..." : "") +
        "   SCORE: " + std::to_string(score));
    window.draw(hudText);
    window.draw(healthBarBg);
    window.draw(healthBarFill);

    if (messageTimer > 0.f) {
        sf::Color c = messageText.getFillColor();
        c.a = (sf::Uint8)(255.f * std::min(1.f, messageTimer));
        messageText.setFillColor(c);
        window.draw(messageText);
    }
    if (player.ammo == 0 && player.magAmmo == 0) {
        // подсказка: патроны кончились
        messageText.setString("NO AMMO!");
        messageText.setFillColor(sf::Color(255, 90, 60));
        sf::FloatRect b = messageText.getLocalBounds();
        messageText.setOrigin(b.left + b.width / 2.f, b.top + b.height / 2.f);
        messageText.setPosition(SCREEN_WIDTH / 2.f, SCREEN_HEIGHT / 2.f + 80.f);
        window.draw(messageText);
    }
}

// Миникарта (клавиша M): показывает только уже увиденные клетки
void Game::DrawMinimap() {
    const float cell = 5.f;
    const float ox = SCREEN_WIDTH - MAP_WIDTH * cell - 16.f, oy = 16.f;

    sf::RectangleShape bg(sf::Vector2f(MAP_WIDTH * cell + 8.f, MAP_HEIGHT * cell + 8.f));
    bg.setPosition(ox - 4.f, oy - 4.f);
    bg.setFillColor(sf::Color(0, 0, 0, 150));
    window.draw(bg);

    sf::VertexArray quads(sf::Quads);
    for (int y = 0; y < MAP_HEIGHT; y++) {
        for (int x = 0; x < MAP_WIDTH; x++) {
            if (!explored[y * MAP_WIDTH + x]) continue;
            int t = level.Tile(x, y);
            sf::Color c = t == TILE_EXIT ? sf::Color(60, 255, 100) : (Level::IsWallTile(t) ? sf::Color(90, 90, 110) : sf::Color(170, 160, 140));
            float x0 = ox + x * cell, y0 = oy + y * cell;
            quads.append(sf::Vertex(sf::Vector2f(x0, y0), c));
            quads.append(sf::Vertex(sf::Vector2f(x0 + cell, y0), c));
            quads.append(sf::Vertex(sf::Vector2f(x0 + cell, y0 + cell), c));
            quads.append(sf::Vertex(sf::Vector2f(x0, y0 + cell), c));
        }
    }
    window.draw(quads);

    // игрок: точка + направление
    float pxs = ox + player.position.x * cell, pys = oy + player.position.y * cell;
    sf::CircleShape dot(2.5f);
    dot.setOrigin(2.5f, 2.5f);
    dot.setPosition(pxs, pys);
    dot.setFillColor(sf::Color::Yellow);
    window.draw(dot);
    sf::Vertex line[] = {
        sf::Vertex(sf::Vector2f(pxs, pys), sf::Color::Yellow),
        sf::Vertex(sf::Vector2f(pxs + std::cos(player.angle) * 8.f, pys + std::sin(player.angle) * 8.f), sf::Color::Yellow)
    };
    window.draw(line, 2, sf::Lines);
}
