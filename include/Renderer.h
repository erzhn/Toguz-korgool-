#pragma once

#include "Game.h"
#include "UIButton.h"

#include <SFML/Graphics.hpp>

class Renderer {
public:
    enum class Action {
        None,
        NewGame,
        Exit
    };

    bool load();
    void draw(sf::RenderWindow& window, const Game& game, sf::Vector2i mousePosition);

    int hitTestPit(sf::Vector2f point) const;
    Action hitTestAction(sf::Vector2f point) const;

private:
    void setupButtons();
    void drawBackground(sf::RenderWindow& window) const;
    void drawOrnamentStrip(sf::RenderWindow& window, float y) const;
    void drawBoard(sf::RenderWindow& window, const Game& game, int hoveredPit) const;
    void drawPit(sf::RenderWindow& window, const Game& game, int globalIndex, sf::Vector2f center, bool hovered) const;
    void drawKazan(sf::RenderWindow& window, const std::string& label, const Player& player, sf::FloatRect bounds, bool light) const;
    void drawHud(sf::RenderWindow& window, const Game& game) const;
    void drawLog(sf::RenderWindow& window, const Game& game) const;
    void drawOverlay(sf::RenderWindow& window, const Game& game) const;
    void drawStonesInCircle(sf::RenderWindow& window, sf::Vector2f center, int count, float radius, float stoneRadius, int maxVisible) const;
    void drawStonesInRect(sf::RenderWindow& window, sf::FloatRect bounds, int count) const;

    sf::Vector2f pitCenter(int globalIndex) const;

    sf::Font font;
    UIButton newGameButton;
    UIButton exitButton;
};
