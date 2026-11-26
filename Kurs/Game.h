#pragma once
#include <SFML/Graphics.hpp>
#include <vector>
#include <random>
#include <string>
#include "Constants.h"
#include "Level.h"
#include "Renderer.h"
#include "Player.h"
#include "Enemy.h"
#include "Pickup.h"
#include "Assets.h"
#include "AudioManager.h"

class Game {
public:
    Game();
    void Run();

private:
    // --- жизненный цикл ---
    void StartNewGame();
    void UpdatePlaying(float dt);
    void FireShotgun();

    // --- отрисовка ---
    void RenderWorld();
    void DrawHUD();
    void DrawMinimap();

    // --- вспомогательное ---
    void ResetMouse();
    void ShowMessage(const std::string& text, sf::Color color);
    void UpdateExplored();

    sf::RenderWindow window;
    Player player;
    Level level;
    FlowField flow;
    Renderer renderer;
    AudioManager audio;
    std::vector<Enemy> enemies;
    std::vector<Pickup> pickups;
    std::vector<SpriteDraw> spriteList;

    sf::Texture frameTex;
    sf::Sprite frameSprite;

    sf::Font font;
    sf::Text hudText;
    sf::Text messageText;
    sf::Clock clock;
    std::mt19937 rng;

    GameState currentState = GameState::Menu;

    sf::Text menuTitle;
    sf::Text menuHint;
    sf::Text pauseTitle;
    sf::Text pauseHint;
    sf::Text gameOverScoreText;

    sf::RectangleShape healthBarBg;
    sf::RectangleShape healthBarFill;
    sf::RectangleShape crossH, crossV;
    sf::RectangleShape damageOverlay;

    sf::Sprite menuBgSprite;
    sf::Texture menuBgTexture;
    sf::RectangleShape darkOverlay;

    int menuSelection = 0;
    int pauseSelection = 0;
    int gameOverSelection = 0;

    int score = 0;
    bool isVictory = false;

    float gameTime = 0.f;
    float damageFlash = 0.f;
    float messageTimer = 0.f;
    bool showMinimap = false;
    bool prevReloading = false;
    float emptyClickTimer = 0.f;
    int lastFlowX = -1, lastFlowY = -1;
    std::vector<char> explored;   // карта "открытых" клеток для миникарты
};
