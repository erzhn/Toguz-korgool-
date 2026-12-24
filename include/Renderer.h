#pragma once

#include "Draw.h"
#include "Game.h"
#include "UIButton.h"

#include <SFML/Graphics.hpp>

#include <filesystem>
#include <map>
#include <string>
#include <vector>

enum class Screen {
    Menu,
    Game,
    Rules
};

// What the window shows. Rules of the game know nothing about it.
struct UiState {
    Screen screen = Screen::Menu;
    Screen rulesFrom = Screen::Menu; // Where the rules were opened.
    bool gameStarted = false;
    bool confirmNewGame = false;     // The next click on "new game" drops the current one.
};

class Renderer {
public:
    enum class Action {
        None,
        NewGame,
        Continue,
        Undo,
        OpenRules,
        CloseRules,
        OpenMenu,
        Exit
    };

    // Looks for the assets folder next to the program first, then in the working directory and above.
    // Returns the name of the file that could not be read, or an empty string.
    std::string load(const std::filesystem::path& programDirectory);
    void draw(sf::RenderWindow& window, const Game& game, const UiState& ui, sf::Vector2f mouse);

    // -1 when there is no pit at the point.
    int hitTestPit(sf::Vector2f point) const;
    Action hitTestAction(const Game& game, const UiState& ui, sf::Vector2f point) const;

private:
    struct FontFile {
        std::vector<char> data; // sf::Font reads from this buffer while it is in use.
        sf::Font font;
    };

    struct ActionButton {
        Action action;
        UIButton button;
    };

    // Columns of assets/ui/pits.png.
    enum class PitState {
        Normal,
        Available,
        Selected,
        Target,
        WhiteTuz,
        BlackTuz,
        Hovered
    };

    struct PitView {
        int owner = Const::PlayerWhite;
        PitState state = PitState::Normal;
        int stones = 0;
        int added = 0; // Stones that a previewed move puts here.
        int number = 1;
    };

    // Places of stones in a pit, relative to the middle of the pile.
    struct Pile {
        float stoneSize = 18.0f;
        std::vector<sf::Vector2f> centers;
    };

    std::vector<ActionButton> buttons(const Game& game, const UiState& ui) const;

    void drawMenu(sf::RenderWindow& window) const;
    void drawGame(sf::RenderWindow& window, const Game& game, int hoveredPit);
    void drawRules(sf::RenderWindow& window);
    void drawResult(sf::RenderWindow& window, const Game& game) const;

    void drawPit(sf::RenderWindow& window, const PitView& pit, sf::Vector2f position);
    void drawKazan(sf::RenderWindow& window, const Player& player) const;
    void drawHint(sf::RenderWindow& window, const Game& game) const;
    void drawLog(sf::RenderWindow& window, const Game& game) const;
    void drawStone(sf::RenderWindow& window, sf::Vector2f center, float size, bool added) const;
    void drawEmblem(sf::RenderWindow& window, sf::Vector2f position, float size, Const::Color color) const;
    void drawPicture(sf::RenderWindow& window, const sf::Texture& texture, sf::Vector2f position, float width) const;

    PitView pitView(const Game& game, int globalIndex, bool hovered) const;
    const Pile& pile(int count);
    static sf::Vector2f pitPosition(int globalIndex);

    FontFile titleFont;  // Unbounded SemiBold
    FontFile numberFont; // Unbounded Bold
    FontFile textFont;   // Golos Text Regular
    FontFile smallFont;  // Golos Text Medium
    FontFile strongFont; // Golos Text SemiBold

    sf::Texture boardPicture;
    sf::Texture menuPicture;
    sf::Texture panelPicture;
    sf::Texture pitPictures;
    sf::Texture stonePictures;
    sf::Texture emblemPicture;

    std::map<int, Pile> piles;
};
