#pragma once

#include "Constants.h"

#include <SFML/Graphics.hpp>

#include <string>
#include <vector>

// Small drawing helpers shared by Renderer and UIButton.
namespace Draw {
enum class Align {
    Left,
    Center
};

struct TextStyle {
    const sf::Font* font = nullptr;
    float size = 16.0f;
    float lineHeight = 24.0f;
};

sf::Color toSf(Const::Color color);

float textWidth(const TextStyle& style, const std::string& value);
std::vector<std::string> wrap(const TextStyle& style, const std::string& value, float width);

// Draws one line. box is the top left corner, or the top center for Align::Center.
void text(sf::RenderWindow& window, const TextStyle& style, const std::string& value,
    sf::Vector2f box, sf::Color color, Align align = Align::Left);

// Draws wrapped text and returns its height.
float paragraph(sf::RenderWindow& window, const TextStyle& style, const std::string& value,
    sf::Vector2f topLeft, float width, sf::Color color);

void roundedRect(sf::RenderWindow& window, sf::FloatRect rect, float radius, sf::Color fill);
}
