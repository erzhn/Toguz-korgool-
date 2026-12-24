#include "UIButton.h"

#include <utility>

UIButton::UIButton(std::string label, const sf::FloatRect& bounds, Kind kind, bool enabled)
    : label(std::move(label)), bounds(bounds), kind(kind), enabled(enabled) {
}

void UIButton::draw(sf::RenderWindow& window, const Draw::TextStyle& style, bool hovered) const {
    const Const::Color fill = kind == Kind::Main
        ? (hovered ? Const::MainButtonHover : Const::MainButtonFill)
        : (hovered ? Const::ButtonHover : Const::ButtonFill);
    Draw::roundedRect(window, bounds, 6.0f, Draw::toSf(fill));

    sf::Color textColor = Draw::toSf(Const::TextLight);
    if (!enabled) {
        textColor.a = 110;
    }
    Draw::text(window, style, label,
        {bounds.left + bounds.width / 2.0f, bounds.top + (bounds.height - style.lineHeight) / 2.0f},
        textColor, Draw::Align::Center);
}

bool UIButton::contains(sf::Vector2f point) const {
    return enabled && bounds.contains(point);
}
