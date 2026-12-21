#include "AudioManager.h"
#include <iostream>
#include <cmath>
#include <algorithm>

AudioManager::AudioManager() : pool(24) {
    // Загружаем все эффекты заранее, чтобы первый выстрел не "подвисал"
    const char* names[] = {
        "shotgun_fire", "shotgun_reload", "shotgun_empty",
        "enemy_death", "enemy_alert",
        "player_hurt1", "player_hurt2", "player_hurt3", "player_death",
        "pickup_ammo", "pickup_health", "pickup_star",
        "magic_loop", "exit_hum", "victory",
        "menu_move", "menu_select"
    };
    for (const char* n : names) Buffer(n);
}

const sf::SoundBuffer* AudioManager::Buffer(const std::string& name) {
    auto it = buffers.find(name);
    if (it != buffers.end()) return it->second.get(); // nullptr = файла нет (уже сообщали)

    std::unique_ptr<sf::SoundBuffer> buf(new sf::SoundBuffer());
    std::string path = "Resources/Sounds/" + name + ".wav";
    if (!buf->loadFromFile(path)) {
        path = "Resources/Sounds/" + name + ".ogg"; // допускаем и .ogg
        if (!buf->loadFromFile(path)) {
            std::cout << "Sound not found: Resources/Sounds/" << name << ".wav" << std::endl;
            buf.reset();
        }
    }
    const sf::SoundBuffer* raw = buf.get();
    buffers[name] = std::move(buf);
    return raw;
}

sf::Sound* AudioManager::FreeSound() {
    for (auto& s : pool)
        if (s.getStatus() != sf::Sound::Playing) return &s;
    sf::Sound* s = &pool[nextSteal++ % pool.size()]; // все заняты - перебиваем самый старый
    s->stop();
    return s;
}

void AudioManager::Play(const std::string& name, float volume, float pitch) {
    const sf::SoundBuffer* b = Buffer(name);
    if (!b) return;
    sf::Sound* s = FreeSound();
    s->setBuffer(*b);
    s->setRelativeToListener(true); // звук "в голове" игрока
    s->setPosition(0.f, 0.f, 0.f);
    s->setAttenuation(0.f);
    s->setVolume(volume * sfxVolume / 100.f);
    s->setPitch(pitch);
    s->setLoop(false);
    s->play();
}

void AudioManager::PlayAt(const std::string& name, sf::Vector2f pos, float volume) {
    const sf::SoundBuffer* b = Buffer(name);
    if (!b) return;
    sf::Sound* s = FreeSound();
    s->setBuffer(*b);
    s->setRelativeToListener(false);
    s->setPosition(pos.x, 0.f, pos.y); // карта (x, y) -> мир SFML (x, z)
    s->setMinDistance(1.5f);
    s->setAttenuation(1.2f);
    s->setVolume(volume * sfxVolume / 100.f);
    s->setPitch(0.92f + 0.16f * (std::fmod(pos.x * 13.37f + pos.y * 7.1f, 1.f))); // чуть разная высота
    s->setLoop(false);
    s->play();
}

void AudioManager::PlayMusic(const std::string& name) {
    if (name == currentMusic && music.getStatus() == sf::Music::Playing) return;
    music.stop();
    std::string path = "Resources/Music/" + name + ".ogg";
    if (!music.openFromFile(path)) {
        std::cout << "Music not found: " << path << std::endl;
        currentMusic.clear();
        return;
    }
    currentMusic = name;
    music.setLoop(true);
    music.setVolume(musicVolume);
    music.play();
}

void AudioManager::StopMusic() { music.stop(); currentMusic.clear(); }
void AudioManager::PauseMusic() { if (music.getStatus() == sf::Music::Playing) music.pause(); }
void AudioManager::ResumeMusic() { if (music.getStatus() == sf::Music::Paused) music.play(); }

void AudioManager::SetMusicVolume(float v) {
    musicVolume = std::max(0.f, std::min(100.f, v));
    music.setVolume(musicVolume);
}

void AudioManager::SetSfxVolume(float v) {
    sfxVolume = std::max(0.f, std::min(100.f, v));
    for (auto& a : ambient) a.sound->setVolume(a.baseVolume * sfxVolume / 100.f);
}

void AudioManager::SetListener(sf::Vector2f pos, float angle) {
    sf::Listener::setPosition(pos.x, 0.f, pos.y);
    sf::Listener::setDirection(std::cos(angle), 0.f, std::sin(angle));
    sf::Listener::setUpVector(0.f, 1.f, 0.f);
}

void AudioManager::SetupAmbient(const Level& level) {
    ClearAmbient();
    auto addLoop = [&](const char* name, sf::Vector2f pos, float volume, float minDist) {
        const sf::SoundBuffer* b = Buffer(name);
        if (!b) return;
        std::unique_ptr<sf::Sound> s(new sf::Sound());
        s->setBuffer(*b);
        s->setLoop(true);
        s->setRelativeToListener(false);
        s->setPosition(pos.x, 0.f, pos.y);
        s->setMinDistance(minDist);
        s->setAttenuation(1.0f);
        s->setVolume(volume * sfxVolume / 100.f);
        s->play();
        AmbientSound a;
        a.sound = std::move(s);
        a.baseVolume = volume;
        ambient.push_back(std::move(a));
        };
    for (const Room& r : level.rooms)
        if (r.type == RoomType::Secret) addLoop("magic_loop", r.Center(), 90.f, 2.5f);
    addLoop("exit_hum", level.exitPos, 70.f, 2.f);
}

void AudioManager::SetAmbientPaused(bool paused) {
    for (auto& a : ambient) {
        if (paused) a.sound->pause();
        else if (a.sound->getStatus() == sf::Sound::Paused) a.sound->play();
    }
}

void AudioManager::ClearAmbient() {
    for (auto& a : ambient) a.sound->stop();
    ambient.clear();
}