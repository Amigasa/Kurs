#include "Game.h"
#include <iostream>
#include <cmath>
#include <algorithm>

namespace {
    sf::Vector2f CenterOfScreen() { return sf::Vector2f(SCREEN_WIDTH / 2.f, SCREEN_HEIGHT / 2.f); }

    // "60%"
    std::string VolumeBar(float v) {
        return std::to_string((int)std::lround(v)) + "%";
    }

    void CenterText(sf::Text& t, float x, float y) {
        sf::FloatRect b = t.getLocalBounds();
        t.setOrigin(b.left + b.width / 2.f, b.top + b.height / 2.f);
        t.setPosition(x, y);
    }

    // строки меню настроек: 0 музыка, 1 эффекты, 2 режим экрана, далее клавиши, сброс, назад
    const int ROW_DISPLAY = 2;
    const int ROW_QUALITY = 3;
    const int ROW_KEYS = 4;
    const int ROW_RESET = ROW_KEYS + (int)Action::Count;
    const int ROW_BACK = ROW_RESET + 1;
    const int SETTINGS_ROWS = ROW_BACK + 1;
}

Game::Game() : rng(std::random_device{}()) {
    Settings::Get().Load();   // режим экрана нужен до создания окна
    ApplyDisplayMode();

    // Настройки (громкость, клавиши) из settings.cfg
    Settings& cfg = Settings::Get();
    cfg.Load();
    audio.SetMusicVolume(cfg.musicVolume);
    audio.SetSfxVolume(cfg.sfxVolume);

    // Кадр 3D-сцены: рисуем в маленький буфер и растягиваем на окно
    ApplyQuality(false);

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

    hintText.setFont(font);
    hintText.setCharacterSize(20);
    hintText.setFillColor(sf::Color(230, 230, 230, 220));
    hintText.setOutlineColor(sf::Color::Black);
    hintText.setOutlineThickness(2.f);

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

    menuTitle.setFont(font);
    menuTitle.setCharacterSize(90);
    menuTitle.setFillColor(sf::Color::Red);
    menuTitle.setStyle(sf::Text::Bold);
    menuTitle.setString("ROOT EVIL");
    CenterText(menuTitle, SCREEN_WIDTH / 2.f, SCREEN_HEIGHT / 2.f - 180.f);

    menuHint.setFont(font);
    menuHint.setCharacterSize(36);
    menuHint.setFillColor(sf::Color::White);

    pauseTitle.setFont(font);
    pauseTitle.setCharacterSize(80);
    pauseTitle.setFillColor(sf::Color::White);
    pauseTitle.setStyle(sf::Text::Bold);
    pauseTitle.setString("PAUSED");
    CenterText(pauseTitle, SCREEN_WIDTH / 2.f, SCREEN_HEIGHT / 2.f - 130.f);

    pauseHint.setFont(font);
    pauseHint.setCharacterSize(30);
    pauseHint.setFillColor(sf::Color::Yellow);

    gameOverScoreText.setFont(font);
    gameOverScoreText.setCharacterSize(36);
    gameOverScoreText.setFillColor(sf::Color::White);
    CenterText(gameOverScoreText, SCREEN_WIDTH / 2.f, SCREEN_HEIGHT / 2.f + 100.f);

    settingsTitle.setFont(font);
    settingsTitle.setCharacterSize(56);
    settingsTitle.setFillColor(sf::Color::White);
    settingsTitle.setStyle(sf::Text::Bold);
    settingsTitle.setString("SETTINGS");
    CenterText(settingsTitle, SCREEN_WIDTH / 2.f, 50.f);

    settingsText.setFont(font);
    settingsText.setCharacterSize(26);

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
    showMinimap = false;
    lastFlowX = lastFlowY = -1;
    explored.assign(MAP_WIDTH * MAP_HEIGHT, 0);
    prevReloading = false;
    emptyClickTimer = 0.f;
    audio.SetupAmbient(level);   // гул секретных комнат и выхода

    // подсказка про карту в начале игры
    ShowMessage("PRESS [" + Settings::KeyName(Settings::Get().Key(Action::Map)) + "] TO OPEN THE MAP", sf::Color(255, 255, 255));
    messageTimer = 6.0f;
}

void Game::ResetMouse() {
    sf::Vector2u ws = window.getSize(); // мышь меряется в пикселях окна, а не в логических
    sf::Mouse::setPosition(sf::Vector2i((int)ws.x / 2, (int)ws.y / 2), window);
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

// Рисует пункты меню по центру: выбранный - жёлтый и в "> <"
void Game::DrawList(sf::Text& t, const std::vector<std::string>& items, int sel, float centerY) {
    float lineH = t.getCharacterSize() * 1.5f;
    int n = (int)items.size();
    for (int i = 0; i < n; i++) {
        bool s = (i == sel);
        t.setString(s ? "> " + items[i] + " <" : items[i]);
        t.setFillColor(s ? sf::Color::Yellow : sf::Color::White);
        CenterText(t, SCREEN_WIDTH / 2.f, centerY + (i - (n - 1) / 2.f) * lineH);
        window.draw(t);
    }
}

// Окно: 1920x1080 на весь экран (если режим доступен), иначе обычное окно
void Game::ApplyDisplayMode() {
    Settings& cfg = Settings::Get();
    sf::VideoMode mode(WINDOW_WIDTH, WINDOW_HEIGHT);
    if (cfg.fullscreen && !mode.isValid()) cfg.fullscreen = false; // такого режима нет - оконный

    if (cfg.fullscreen)
        window.create(mode, "RootEvil - Raycaster", sf::Style::Fullscreen);
    else
        window.create(sf::VideoMode(WINDOWED_WIDTH, WINDOWED_HEIGHT), "RootEvil - Raycaster", sf::Style::Titlebar | sf::Style::Close);

    // Весь код рисует в логических координатах SCREEN_WIDTH x SCREEN_HEIGHT
    window.setView(sf::View(sf::FloatRect(0.f, 0.f, (float)SCREEN_WIDTH, (float)SCREEN_HEIGHT)));
    window.setFramerateLimit(60);
}

// Качество графики: размер 3D-кадра, дальность и т.д. берутся из пресета в Renderer
void Game::ApplyQuality(bool redraw) {
    renderer.SetQuality(Settings::Get().quality);
    frameTex.create(renderer.Width(), renderer.Height());
    frameTex.setSmooth(false);
    frameSprite.setTexture(frameTex, true);
    frameSprite.setScale((float)SCREEN_WIDTH / renderer.Width(), (float)SCREEN_HEIGHT / renderer.Height());
    if (redraw) RenderWorld(); // чтобы на фоне паузы не было пустого кадра
}

// НАСТРОЙКИ
void Game::OpenSettings(GameState from) {
    settingsReturn = from;
    settingsSelection = 0;
    waitingForKey = false;
    currentState = GameState::Settings;
    audio.Play("menu_select");
}

void Game::CloseSettings() {
    Settings::Get().Save();
    waitingForKey = false;
    currentState = settingsReturn;
    audio.Play("menu_select");
}

void Game::HandleSettingsEvent(const sf::Event& event) {
    if (event.type != sf::Event::KeyPressed) return;
    Settings& cfg = Settings::Get();
    sf::Keyboard::Key key = event.key.code;

    // ждём новую клавишу для выбранного действия
    if (waitingForKey) {
        if (key == sf::Keyboard::Escape) { waitingForKey = false; return; }
        if (Settings::IsReserved(key)) { audio.Play("menu_move"); return; } // эти клавиши заняты
        cfg.Rebind((Action)(settingsSelection - ROW_KEYS), key);
        waitingForKey = false;
        audio.Play("menu_select");
        return;
    }

    if (key == sf::Keyboard::Up || key == sf::Keyboard::W) {
        settingsSelection = (settingsSelection + SETTINGS_ROWS - 1) % SETTINGS_ROWS;
        audio.Play("menu_move");
    }
    else if (key == sf::Keyboard::Down || key == sf::Keyboard::S) {
        settingsSelection = (settingsSelection + 1) % SETTINGS_ROWS;
        audio.Play("menu_move");
    }
    else if (key == sf::Keyboard::Left || key == sf::Keyboard::A || key == sf::Keyboard::Right || key == sf::Keyboard::D) {
        float dir = (key == sf::Keyboard::Left || key == sf::Keyboard::A) ? -5.f : 5.f;
        if (settingsSelection == 0) {
            cfg.musicVolume = std::max(0.f, std::min(100.f, cfg.musicVolume + dir));
            audio.SetMusicVolume(cfg.musicVolume);
        }
        else if (settingsSelection == 1) {
            cfg.sfxVolume = std::max(0.f, std::min(100.f, cfg.sfxVolume + dir));
            audio.SetSfxVolume(cfg.sfxVolume);
            audio.Play("shotgun_fire", 60.f); // пример громкости эффектов
        }
        else if (settingsSelection == ROW_DISPLAY) {
            cfg.fullscreen = !cfg.fullscreen;
            ApplyDisplayMode();
            window.setMouseCursorVisible(true);
        }
        else if (settingsSelection == ROW_QUALITY) {
            int nq = std::max(0, std::min(2, cfg.quality + (dir > 0.f ? 1 : -1)));
            if (nq != cfg.quality) {
                cfg.quality = nq;
                ApplyQuality(true);
                audio.Play("menu_move");
            }
        }
    }
    else if (key == sf::Keyboard::Enter) {
        if (settingsSelection == ROW_QUALITY) {
            cfg.quality = (cfg.quality + 1) % 3;
            ApplyQuality(true);
        }
        else if (settingsSelection == ROW_DISPLAY) {
            cfg.fullscreen = !cfg.fullscreen;
            ApplyDisplayMode();
            window.setMouseCursorVisible(true);
        }
        else if (settingsSelection >= ROW_KEYS && settingsSelection < ROW_RESET) {
            waitingForKey = true;
            audio.Play("menu_select");
        }
        else if (settingsSelection == ROW_RESET) {
            bool wasFullscreen = cfg.fullscreen;
            int wasQuality = cfg.quality;
            cfg.ResetAll();
            if (wasQuality != cfg.quality) ApplyQuality(true);
            if (wasFullscreen != cfg.fullscreen) {
                ApplyDisplayMode();
                window.setMouseCursorVisible(true);
            }
            audio.SetMusicVolume(cfg.musicVolume);
            audio.SetSfxVolume(cfg.sfxVolume);
            audio.Play("menu_select");
        }
        else if (settingsSelection == ROW_BACK) {
            CloseSettings();
        }
    }
    else if (key == sf::Keyboard::Escape) {
        CloseSettings();
    }
}

void Game::DrawSettings() {
    Settings& cfg = Settings::Get();

    if (settingsReturn == GameState::Paused) {
        window.draw(frameSprite);
        window.draw(player.weaponSprite);
        darkOverlay.setFillColor(sf::Color(0, 0, 0, 200));
    }
    else {
        window.draw(menuBgSprite);
        darkOverlay.setFillColor(sf::Color(0, 0, 0, 190));
    }
    window.draw(darkOverlay);
    window.draw(settingsTitle);

    const float labelX = 230.f, valueX = 640.f, y0 = 98.f, step = 32.f;
    for (int i = 0; i < SETTINGS_ROWS; i++) {
        std::string label, value;
        if (i == 0) { label = "MUSIC VOLUME"; value = VolumeBar(cfg.musicVolume); }
        else if (i == 1) { label = "SOUND EFFECTS VOLUME"; value = VolumeBar(cfg.sfxVolume); }
        else if (i == ROW_DISPLAY) {
            label = "DISPLAY MODE";
            value = cfg.fullscreen ? "< FULLSCREEN >" : "< WINDOWED >";
        }
        else if (i == ROW_QUALITY) {
            static const char* names[] = { "< LOW >", "< MEDIUM >", "< HIGH >" };
            label = "GRAPHICS QUALITY";
            value = names[cfg.quality];
        }
        else if (i < ROW_RESET) {
            Action a = (Action)(i - ROW_KEYS);
            label = Settings::ActionName(a);
            value = Settings::KeyName(cfg.Key(a));
        }
        else if (i == ROW_RESET) label = "RESET TO DEFAULTS";
        else label = "BACK";

        bool sel = (i == settingsSelection);
        bool wait = sel && waitingForKey;
        float y = y0 + i * step;
        // небольшой отступ перед пунктами "сброс" и "назад"
        if (i >= ROW_RESET) y += 14.f;

        sf::Color col = sel ? sf::Color::Yellow : sf::Color::White;

        if (sel) {
            settingsText.setString(">");
            settingsText.setFillColor(col);
            settingsText.setOrigin(0.f, 0.f);
            settingsText.setPosition(labelX - 30.f, y);
            window.draw(settingsText);
        }
        settingsText.setString(label);
        settingsText.setFillColor(col);
        settingsText.setOrigin(0.f, 0.f);
        settingsText.setPosition(labelX, y);
        window.draw(settingsText);

        if (i < 2) {
            // шкала громкости (как полоска здоровья) + проценты справа
            float vol = (i == 0) ? cfg.musicVolume : cfg.sfxVolume;
            const float barW = 200.f, barH = 20.f;

            sf::RectangleShape barBg(sf::Vector2f(barW, barH));
            barBg.setPosition(valueX, y + 6.f);
            barBg.setFillColor(sf::Color(50, 50, 50));
            barBg.setOutlineColor(sel ? sf::Color::Yellow : sf::Color::Black);
            barBg.setOutlineThickness(2.f);
            window.draw(barBg);

            sf::RectangleShape barFill(sf::Vector2f(barW * vol / 100.f, barH));
            barFill.setPosition(valueX, y + 6.f);
            barFill.setFillColor(sel ? sf::Color(240, 200, 50) : sf::Color(60, 200, 60));
            window.draw(barFill);

            settingsText.setString(value);
            settingsText.setFillColor(col);
            settingsText.setOrigin(0.f, 0.f);
            settingsText.setPosition(valueX + barW + 18.f, y);
            window.draw(settingsText);
        }
        else if (!value.empty()) {
            settingsText.setString(wait ? "PRESS A KEY..." : value);
            settingsText.setFillColor(wait ? sf::Color(255, 140, 60) : col);
            settingsText.setPosition(valueX, y);
            window.draw(settingsText);
        }
    }

    hintText.setString(waitingForKey
        ? "PRESS NEW KEY   (ESC - CANCEL)"
        : "UP/DOWN - select    LEFT/RIGHT - change    ENTER - rebind key    ESC - back");
    sf::FloatRect b = hintText.getLocalBounds();
    hintText.setOrigin(b.left + b.width / 2.f, b.top + b.height / 2.f);
    hintText.setPosition(SCREEN_WIDTH / 2.f, SCREEN_HEIGHT - 30.f);
    window.draw(hintText);
    hintText.setOrigin(0.f, 0.f);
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
                        menuSelection = (menuSelection + 2) % 3;
                        audio.Play("menu_move");
                    }
                    if (event.key.code == sf::Keyboard::Down || event.key.code == sf::Keyboard::S) {
                        menuSelection = (menuSelection + 1) % 3;
                        audio.Play("menu_move");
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
                        else if (menuSelection == 1) {
                            OpenSettings(GameState::Menu);
                        }
                        else {
                            window.close();
                        }
                    }
                }
            }
            else if (currentState == GameState::Settings) {
                HandleSettingsEvent(event);
            }
            else if (currentState == GameState::Paused) {
                if (event.type == sf::Event::KeyPressed) {
                    if (event.key.code == sf::Keyboard::Up || event.key.code == sf::Keyboard::W) {
                        pauseSelection = (pauseSelection + 2) % 3;
                        audio.Play("menu_move");
                    }
                    if (event.key.code == sf::Keyboard::Down || event.key.code == sf::Keyboard::S) {
                        pauseSelection = (pauseSelection + 1) % 3;
                        audio.Play("menu_move");
                    }
                    if (event.key.code == sf::Keyboard::Enter) {
                        if (pauseSelection == 0) {
                            audio.ResumeMusic();
                            audio.SetAmbientPaused(false);
                            currentState = GameState::Playing;
                            window.setMouseCursorVisible(false);
                            ResetMouse();
                        }
                        else if (pauseSelection == 1) {
                            OpenSettings(GameState::Paused);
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
                    const Settings& cfg = Settings::Get();
                    if (event.key.code == sf::Keyboard::Escape) {
                        audio.PauseMusic();
                        audio.SetAmbientPaused(true);
                        currentState = GameState::Paused;
                        window.setMouseCursorVisible(true);
                        pauseSelection = 0;
                    }
                    if (event.key.code == cfg.Key(Action::Map)) showMinimap = !showMinimap;
                    if (event.key.code == cfg.Key(Action::Reload)) player.StartReload();
                }
            }
        }

        window.clear(sf::Color(30, 30, 30));

        if (currentState == GameState::Menu) {
            window.draw(menuBgSprite);
            darkOverlay.setFillColor(sf::Color(0, 0, 0, 150));
            window.draw(darkOverlay);
            menuTitle.setString("ROOT EVIL");
            menuTitle.setFillColor(sf::Color::Red);
            CenterText(menuTitle, SCREEN_WIDTH / 2.f, SCREEN_HEIGHT / 2.f - 180.f);
            window.draw(menuTitle);
            DrawList(menuHint, { "START GAME", "SETTINGS", "EXIT" }, menuSelection, SCREEN_HEIGHT / 2.f + 30.f);
        }
        else if (currentState == GameState::Settings) {
            DrawSettings();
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
            window.draw(frameSprite); // последний кадр мира
            window.draw(player.weaponSprite);
            darkOverlay.setFillColor(sf::Color(0, 0, 0, 180));
            window.draw(darkOverlay);
            window.draw(pauseTitle);
            DrawList(pauseHint, { "RESUME", "SETTINGS", "EXIT" }, pauseSelection, SCREEN_HEIGHT / 2.f + 30.f);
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
            CenterText(menuTitle, SCREEN_WIDTH / 2.f, SCREEN_HEIGHT / 2.f - 180.f);

            gameOverScoreText.setString("Your score: " + std::to_string(score));
            CenterText(gameOverScoreText, SCREEN_WIDTH / 2.f, SCREEN_HEIGHT / 2.f + 100.f);

            window.draw(menuTitle);
            window.draw(gameOverScoreText);
            DrawList(menuHint, { "RESTART", "MAIN MENU" }, gameOverSelection, SCREEN_HEIGHT / 2.f + 10.f);
        }

        window.display();
    }
}

// ИГРОВАЯ ЛОГИКА
void Game::UpdatePlaying(float dt) {
    gameTime += dt;
    if (damageFlash > 0.f) damageFlash = std::max(0.f, damageFlash - dt * 1.8f);
    if (messageTimer > 0.f) messageTimer -= dt;
    if (emptyClickTimer > 0.f) emptyClickTimer -= dt;

    // Мышь: поворот и наклон взгляда
    if (window.hasFocus()) {
        sf::Vector2i m = sf::Mouse::getPosition(window);
        sf::Vector2u ws = window.getSize();
        float dx = (float)(m.x - (int)ws.x / 2);
        float dy = (float)(m.y - (int)ws.y / 2);
        if (dx != 0.f || dy != 0.f) {
            player.Look(dx * MOUSE_SENS_X, -dy * MOUSE_SENS_Y);
            ResetMouse();
        }
    }

    player.Update(dt, level);
    audio.SetListener(player.position, player.angle);
    if (player.reloading && !prevReloading) audio.Play("shotgun_reload"); // и авто-, и ручная перезарядка
    prevReloading = player.reloading;

    // Стрельба (можно зажимать кнопку)
    bool wantFire = window.hasFocus() && sf::Mouse::isButtonPressed(sf::Mouse::Left);
    if (wantFire && player.CanFire()) {
        FireShotgun();
    }
    else if (wantFire && !player.reloading && player.magAmmo == 0 && player.ammo == 0 && emptyClickTimer <= 0.f) {
        audio.Play("shotgun_empty"); // патронов совсем нет
        emptyClickTimer = 0.5f;
    }

    // Поле расстояний для поиска пути монстрами
    int px = (int)player.position.x, py = (int)player.position.y;
    if (px != lastFlowX || py != lastFlowY) {
        flow.Build(level, px, py);
        lastFlowX = px; lastFlowY = py;
    }

    // Монстры
    float damage = 0.f;
    for (auto& e : enemies) {
        bool wasIdle = e.IsIdle();
        damage += e.Update(dt, player.position, level, flow);
        if (wasIdle && !e.IsIdle()) audio.PlayAt("enemy_alert", e.position); // монстр заметил игрока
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

    // Предметы: подбираем только если реально нужны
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

    // Конец игры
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
            if (alerts++ < 2) audio.PlayAt("enemy_alert", e.position, 70.f); // не больше 2 рыков за выстрел
        }
    }

    // Высота луча над полом на расстоянии d: 0.5 + slope * d (глаза игрока на высоте 0.5)
    const float slope = player.pitch * SCREEN_HEIGHT / ProjectionScale();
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

// ОТРИСОВКА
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

    // постоянная подсказка по клавишам (в левом нижнем углу)
    const Settings& cfg = Settings::Get();
    hintText.setString("[" + Settings::KeyName(cfg.Key(Action::Map)) + "] " + (showMinimap ? "HIDE MAP" : "MAP") +
        "    [" + Settings::KeyName(cfg.Key(Action::Reload)) + "] RELOAD    [ESC] PAUSE");
    hintText.setOrigin(0.f, 0.f);
    hintText.setPosition(20.f, SCREEN_HEIGHT - 36.f);
    window.draw(hintText);
}

// Миникарта (по клавише карты): показывает только уже увиденные клетки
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