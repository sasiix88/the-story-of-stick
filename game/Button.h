#pragma once
#include <SFML/Graphics.hpp>
#include <functional>
#include <string>

struct Button {
    std::string label;
    sf::FloatRect bounds;
    std::function<void()> onClick;
};
