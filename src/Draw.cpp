#include "Draw.h"

#include <algorithm>
#include <cmath>
#include <sstream>

namespace {
constexpr float Pi = 3.14159265f;

sf::String toSfString(const std::string& value) {
    return sf::String::fromUtf8(value.begin(), value.end());
}

// Screen pixels in one layout unit.
float pixelScale(const sf::RenderWindow& window) {
    const sf::View& view = window.getView();
    return static_cast<float>(window.getSize().x) * view.getViewport().width / view.getSize().x;
}
}

sf::Color Draw::toSf(Const::Color color) {
    return sf::Color(color.r, color.g, color.b, color.a);
}

float Draw::textWidth(const TextStyle& style, const std::string& value) {
    return sf::Text(toSfString(value), *style.font, static_cast<unsigned>(style.size)).getLocalBounds().width;
}

std::vector<std::string> Draw::wrap(const TextStyle& style, const std::string& value, float width) {
    std::vector<std::string> lines;
    std::istringstream words(value);
    std::string word;
    while (words >> word) {
        if (!lines.empty() && textWidth(style, lines.back() + " " + word) <= width) {
            lines.back() += " " + word;
        } else {
            lines.push_back(word);
        }
    }
    return lines;
}

void Draw::text(sf::RenderWindow& window, const TextStyle& style, const std::string& value,
    sf::Vector2f box, sf::Color color, Align align) {
    // Letters are made at the size they have on the screen, so they stay sharp in a large window.
    // The size changes in steps: a font keeps a separate picture for every size it was used at.
    const float pixels = pixelScale(window);
    const float step = std::max(0.5f, std::ceil(pixels * 4.0f - 0.01f) / 4.0f);
    const unsigned characterSize = static_cast<unsigned>(std::lround(style.size * step));
    const float scale = style.size / static_cast<float>(characterSize);

    sf::Text line(toSfString(value), *style.font, characterSize);
    line.setFillColor(color);
    line.setScale(scale, scale);

    if (align == Align::Center) {
        const sf::FloatRect bounds = line.getLocalBounds();
        box.x -= (bounds.left + bounds.width / 2.0f) * scale;
    }
    // Capital letters go to the middle of the line. sf::Text puts the baseline at characterSize.
    const float capHeight = line.getFont()->getGlyph(0x041D, characterSize, false).bounds.height * scale;
    box.y += (style.lineHeight + capHeight) / 2.0f - style.size;

    line.setPosition(std::round(box.x * pixels) / pixels, std::round(box.y * pixels) / pixels);
    window.draw(line);
}

float Draw::paragraph(sf::RenderWindow& window, const TextStyle& style, const std::string& value,
    sf::Vector2f topLeft, float width, sf::Color color) {
    float height = 0.0f;
    for (const std::string& line : wrap(style, value, width)) {
        text(window, style, line, {topLeft.x, topLeft.y + height}, color);
        height += style.lineHeight;
    }
    return height;
}

void Draw::roundedRect(sf::RenderWindow& window, sf::FloatRect rect, float radius, sf::Color fill) {
    constexpr int CornerPoints = 10;
    const sf::Vector2f centers[] = {
        {rect.left + rect.width - radius, rect.top + rect.height - radius},
        {rect.left + radius, rect.top + rect.height - radius},
        {rect.left + radius, rect.top + radius},
        {rect.left + rect.width - radius, rect.top + radius}
    };

    sf::ConvexShape shape(4 * CornerPoints);
    for (int corner = 0; corner < 4; ++corner) {
        for (int i = 0; i < CornerPoints; ++i) {
            const float angle = Pi / 2.0f * (static_cast<float>(corner) + static_cast<float>(i) / (CornerPoints - 1));
            shape.setPoint(static_cast<std::size_t>(corner * CornerPoints + i),
                centers[corner] + sf::Vector2f(std::cos(angle), std::sin(angle)) * radius);
        }
    }
    shape.setFillColor(fill);
    window.draw(shape);
}
