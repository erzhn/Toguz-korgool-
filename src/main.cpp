#include "Constants.h"
#include "Game.h"
#include "Renderer.h"

#include <SFML/Graphics.hpp>
#include <iostream>

int main() {
    sf::RenderWindow window(
        sf::VideoMode(Const::WindowWidth, Const::WindowHeight),
        "Toguz Korgool"
    );
    window.setFramerateLimit(Const::FrameRateLimit);

    Game game;
    Renderer renderer;
    if (!renderer.load()) {
        std::cerr << "Failed to load font assets/fonts/Roboto-Regular.ttf" << std::endl;
        return 1;
    }

    while (window.isOpen()) {
        sf::Event event{};
        while (window.pollEvent(event)) {
            if (event.type == sf::Event::Closed) {
                window.close();
            }

            if (event.type == sf::Event::MouseButtonPressed
                && event.mouseButton.button == sf::Mouse::Left) {
                const sf::Vector2f mouse(
                    static_cast<float>(event.mouseButton.x),
                    static_cast<float>(event.mouseButton.y)
                );

                const Renderer::Action action = renderer.hitTestAction(mouse);
                if (action == Renderer::Action::NewGame) {
                    game.newGame();
                } else if (action == Renderer::Action::Exit) {
                    window.close();
                } else {
                    const int pitIndex = renderer.hitTestPit(mouse);
                    if (pitIndex != -1) {
                        game.handleMove(pitIndex);
                    }
                }
            }
        }

        window.clear();
        renderer.draw(window, game, sf::Mouse::getPosition(window));
        window.display();
    }

    return 0;
}
