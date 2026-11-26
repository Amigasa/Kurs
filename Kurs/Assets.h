#pragma once
#include <SFML/Graphics.hpp>

// Все текстуры игры (на CPU, для программного рендера).
// Если в папке Resources лежит файл с нужным именем - берётся он,
// иначе текстура генерируется процедурно. Так игра работает без картинок,
// а свои текстуры можно просто положить рядом.
class Assets {
public:
    static const Assets& Get();

    sf::Image wallBrick, wallStone, wallMetal, wallSecret;   // стены
    sf::Image floorTex, ceilTex, exitFloorTex;               // пол, потолок, пол выхода
    sf::Image walkerImg, bruteImg, flyerImg;                 // монстры
    sf::Image ammoImg, healthImg, easterImg, lampImg;        // предметы и лампы

private:
    Assets();
};
