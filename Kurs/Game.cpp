#include "Game.h"
#include <iostream>
#include <cmath>
#include <algorithm>

Game::Game() : window(sf::VideoMode(SCREEN_WIDTH, SCREEN_HEIGHT), "RootEvil - Raycaster") {
    window.setFramerateLimit(60);

    int tempMap[MAP_HEIGHT][MAP_WIDTH] = {
        {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
        {1,0,0,0,0,1,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,1},
        {1,0,1,1,0,1,0,1,1,1,1,0,1,0,1,1,1,1,1,1,1,1,0,1},
        {1,0,1,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,1},
        {1,0,1,0,1,1,1,1,0,1,1,1,1,1,1,1,0,1,1,0,1,0,1,1},
        {1,0,0,0,1,0,0,0,0,0,0,0,0,0,0,1,0,0,1,0,1,0,0,1},
        {1,1,1,0,1,0,1,1,1,1,1,1,1,1,0,1,1,0,1,0,1,1,0,1},
        {1,0,0,0,1,0,1,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,1},
        {1,0,1,1,1,0,1,0,1,1,1,1,0,1,0,1,1,1,1,1,1,1,0,1},
        {1,0,0,0,0,0,1,0,1,0,0,0,0,0,0,1,0,0,0,0,0,0,0,1},
        {1,1,1,1,1,0,1,0,1,0,1,1,1,1,1,1,0,1,1,1,1,1,0,1},
        {1,0,0,0,0,0,1,0,1,0,0,0,0,0,0,0,0,1,0,0,0,1,0,1},
        {1,0,1,1,1,1,1,0,1,1,1,1,1,1,1,1,1,1,0,1,0,1,0,1},
        {1,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,1,0,1},
        {1,0,1,0,1,1,1,1,1,1,1,1,0,1,1,1,1,1,1,1,0,1,0,1},
        {1,0,0,0,1,0,0,0,0,0,0,1,0,1,0,0,0,0,0,0,0,1,0,1},
        {1,1,1,1,1,0,1,1,1,1,0,1,0,1,0,1,1,1,1,1,1,1,0,1},
        {1,0,0,0,0,0,1,0,0,1,0,0,0,1,0,1,0,0,0,0,0,0,0,1},
        {1,0,1,1,1,1,1,0,1,1,1,1,1,1,0,1,0,1,1,1,1,1,0,1},
        {1,0,1,0,0,0,0,0,1,0,0,0,0,0,0,1,0,0,0,0,0,1,0,1},
        {1,0,1,0,1,1,1,1,1,0,1,1,1,1,1,1,1,1,1,1,0,1,0,1},
        {1,0,0,0,1,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,1,0,1},
        {1,1,1,0,1,0,1,1,1,1,1,0,1,1,1,1,1,1,1,1,1,1,2,1},
        {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1}
    };

    for (int y = 0; y < MAP_HEIGHT; y++)
        for (int x = 0; x < MAP_WIDTH; x++)
            map[y][x] = tempMap[y][x];

    depthBuffer.resize(SCREEN_WIDTH);

    if (!font.loadFromFile("Resources/arial.ttf")) std::cout << "Error font!" << std::endl;

    hudText.setFont(font);
    hudText.setCharacterSize(24);
    hudText.setFillColor(sf::Color::White);
    hudText.setPosition(20.f, 20.f);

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
    healthBarBg.setPosition(20.f, 50.f);
    healthBarBg.setFillColor(sf::Color(50, 50, 50));

    healthBarFill.setSize(sf::Vector2f(200.f, 20.f));
    healthBarFill.setPosition(20.f, 50.f);
    healthBarFill.setFillColor(sf::Color::Red);

    // Первый враг недалеко от старта
    enemies.push_back(Enemy(4.5f, 2.5f));

    // Коробки строго по центру проходов
    pickups.push_back(Pickup(1.5f, 2.5f, PickupType::Ammo));
    pickups.push_back(Pickup(3.5f, 3.5f, PickupType::Health));
    pickups.push_back(Pickup(21.5f, 2.5f, PickupType::Ammo));
    pickups.push_back(Pickup(3.5f, 19.5f, PickupType::Ammo));
    pickups.push_back(Pickup(22.5f, 18.5f, PickupType::Ammo));
    pickups.push_back(Pickup(21.5f, 22.5f, PickupType::Health));
}

void Game::Run() {
    window.setMouseCursorVisible(false);
    sf::Mouse::setPosition(sf::Vector2i(SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2), window);

    while (window.isOpen()) {
        float dt = clock.restart().asSeconds();
        sf::Event event;
        while (window.pollEvent(event)) {
            if (event.type == sf::Event::Closed) window.close();

            if (currentState == GameState::Menu) {
                if (event.type == sf::Event::KeyPressed) {
                    if (event.key.code == sf::Keyboard::Up || event.key.code == sf::Keyboard::W) {
                        menuSelection--;
                        if (menuSelection < 0) menuSelection = 1;
                    }
                    if (event.key.code == sf::Keyboard::Down || event.key.code == sf::Keyboard::S) {
                        menuSelection++;
                        if (menuSelection > 1) menuSelection = 0;
                    }
                    if (event.key.code == sf::Keyboard::Enter) {
                        if (menuSelection == 0) {
                            currentState = GameState::Playing;
                            sf::Mouse::setPosition(sf::Vector2i(SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2), window);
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
                        if (pauseSelection < 0) pauseSelection = 1;
                    }
                    if (event.key.code == sf::Keyboard::Down || event.key.code == sf::Keyboard::S) {
                        pauseSelection++;
                        if (pauseSelection > 1) pauseSelection = 0;
                    }
                    if (event.key.code == sf::Keyboard::Enter) {
                        if (pauseSelection == 0) {
                            currentState = GameState::Playing;
                            window.setMouseCursorVisible(false);
                            sf::Mouse::setPosition(sf::Vector2i(SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2), window);
                        }
                        else {
                            currentState = GameState::Menu;
                            window.setMouseCursorVisible(true);
                        }
                    }
                    if (event.key.code == sf::Keyboard::Escape) {
                        currentState = GameState::Playing;
                        window.setMouseCursorVisible(false);
                        sf::Mouse::setPosition(sf::Vector2i(SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2), window);
                    }
                }
            }
            else if (currentState == GameState::GameOver) {
                if (event.type == sf::Event::KeyPressed) {
                    if (event.key.code == sf::Keyboard::Up || event.key.code == sf::Keyboard::Down ||
                        event.key.code == sf::Keyboard::W || event.key.code == sf::Keyboard::S) {
                        gameOverSelection = 1 - gameOverSelection;
                    }
                    if (event.key.code == sf::Keyboard::Enter) {
                        if (gameOverSelection == 0) {
                            player = Player();
                            score = 0;
                            isVictory = false;
                            triggeredZones.clear();
                            enemies.clear();
                            enemies.push_back(Enemy(4.5f, 2.5f));
                            for (auto& p : pickups) p.isCollected = false;
                            currentState = GameState::Playing;
                            window.setMouseCursorVisible(false);
                            sf::Mouse::setPosition(sf::Vector2i(SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2), window);
                        }
                        else {
                            currentState = GameState::Menu;
                            window.setMouseCursorVisible(true);
                            menuSelection = 0;
                        }
                    }
                }
            }
            else if (currentState == GameState::Playing) {
                if (event.type == sf::Event::KeyPressed && event.key.code == sf::Keyboard::Escape) {
                    currentState = GameState::Paused;
                    window.setMouseCursorVisible(true);
                    pauseSelection = 0;
                }

                if (event.type == sf::Event::MouseMoved) {
                    float mouseDeltaX = event.mouseMove.x - (SCREEN_WIDTH / 2.0f);
                    player.angle += mouseDeltaX * 0.002f;
                    sf::Mouse::setPosition(sf::Vector2i(SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2), window);
                }

                if (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left) {
                    if (player.canShoot && player.ammo > 0) {
                        player.Shoot();

                        for (auto& enemy : enemies) {
                            if (!enemy.isAlive) continue;

                            float dx = enemy.position.x - player.position.x;
                            float dy = enemy.position.y - player.position.y;
                            float angleToEnemy = std::atan2(dy, dx);
                            float angleDiff = angleToEnemy - player.angle;

                            while (angleDiff > 3.14159f) angleDiff -= 2.0f * 3.14159f;
                            while (angleDiff < -3.14159f) angleDiff += 2.0f * 3.14159f;

                            if (std::abs(angleDiff) < 0.15f) {
                                enemy.health -= SHOTGUN_DAMAGE;
                                enemy.hitTimer = 0.1f;

                                if (enemy.health <= 0) {
                                    enemy.isAlive = false;
                                    score += 100;
                                }
                                break;
                            }
                        }
                    }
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
            player.Update(dt, map);

            int px = (int)player.position.x;
            int py = (int)player.position.y;

            if (px >= 10 && px <= 14 && py >= 8 && py <= 12 && triggeredZones.find(1) == triggeredZones.end()) {
                triggeredZones.insert(1);
                enemies.push_back(Enemy(12.5f, 10.5f));
                enemies.push_back(Enemy(11.5f, 11.5f));
            }
            if (px >= 18 && px <= 22 && py >= 5 && py <= 9 && triggeredZones.find(2) == triggeredZones.end()) {
                triggeredZones.insert(2);
                enemies.push_back(Enemy(21.5f, 7.5f));
                enemies.push_back(Enemy(20.5f, 6.5f));
            }
            if (px >= 5 && px <= 10 && py >= 17 && py <= 21 && triggeredZones.find(3) == triggeredZones.end()) {
                triggeredZones.insert(3);
                enemies.push_back(Enemy(7.5f, 19.5f));
                enemies.push_back(Enemy(8.5f, 20.5f));
            }
            if (px >= 20 && px <= 23 && py >= 18 && py <= 22 && triggeredZones.find(4) == triggeredZones.end()) {
                triggeredZones.insert(4);
                enemies.push_back(Enemy(21.5f, 20.5f));
                enemies.push_back(Enemy(22.5f, 21.5f));
            }

            for (auto& p : pickups) {
                if (p.IsCollected(player.position)) {
                    if (p.type == PickupType::Ammo) {
                        player.ammo = std::min(player.ammo + 10, MAX_AMMO);
                    }
                    else {
                        player.health = std::min(player.health + 25.f, MAX_HEALTH);
                    }
                    p.isCollected = true;
                    score += 50;
                }
            }

            for (auto& enemy : enemies) {
                enemy.Update(dt, player.position, map); // Передаем карту

                float dx = enemy.position.x - player.position.x;
                float dy = enemy.position.y - player.position.y;
                float dist = std::sqrt(dx * dx + dy * dy);

                if (dist < 0.6f && enemy.isAlive) {
                    player.health -= 0.5f;
                }
            }

            if (player.health <= 0) {
                player.health = 0;
                isVictory = false;
                currentState = GameState::GameOver;
                window.setMouseCursorVisible(true);
                gameOverSelection = 0;
            }

            if (px >= 0 && px < MAP_WIDTH && py >= 0 && py < MAP_HEIGHT) {
                if (map[py][px] == 2) {
                    isVictory = true;
                    currentState = GameState::GameOver;
                    window.setMouseCursorVisible(true);
                    gameOverSelection = 0;
                }
            }

            CastRays();
            for (auto& enemy : enemies) enemy.Draw(window, player.position, player.angle, depthBuffer);
            for (auto& p : pickups) p.Draw(window, player.position, player.angle, depthBuffer);

            window.draw(player.weaponSprite);
            if (player.flashTimer > 0.f) window.draw(player.flashSprite);

            DrawHUD();
        }
        else if (currentState == GameState::Paused) {
            CastRays();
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

void Game::CastRays() {
    for (int x = 0; x < SCREEN_WIDTH; x++) {
        float rayAngle = player.angle - FOV / 2.f + (float)x / SCREEN_WIDTH * FOV;
        float rayDirX = cos(rayAngle);
        float rayDirY = sin(rayAngle);

        float rayX = player.position.x;
        float rayY = player.position.y;
        float distance = 0.f;
        float step = 0.02f;
        bool hitWall = false;

        while (!hitWall && distance < 20.f) {
            rayX += rayDirX * step;
            rayY += rayDirY * step;
            distance += step;

            int mapX = (int)rayX;
            int mapY = (int)rayY;

            if (mapX < 0 || mapX >= MAP_WIDTH || mapY < 0 || mapY >= MAP_HEIGHT) { hitWall = true; break; }
            if (map[mapY][mapX] == 1) hitWall = true;
        }

        distance *= cos(rayAngle - player.angle);
        if (distance < 0.1f) distance = 0.1f;

        depthBuffer[x] = distance;

        int wallHeight = (int)(SCREEN_HEIGHT / distance);
        if (wallHeight > SCREEN_HEIGHT) wallHeight = SCREEN_HEIGHT;
        int drawStart = SCREEN_HEIGHT / 2 - wallHeight / 2;

        int shade = 255 - (int)(distance * 12.f);
        if (shade < 40) shade = 40;
        if (shade > 255) shade = 255;

        sf::RectangleShape line(sf::Vector2f(1.f, (float)wallHeight));
        line.setPosition((float)x, (float)drawStart);
        line.setFillColor(sf::Color(shade, 0, 0));
        window.draw(line);
    }
}

void Game::DrawHUD() {
    float healthPercent = player.health / MAX_HEALTH;
    if (healthPercent < 0) healthPercent = 0;
    healthBarFill.setSize(sf::Vector2f(200.f * healthPercent, 20.f));

    hudText.setString("HP: " + std::to_string((int)player.health) +
        "   AMMO: " + std::to_string(player.ammo) +
        "   SCORE: " + std::to_string(score));
    window.draw(hudText);
    window.draw(healthBarBg);
    window.draw(healthBarFill);
}