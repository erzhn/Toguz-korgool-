#include "Renderer.h"

#include "Constants.h"

#include <algorithm>
#include <cmath>
#include <string>

namespace {
constexpr float Pi = 3.14159265f;

sf::Color toSf(Const::Color color) {
    return sf::Color(color.r, color.g, color.b, color.a);
}

sf::String toSfString(const std::string& value) {
    return sf::String::fromUtf8(value.begin(), value.end());
}

void drawText(
    sf::RenderWindow& window,
    const sf::Font& font,
    const std::string& value,
    unsigned size,
    sf::Color fill,
    sf::Vector2f position,
    bool centered = false,
    sf::Uint32 style = sf::Text::Regular,
    float letterSpacing = 1.0f
) {
    sf::Text text;
    text.setFont(font);
    text.setString(toSfString(value));
    text.setCharacterSize(size);
    text.setFillColor(fill);
    text.setStyle(style);
    text.setLetterSpacing(letterSpacing);

    if (centered) {
        const sf::FloatRect bounds = text.getLocalBounds();
        text.setOrigin(bounds.left + bounds.width / 2.0f, bounds.top + bounds.height / 2.0f);
    }

    text.setPosition(position);
    window.draw(text);
}

void drawRect(sf::RenderWindow& window, sf::FloatRect rect, sf::Color fill, sf::Color outline, float thickness) {
    sf::RectangleShape shape({rect.width, rect.height});
    shape.setPosition(rect.left, rect.top);
    shape.setFillColor(fill);
    shape.setOutlineColor(outline);
    shape.setOutlineThickness(thickness);
    window.draw(shape);
}

void drawRoundedFill(sf::RenderWindow& window, sf::FloatRect rect, float radius, sf::Color fill) {
    sf::RectangleShape center({rect.width - 2.0f * radius, rect.height});
    center.setPosition(rect.left + radius, rect.top);
    center.setFillColor(fill);
    window.draw(center);

    sf::RectangleShape middle({rect.width, rect.height - 2.0f * radius});
    middle.setPosition(rect.left, rect.top + radius);
    middle.setFillColor(fill);
    window.draw(middle);

    const sf::Vector2f centers[] = {
        {rect.left + radius, rect.top + radius},
        {rect.left + rect.width - radius, rect.top + radius},
        {rect.left + radius, rect.top + rect.height - radius},
        {rect.left + rect.width - radius, rect.top + rect.height - radius}
    };

    for (const sf::Vector2f& c : centers) {
        sf::CircleShape corner(radius, 32);
        corner.setOrigin(radius, radius);
        corner.setPosition(c);
        corner.setFillColor(fill);
        window.draw(corner);
    }
}

void drawRoundedRect(sf::RenderWindow& window, sf::FloatRect rect, float radius, sf::Color fill, sf::Color outline, float thickness) {
    drawRoundedFill(window, {rect.left - thickness, rect.top - thickness, rect.width + thickness * 2.0f, rect.height + thickness * 2.0f},
        radius + thickness, outline);
    drawRoundedFill(window, rect, radius, fill);
}

void drawStone(sf::RenderWindow& window, sf::Vector2f center, float radius) {
    sf::CircleShape stone(radius, 28);
    stone.setOrigin(radius, radius);
    stone.setPosition(center);
    stone.setFillColor(toSf(Const::StoneTeal));
    stone.setOutlineColor(toSf(Const::OrnamentGold));
    stone.setOutlineThickness(1.4f);
    window.draw(stone);

    sf::CircleShape highlight(radius * 0.35f, 16);
    highlight.setOrigin(radius * 0.35f, radius * 0.35f);
    highlight.setPosition(center.x - radius * 0.35f, center.y - radius * 0.35f);
    highlight.setFillColor(toSf(Const::StoneHighlight));
    window.draw(highlight);
}

}

bool Renderer::load() {
    const char* paths[] = {
        "assets/fonts/Roboto-Regular.ttf",
        "../assets/fonts/Roboto-Regular.ttf",
        "../../assets/fonts/Roboto-Regular.ttf",
        "assets/fonts/DejaVuSans.ttf",
        "../assets/fonts/DejaVuSans.ttf",
        "C:/Windows/Fonts/arial.ttf"
    };

    for (const char* path : paths) {
        if (font.loadFromFile(path)) {
            setupButtons();
            return true;
        }
    }

    return false;
}

void Renderer::draw(sf::RenderWindow& window, const Game& game, sf::Vector2i mousePosition) {
    const sf::Vector2f mouse(static_cast<float>(mousePosition.x), static_cast<float>(mousePosition.y));
    const int hoveredPit = hitTestPit(mouse);

    drawBackground(window);
    drawOrnamentStrip(window, Const::OrnamentTopY);
    drawOrnamentStrip(window, Const::OrnamentBottomY);
    drawBoard(window, game, hoveredPit);
    drawHud(window, game);
    drawLog(window, game);

    newGameButton.draw(window, newGameButton.contains(mouse));
    exitButton.draw(window, exitButton.contains(mouse));

    if (game.isGameOver()) {
        drawOverlay(window, game);
    }
}

int Renderer::hitTestPit(sf::Vector2f point) const {
    for (int column = 0; column < Const::PitsPerPlayer; ++column) {
        const float x = Const::PitStartX + Const::PitGapX * static_cast<float>(column);

        const float topDx = point.x - x;
        const float topDy = point.y - Const::BlackPitY;
        if (topDx * topDx + topDy * topDy <= Const::PitRadius * Const::PitRadius) {
            const int blackLocalIndex = Const::PitsPerPlayer - 1 - column;
            return Const::BlackStart + blackLocalIndex;
        }

        const float bottomDx = point.x - x;
        const float bottomDy = point.y - Const::WhitePitY;
        if (bottomDx * bottomDx + bottomDy * bottomDy <= Const::PitRadius * Const::PitRadius) {
            return Const::WhiteStart + column;
        }
    }

    return -1;
}

Renderer::Action Renderer::hitTestAction(sf::Vector2f point) const {
    if (newGameButton.contains(point)) {
        return Action::NewGame;
    }
    if (exitButton.contains(point)) {
        return Action::Exit;
    }
    return Action::None;
}

void Renderer::setupButtons() {
    newGameButton.set(font, "НОВАЯ ИГРА", {Const::ButtonX, Const::NewGameButtonY, Const::ButtonW, Const::ButtonH});
    exitButton.set(font, "ВЫХОД", {Const::ButtonX, Const::ExitButtonY, Const::ButtonW, Const::ButtonH});
}

void Renderer::drawBackground(sf::RenderWindow& window) const {
    drawRect(window, {0.0f, 0.0f, static_cast<float>(Const::WindowWidth), static_cast<float>(Const::WindowHeight)},
        toSf(Const::Background), sf::Color::Transparent, 0.0f);

    sf::VertexArray grid(sf::Lines);
    const float step = 64.0f;
    for (float x = -Const::WindowHeight; x < Const::WindowWidth; x += step) {
        grid.append(sf::Vertex({x, 0.0f}, toSf(Const::DiamondGrid)));
        grid.append(sf::Vertex({x + Const::WindowHeight, static_cast<float>(Const::WindowHeight)}, toSf(Const::DiamondGrid)));
        grid.append(sf::Vertex({x, static_cast<float>(Const::WindowHeight)}, toSf(Const::DiamondGrid)));
        grid.append(sf::Vertex({x + Const::WindowHeight, 0.0f}, toSf(Const::DiamondGrid)));
    }
    window.draw(grid);
}

void Renderer::drawOrnamentStrip(sf::RenderWindow& window, float y) const {
    drawRoundedRect(window, {76.0f, y, static_cast<float>(Const::WindowWidth) - 152.0f, Const::OrnamentH},
        10.0f, toSf(Const::OrnamentRed), toSf(Const::OrnamentGold), 1.0f);

    for (float x = 104.0f; x < Const::WindowWidth - 104.0f; x += 86.0f) {
        sf::ConvexShape diamond(4);
        diamond.setPoint(0, {x + 18.0f, y + Const::OrnamentH / 2.0f - 13.0f});
        diamond.setPoint(1, {x + 31.0f, y + Const::OrnamentH / 2.0f});
        diamond.setPoint(2, {x + 18.0f, y + Const::OrnamentH / 2.0f + 13.0f});
        diamond.setPoint(3, {x + 5.0f, y + Const::OrnamentH / 2.0f});
        diamond.setFillColor(toSf(Const::OrnamentCream));
        window.draw(diamond);

        sf::VertexArray horn(sf::LineStrip, 6);
        horn[0].position = {x + 38.0f, y + 29.0f};
        horn[1].position = {x + 50.0f, y + 29.0f};
        horn[2].position = {x + 50.0f, y + 16.0f};
        horn[3].position = {x + 64.0f, y + 16.0f};
        horn[4].position = {x + 64.0f, y + 28.0f};
        horn[5].position = {x + 76.0f, y + 28.0f};
        for (std::size_t i = 0; i < horn.getVertexCount(); ++i) {
            horn[i].color = toSf(Const::OrnamentGold);
        }
        window.draw(horn);
    }
}

void Renderer::drawBoard(sf::RenderWindow& window, const Game& game, int hoveredPit) const {
    drawRoundedRect(window, {Const::BoardX - 8.0f, Const::BoardY - 8.0f, Const::BoardW + 16.0f, Const::BoardH + 16.0f},
        18.0f, toSf(Const::BoardBorder), toSf(Const::BoardBorder), 0.0f);
    drawRoundedRect(window, {Const::BoardX, Const::BoardY, Const::BoardW, Const::BoardH},
        14.0f, toSf(Const::BoardFill), toSf(Const::BoardBorder), 3.0f);

    drawKazan(window, "Казан черных", game.player(Const::PlayerBlack),
        {Const::BlackKazanX, Const::KazanY, Const::KazanW, Const::KazanH}, false);
    drawKazan(window, "Казан белых", game.player(Const::PlayerWhite),
        {Const::WhiteKazanX, Const::KazanY, Const::KazanW, Const::KazanH}, true);

    for (int i = 0; i < Const::PitCount; ++i) {
        drawPit(window, game, i, pitCenter(i), hoveredPit == i);
    }
}

void Renderer::drawPit(sf::RenderWindow& window, const Game& game, int globalIndex, sf::Vector2f center, bool hovered) const {
    const Pit& currentPit = game.board().pit(globalIndex);
    const bool isWhite = currentPit.owner() == Const::PlayerWhite;
    const bool active = game.board().canMove(game.currentPlayerId(), globalIndex) && !game.isGameOver();
    const bool selected = game.hasSelectedPit() && game.selectedPitIndex() == globalIndex;
    const bool previewEnd = game.currentPreview().valid && game.currentPreview().endIndex == globalIndex;

    sf::Color fill = isWhite ? toSf(Const::WhitePitFill) : toSf(Const::BlackPitFill);
    sf::Color rim = isWhite ? toSf(Const::WhitePitRim) : toSf(Const::BlackPitRim);

    if (currentPit.isTuz()) {
        fill = currentPit.tuzOwner() == Const::PlayerWhite
            ? toSf(Const::TuzTerracotta)
            : toSf(Const::TuzDarkTeal);
        rim = toSf(Const::TuzGold);
    }

    // Selected and preview-end pits are highlighted here; rules stay in Board/Game.
    if (selected || previewEnd || (hovered && active)) {
        sf::CircleShape glow(Const::PitRadius + 8.0f, 52);
        glow.setOrigin(Const::PitRadius + 8.0f, Const::PitRadius + 8.0f);
        glow.setPosition(center);
        glow.setFillColor(selected ? sf::Color(224, 184, 102, 70) : sf::Color(76, 220, 196, 55));
        window.draw(glow);
    }

    sf::CircleShape rimCircle(Const::PitRadius + 4.0f, 64);
    rimCircle.setOrigin(Const::PitRadius + 4.0f, Const::PitRadius + 4.0f);
    rimCircle.setPosition(center);
    if (selected) {
        rimCircle.setFillColor(toSf(Const::HoverGold));
    } else if (previewEnd) {
        rimCircle.setFillColor(toSf(Const::PreviewEnd));
    } else if (hovered && active) {
        rimCircle.setFillColor(toSf(Const::HoverGold));
    } else if (active) {
        rimCircle.setFillColor(toSf(Const::ActiveTeal));
    } else {
        rimCircle.setFillColor(rim);
    }
    window.draw(rimCircle);

    sf::CircleShape pit(Const::PitRadius, 64);
    pit.setOrigin(Const::PitRadius, Const::PitRadius);
    pit.setPosition(center);
    pit.setFillColor(fill);
    window.draw(pit);

    if (currentPit.isTuz()) {
        sf::CircleShape tuzRing(Const::PitRadius + 9.0f, 64);
        tuzRing.setOrigin(Const::PitRadius + 9.0f, Const::PitRadius + 9.0f);
        tuzRing.setPosition(center);
        tuzRing.setFillColor(sf::Color::Transparent);
        tuzRing.setOutlineColor(toSf(Const::TuzGold));
        tuzRing.setOutlineThickness(4.0f);
        window.draw(tuzRing);
        drawText(window, font, "ТУЗ", 11, toSf(Const::TuzGold),
            {center.x, center.y - 47.0f}, true, sf::Text::Bold, 1.0f);
    }

    if (previewEnd) {
        drawText(window, font, "цель", 11, toSf(Const::PreviewEnd),
            {center.x, center.y - 45.0f}, true, sf::Text::Bold);
    }

    drawStonesInCircle(window, {center.x, center.y - 6.0f}, currentPit.stones(), 26.0f, 6.6f, 24);

    const sf::Color textColor = isWhite ? toSf(Const::TextDark) : toSf(Const::TextLight);
    drawText(window, font, std::to_string(currentPit.stones()), 16,
        textColor, {center.x, center.y + 26.0f}, true, sf::Text::Bold);

    const bool topRow = currentPit.owner() == Const::PlayerBlack;
    const float numberY = topRow ? center.y - 58.0f : center.y + 58.0f;
    drawText(window, font, std::to_string(Board::pitNumberOf(globalIndex)), 20, toSf(Const::TextLight),
        {center.x, numberY}, true, sf::Text::Bold);
}

void Renderer::drawKazan(sf::RenderWindow& window, const std::string& label, const Player& player, sf::FloatRect bounds, bool light) const {
    const sf::Color fill = light ? sf::Color(118, 78, 36) : sf::Color(28, 16, 9);
    drawRoundedRect(window, bounds, 18.0f, fill, toSf(Const::BoardBorder), 3.0f);
    drawText(window, font, label, 17, toSf(Const::TextLight), {bounds.left + 18.0f, bounds.top + 13.0f});

    const sf::FloatRect stonesArea{bounds.left + 18.0f, bounds.top + 42.0f, bounds.width - 78.0f, bounds.height - 54.0f};
    drawStonesInRect(window, stonesArea, player.kazan());

    sf::FloatRect badge{bounds.left + bounds.width - 54.0f, bounds.top + 16.0f, 38.0f, 34.0f};
    drawRoundedRect(window, badge, 7.0f, toSf(Const::KazanBadge), toSf(Const::OrnamentGold), 1.0f);
    drawText(window, font, std::to_string(player.kazan()), 20, toSf(Const::TextDark),
        {badge.left + badge.width / 2.0f, badge.top + badge.height / 2.0f + 1.0f}, true, sf::Text::Bold);
}

void Renderer::drawHud(sf::RenderWindow& window, const Game& game) const {
    drawText(window, font, "ТОГУЗ КОРГООЛ", 34, toSf(Const::TextLight),
        {Const::WindowWidth / 2.0f, 28.0f}, true, sf::Text::Bold);

    const std::string turn = game.isGameOver()
        ? "Партия завершена"
        : "Ход: " + game.currentPlayer().name();
    drawText(window, font, turn, 22, toSf(Const::OrnamentGold),
        {Const::WindowWidth / 2.0f, 70.0f}, true, sf::Text::Bold);

    drawText(window, font, "ЧЕРНЫЕ: " + std::to_string(game.player(Const::PlayerBlack).kazan()),
        18, toSf(Const::TextLight), {42.0f, 24.0f}, false, sf::Text::Bold);
    drawText(window, font, "БЕЛЫЕ: " + std::to_string(game.player(Const::PlayerWhite).kazan()),
        18, toSf(Const::TextLight), {42.0f, 54.0f}, false, sf::Text::Bold);
}

void Renderer::drawLog(sf::RenderWindow& window, const Game& game) const {
    drawRoundedRect(window, {Const::LogX, Const::LogY, Const::LogW, Const::LogH},
        10.0f, sf::Color(20, 8, 2, 230), toSf(Const::BoardBorder), 2.0f);

    const auto& log = game.log();
    const int start = std::max(0, static_cast<int>(log.size()) - 4);
    float y = Const::LogY + 8.0f;
    for (int i = start; i < static_cast<int>(log.size()); ++i) {
        const bool latest = i == static_cast<int>(log.size()) - 1;
        drawText(window, font, log[i], latest ? 15 : 13,
            latest ? toSf(Const::OrnamentGold) : toSf(Const::TextLight),
            {Const::LogX + 18.0f, y});
        y += latest ? 18.0f : 15.0f;
    }
}

void Renderer::drawOverlay(sf::RenderWindow& window, const Game& game) const {
    drawRect(window, {0.0f, 0.0f, static_cast<float>(Const::WindowWidth), static_cast<float>(Const::WindowHeight)},
        toSf(Const::Overlay), sf::Color::Transparent, 0.0f);

    const sf::FloatRect box{350.0f, 286.0f, 500.0f, 180.0f};
    drawRoundedRect(window, box, 14.0f, sf::Color(32, 12, 3), toSf(Const::OrnamentGold), 3.0f);

    std::string title = "ИГРА ОКОНЧЕНА";
    std::string message = game.isDraw()
        ? "НИЧЬЯ 81:81"
        : std::string("ПОБЕДИТЕЛЬ: ") + (game.winnerId() == Const::PlayerWhite ? "БЕЛЫЕ" : "ЧЕРНЫЕ");
    drawText(window, font, title, 26, toSf(Const::TextLight), {box.left + box.width / 2.0f, box.top + 54.0f}, true, sf::Text::Bold);
    drawText(window, font, message, 24, toSf(Const::OrnamentGold), {box.left + box.width / 2.0f, box.top + 108.0f}, true, sf::Text::Bold);
}

void Renderer::drawStonesInCircle(sf::RenderWindow& window, sf::Vector2f center, int count, float radius, float stoneRadius, int maxVisible) const {
    const int visible = std::min(count, maxVisible);
    if (visible <= 0) {
        return;
    }

    drawStone(window, center, stoneRadius);
    int drawn = 1;
    for (int ring = 1; drawn < visible; ++ring) {
        const int ringCount = ring * 6;
        const float ringRadius = std::min(radius, static_cast<float>(ring) * stoneRadius * 2.2f);
        for (int i = 0; i < ringCount && drawn < visible; ++i, ++drawn) {
            const float angle = 2.0f * Pi * static_cast<float>(i) / static_cast<float>(ringCount);
            drawStone(window, {center.x + std::cos(angle) * ringRadius, center.y + std::sin(angle) * ringRadius}, stoneRadius);
        }
    }
}

void Renderer::drawStonesInRect(sf::RenderWindow& window, sf::FloatRect bounds, int count) const {
    const float radius = 5.9f;
    const float step = radius * 2.25f;
    const int columns = std::max(1, static_cast<int>(bounds.width / step));

    for (int i = 0; i < count; ++i) {
        const int column = i % columns;
        const int row = i / columns;
        const float x = bounds.left + radius + static_cast<float>(column) * step;
        const float y = bounds.top + radius + static_cast<float>(row) * step;
        if (y + radius > bounds.top + bounds.height) {
            break;
        }
        drawStone(window, {x, y}, radius);
    }
}

sf::Vector2f Renderer::pitCenter(int globalIndex) const {
    if (globalIndex < Const::BlackStart) {
        const int local = Board::localIndexOf(globalIndex);
        return {Const::PitStartX + Const::PitGapX * static_cast<float>(local), Const::WhitePitY};
    }

    const int local = Board::localIndexOf(globalIndex);
    const int column = Const::PitsPerPlayer - 1 - local;
    return {Const::PitStartX + Const::PitGapX * static_cast<float>(column), Const::BlackPitY};
}
