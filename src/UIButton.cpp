#include "UIButton.h"

namespace {
sf::String toSfString(const std::string& value) {
    return sf::String::fromUtf8(value.begin(), value.end());
}
}

UIButton::UIButton(const sf::Font& font, const std::string& label, const sf::FloatRect& bounds) {
    set(font, label, bounds);
}

void UIButton::set(const sf::Font& font, const std::string& label, const sf::FloatRect& bounds) {
    rect = bounds;
    text.setFont(font);
    text.setString(toSfString(label));
    text.setCharacterSize(18);
    text.setStyle(sf::Text::Bold);
    text.setFillColor(sf::Color(238, 210, 144));

    const sf::FloatRect textBounds = text.getLocalBounds();
    text.setOrigin(textBounds.left + textBounds.width / 2.0f, textBounds.top + textBounds.height / 2.0f);
    text.setPosition(rect.left + rect.width / 2.0f, rect.top + rect.height / 2.0f);
}

void UIButton::draw(sf::RenderWindow& window, bool hovered) const {
    sf::RectangleShape shape({rect.width, rect.height});
    shape.setPosition(rect.left, rect.top);
    shape.setFillColor(hovered ? sf::Color(47, 93, 77) : sf::Color(34, 70, 60));
    shape.setOutlineColor(sf::Color(199, 153, 72));
    shape.setOutlineThickness(2.0f);
    window.draw(shape);
    window.draw(text);
}

bool UIButton::contains(sf::Vector2f point) const {
    return rect.contains(point);
}
