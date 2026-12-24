#include "Constants.h"
#include "Game.h"
#include "Renderer.h"

#include <SFML/Graphics.hpp>

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <iostream>
#include <string>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

namespace {
std::filesystem::path programDirectory(const char* programName) {
#ifdef _WIN32
    (void)programName;
    wchar_t path[MAX_PATH]{};
    if (GetModuleFileNameW(nullptr, path, MAX_PATH) < MAX_PATH) {
        return std::filesystem::path(path).parent_path();
    }
    return {};
#else
    return std::filesystem::path(programName).parent_path();
#endif
}

// Keeps the 1200x780 layout and its proportions in a window of any size.
sf::View fittedView(sf::Vector2u windowSize) {
    const float width = static_cast<float>(std::max(1u, windowSize.x));
    const float height = static_cast<float>(std::max(1u, windowSize.y));
    const float scale = std::min(width / Const::WindowWidth, height / Const::WindowHeight);
    // Whole pixels keep the text sharp.
    const float viewW = std::max(1.0f, std::round(Const::WindowWidth * scale));
    const float viewH = std::max(1.0f, std::round(Const::WindowHeight * scale));

    sf::View view(sf::FloatRect(0.0f, 0.0f, Const::WindowWidth, Const::WindowHeight));
    view.setViewport({std::floor((width - viewW) / 2.0f) / width, std::floor((height - viewH) / 2.0f) / height,
        viewW / width, viewH / height});
    return view;
}

// The full size, or a smaller one when the screen is too low for it.
sf::VideoMode windowMode() {
    constexpr float TitleAndTaskbar = 90.0f;
    const sf::VideoMode desktop = sf::VideoMode::getDesktopMode();
    const float scale = std::min({1.0f, static_cast<float>(desktop.width) / Const::WindowWidth,
        (static_cast<float>(desktop.height) - TitleAndTaskbar) / Const::WindowHeight});
    if (scale <= 0.0f) {
        return sf::VideoMode(Const::WindowWidth, Const::WindowHeight);
    }
    return sf::VideoMode(static_cast<unsigned>(Const::WindowWidth * scale), static_cast<unsigned>(Const::WindowHeight * scale));
}

void startNewGame(Game& game, UiState& ui) {
    game.newGame();
    ui.gameStarted = true;
    ui.screen = Screen::Game;
}

void handleAction(Renderer::Action action, sf::RenderWindow& window, Game& game, UiState& ui) {
    const bool confirmed = ui.confirmNewGame;
    ui.confirmNewGame = false;

    switch (action) {
    case Renderer::Action::NewGame:
        // An unfinished game is lost for good, so ask once more.
        if (ui.gameStarted && game.canUndo() && !game.isGameOver() && !confirmed) {
            ui.confirmNewGame = true;
        } else {
            startNewGame(game, ui);
        }
        break;
    case Renderer::Action::Continue:
        ui.screen = Screen::Game;
        break;
    case Renderer::Action::Undo:
        game.undo();
        break;
    case Renderer::Action::OpenRules:
        ui.rulesFrom = ui.screen;
        ui.screen = Screen::Rules;
        break;
    case Renderer::Action::CloseRules:
        ui.screen = ui.rulesFrom;
        break;
    case Renderer::Action::OpenMenu:
        ui.screen = Screen::Menu;
        break;
    case Renderer::Action::Exit:
        window.close();
        break;
    case Renderer::Action::None:
        break;
    }
}

// Esc goes one step back: the selection, then the menu. In the menu it returns to the game.
void handleEscape(Game& game, UiState& ui) {
    if (ui.screen == Screen::Rules) {
        ui.screen = ui.rulesFrom;
    } else if (ui.screen == Screen::Menu) {
        if (ui.confirmNewGame) {
            ui.confirmNewGame = false;
        } else if (ui.gameStarted) {
            ui.screen = Screen::Game;
        }
    } else if (game.hasSelectedPit()) {
        game.clearSelection();
    } else {
        ui.screen = Screen::Menu;
    }
}

void handleKey(Game& game, UiState& ui, const sf::Event::KeyEvent& key) {
    if (key.code == sf::Keyboard::Escape) {
        handleEscape(game, ui);
    } else if (ui.screen != Screen::Game) {
        return;
    } else if (key.control && key.code == sf::Keyboard::Z) {
        game.undo();
    } else if (key.code >= sf::Keyboard::Num1 && key.code <= sf::Keyboard::Num9) {
        game.handleMove(Board::globalIndexOf(game.currentPlayerId(), key.code - sf::Keyboard::Num1));
    } else if (key.code >= sf::Keyboard::Numpad1 && key.code <= sf::Keyboard::Numpad9) {
        game.handleMove(Board::globalIndexOf(game.currentPlayerId(), key.code - sf::Keyboard::Numpad1));
    }
}

void handleClick(sf::Vector2f mouse, const Renderer& renderer, sf::RenderWindow& window, Game& game, UiState& ui) {
    const Renderer::Action action = renderer.hitTestAction(game, ui, mouse);
    handleAction(action, window, game, ui);
    // A click anywhere except an own pit cancels the selection.
    if (action == Renderer::Action::None && ui.screen == Screen::Game
        && !game.handleMove(renderer.hitTestPit(mouse))) {
        game.clearSelection();
    }
}
}

int main(int, char* argv[]) {
    Game game;
    UiState ui;

    sf::ContextSettings settings;
    settings.antialiasingLevel = 4;
    sf::RenderWindow window(windowMode(), "Toguz Korgool", sf::Style::Default, settings);
    window.setFramerateLimit(Const::FrameRateLimit);
    window.setKeyRepeatEnabled(false);
    window.setView(fittedView(window.getSize()));

    Renderer renderer;
    const std::string missing = renderer.load(programDirectory(argv[0]));
    if (!missing.empty()) {
        std::cerr << "Cannot read " << missing << ". The assets folder must be next to the program." << std::endl;
        return 1;
    }

    while (window.isOpen()) {
        sf::Event event{};
        while (window.pollEvent(event)) {
            if (event.type == sf::Event::Closed) {
                window.close();
            } else if (event.type == sf::Event::Resized) {
                window.setView(fittedView({event.size.width, event.size.height}));
            } else if (event.type == sf::Event::KeyPressed) {
                handleKey(game, ui, event.key);
            } else if (event.type == sf::Event::MouseButtonPressed
                && event.mouseButton.button == sf::Mouse::Left) {
                handleClick(window.mapPixelToCoords({event.mouseButton.x, event.mouseButton.y}),
                    renderer, window, game, ui);
            }
        }

        window.clear(Draw::toSf(Const::Field));
        renderer.draw(window, game, ui, window.mapPixelToCoords(sf::Mouse::getPosition(window)));
        window.display();
    }

    return 0;
}
