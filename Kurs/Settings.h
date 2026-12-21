#pragma once
#include <SFML/Window.hpp>
#include "Constants.h"
#include <algorithm>
#include <fstream>
#include <string>

// Действия, клавиши которых можно менять
enum class Action { Forward, Back, Left, Right, Sprint, Reload, Map, Count };

// Пользовательские настройки (громкость + клавиши). Хранятся в settings.cfg рядом с exe.
struct Settings {
    float musicVolume = 40.f;  // 0..100
    float sfxVolume = 100.f;   // 0..100
    bool fullscreen = FULLSCREEN;
    int quality = 1;           // 0 = LOW, 1 = MEDIUM, 2 = HIGH
    sf::Keyboard::Key keys[(int)Action::Count];

    static Settings& Get() {
        static Settings s;
        return s;
    }

    Settings() { ResetKeys(); }

    void ResetKeys() {
        keys[(int)Action::Forward] = sf::Keyboard::W;
        keys[(int)Action::Back] = sf::Keyboard::S;
        keys[(int)Action::Left] = sf::Keyboard::A;
        keys[(int)Action::Right] = sf::Keyboard::D;
        keys[(int)Action::Sprint] = sf::Keyboard::LShift;
        keys[(int)Action::Reload] = sf::Keyboard::R;
        keys[(int)Action::Map] = sf::Keyboard::M;
    }
    void ResetAll() {
        musicVolume = 40.f;
        sfxVolume = 100.f;
        fullscreen = FULLSCREEN;
        quality = 1;
        ResetKeys();
    }

    sf::Keyboard::Key Key(Action a) const { return keys[(int)a]; }
    bool IsDown(Action a) const { return sf::Keyboard::isKeyPressed(keys[(int)a]); }

    // Эти клавиши заняты меню / поворотом стрелками, на действия их назначать нельзя
    static bool IsReserved(sf::Keyboard::Key k) {
        return k == sf::Keyboard::Unknown || k == sf::Keyboard::Escape || k == sf::Keyboard::Enter ||
            k == sf::Keyboard::Up || k == sf::Keyboard::Down ||
            k == sf::Keyboard::Left || k == sf::Keyboard::Right;
    }

    // Назначить клавишу. Если она уже занята другим действием - они меняются местами.
    void Rebind(Action a, sf::Keyboard::Key k) {
        for (int i = 0; i < (int)Action::Count; i++) {
            if (i != (int)a && keys[i] == k) {
                keys[i] = keys[(int)a];
                break;
            }
        }
        keys[(int)a] = k;
    }

    static const char* ActionName(Action a) {
        switch (a) {
        case Action::Forward: return "MOVE FORWARD";
        case Action::Back:    return "MOVE BACK";
        case Action::Left:    return "STRAFE LEFT";
        case Action::Right:   return "STRAFE RIGHT";
        case Action::Sprint:  return "SPRINT";
        case Action::Reload:  return "RELOAD";
        case Action::Map:     return "MAP";
        default:              return "";
        }
    }

    static std::string KeyName(sf::Keyboard::Key k) {
        int c = (int)k;
        if (c >= (int)sf::Keyboard::A && c <= (int)sf::Keyboard::Z) return std::string(1, (char)('A' + (c - (int)sf::Keyboard::A)));
        if (c >= (int)sf::Keyboard::Num0 && c <= (int)sf::Keyboard::Num9) return std::string(1, (char)('0' + (c - (int)sf::Keyboard::Num0)));
        if (c >= (int)sf::Keyboard::Numpad0 && c <= (int)sf::Keyboard::Numpad9) return "NUM " + std::to_string(c - (int)sf::Keyboard::Numpad0);
        if (c >= (int)sf::Keyboard::F1 && c <= (int)sf::Keyboard::F15) return "F" + std::to_string(c - (int)sf::Keyboard::F1 + 1);
        switch (k) {
        case sf::Keyboard::Space:     return "SPACE";
        case sf::Keyboard::LShift:    return "LEFT SHIFT";
        case sf::Keyboard::RShift:    return "RIGHT SHIFT";
        case sf::Keyboard::LControl:  return "LEFT CTRL";
        case sf::Keyboard::RControl:  return "RIGHT CTRL";
        case sf::Keyboard::LAlt:      return "LEFT ALT";
        case sf::Keyboard::RAlt:      return "RIGHT ALT";
        case sf::Keyboard::Tab:       return "TAB";
        case sf::Keyboard::BackSpace: return "BACKSPACE";
        case sf::Keyboard::Tilde:     return "~";
        case sf::Keyboard::Comma:     return ",";
        case sf::Keyboard::Period:    return ".";
        case sf::Keyboard::Slash:     return "/";
        case sf::Keyboard::SemiColon: return ";";
        case sf::Keyboard::Quote:     return "'";
        case sf::Keyboard::LBracket:  return "[";
        case sf::Keyboard::RBracket:  return "]";
        case sf::Keyboard::BackSlash: return "\\";
        case sf::Keyboard::Dash:      return "-";
        case sf::Keyboard::Equal:     return "=";
        case sf::Keyboard::Insert:    return "INSERT";
        case sf::Keyboard::Delete:    return "DELETE";
        case sf::Keyboard::Home:      return "HOME";
        case sf::Keyboard::End:       return "END";
        case sf::Keyboard::PageUp:    return "PAGE UP";
        case sf::Keyboard::PageDown:  return "PAGE DOWN";
        default: return "KEY " + std::to_string(c);
        }
    }

    void Save() const {
        std::ofstream f("settings.cfg");
        if (!f) return;
        f << "music " << musicVolume << "\n";
        f << "sfx " << sfxVolume << "\n";
        f << "fullscreen " << (fullscreen ? 1 : 0) << "\n";
        f << "quality " << quality << "\n";
        for (int i = 0; i < (int)Action::Count; i++) f << "key " << i << " " << (int)keys[i] << "\n";
    }

    void Load() {
        std::ifstream f("settings.cfg");
        if (!f) return;
        std::string tag;
        while (f >> tag) {
            if (tag == "music") {
                float v; if (f >> v) musicVolume = std::max(0.f, std::min(100.f, v));
            }
            else if (tag == "sfx") {
                float v; if (f >> v) sfxVolume = std::max(0.f, std::min(100.f, v));
            }
            else if (tag == "fullscreen") {
                int v; if (f >> v) fullscreen = (v != 0);
            }
            else if (tag == "quality") {
                int v; if (f >> v) quality = std::max(0, std::min(2, v));
            }
            else if (tag == "key") {
                int a, c;
                if (f >> a >> c) {
                    if (a >= 0 && a < (int)Action::Count && c >= 0 && c < (int)sf::Keyboard::KeyCount &&
                        !IsReserved((sf::Keyboard::Key)c))
                        keys[a] = (sf::Keyboard::Key)c;
                }
            }
        }
    }
};