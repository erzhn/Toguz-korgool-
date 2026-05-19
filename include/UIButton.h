#pragma once

#include <SFML/Graphics.hpp>
#include <string>

class UIButton {
public:
    UIButton() = default;
    UIButton(const sf::Font& font, const std::string& label, const sf::FloatRect& bounds);

    void set(const sf::Font& font, const std::string& label, const sf::FloatRect& bounds);
    void draw(sf::RenderWindow& window, bool hovered = false) const;
    bool contains(sf::Vector2f point) const;

private:
    sf::FloatRect rect;
    sf::Text text;
};
