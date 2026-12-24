#pragma once

#include "Draw.h"

#include <SFML/Graphics.hpp>

#include <string>

class UIButton {
public:
    enum class Kind {
        Normal,
        Main
    };

    UIButton(std::string label, const sf::FloatRect& bounds, Kind kind = Kind::Normal, bool enabled = true);

    void draw(sf::RenderWindow& window, const Draw::TextStyle& style, bool hovered) const;
    bool contains(sf::Vector2f point) const; // Always false for a disabled button.

private:
    std::string label;
    sf::FloatRect bounds;
    Kind kind;
    bool enabled;
};
