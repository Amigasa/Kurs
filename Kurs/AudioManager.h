#pragma once
#include <SFML/Audio.hpp>
#include <SFML/Graphics.hpp>
#include <map>
#include <memory>
#include <string>
#include <vector>
#include "Level.h"

// Вся работа со звуком в одном месте.
// Музыка:  Resources/Music/<имя>.ogg    (например "menu", "game")
// Эффекты: Resources/Sounds/<имя>.wav   (например "shotgun_fire")
// Если файла нет - просто пишется сообщение в консоль и игра идёт дальше без этого звука.
class AudioManager {
public:
    AudioManager();

    // Обычный эффект (выстрел, звуки игрока, интерфейс)
    void Play(const std::string& name, float volume = 100.f, float pitch = 1.f);
    // Эффект "из точки мира" (монстры). Файл должен быть МОНО, иначе SFML не сделает его объёмным
    void PlayAt(const std::string& name, sf::Vector2f pos, float volume = 100.f);

    void PlayMusic(const std::string& name);   // "menu" или "game"
    void StopMusic();
    void PauseMusic();
    void ResumeMusic();

    // Настройки громкости, 0..100 (музыка и эффекты независимы)
    void SetMusicVolume(float v);
    void SetSfxVolume(float v);

    // Положение игрока: вызывать каждый кадр
    void SetListener(sf::Vector2f pos, float angle);

    // Постоянные звуки уровня: гул в секретных комнатах (magic_loop) и у выхода (exit_hum)
    void SetupAmbient(const Level& level);
    void SetAmbientPaused(bool paused);
    void ClearAmbient();

private:
    struct AmbientSound {
        std::unique_ptr<sf::Sound> sound;
        float baseVolume;
    };

    const sf::SoundBuffer* Buffer(const std::string& name);
    sf::Sound* FreeSound();

    // ВАЖНО: буферы объявлены раньше звуков, чтобы удаляться позже них
    std::map<std::string, std::unique_ptr<sf::SoundBuffer>> buffers;
    std::vector<sf::Sound> pool;
    std::vector<AmbientSound> ambient;
    size_t nextSteal = 0;

    sf::Music music;
    std::string currentMusic;
    float musicVolume = 40.f;
    float sfxVolume = 100.f;
};