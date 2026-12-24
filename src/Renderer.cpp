#include "Renderer.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <fstream>
#include <iterator>
#include <utility>

namespace {
constexpr float PitCenterX = Const::PitW / 2.0f;
constexpr float PileCenterY = 82.0f; // The same for both rows: closer to the wide end of a pit.

const std::string Hint =
    "Первое нажатие покажет, куда лягут коргоолы, второе сделает ход.";

std::vector<char> readFile(const std::filesystem::path& path) {
    // Read files here: SFML cannot open every non-Latin path on Windows.
    std::ifstream file(path, std::ios::binary);
    return {std::istreambuf_iterator<char>(file), {}};
}

// Transparent pixels of a picture are black, which would darken the edges of a tinted one.
void makeWhite(sf::Image& image) {
    const sf::Vector2u size = image.getSize();
    for (unsigned y = 0; y < size.y; ++y) {
        for (unsigned x = 0; x < size.x; ++x) {
            image.setPixel(x, y, sf::Color(255, 255, 255, image.getPixel(x, y).a));
        }
    }
}

std::string sideName(int playerId) {
    return playerId == Const::PlayerWhite ? "Ак" : "Кара";
}

std::string pitText(int globalIndex) {
    return std::to_string(Board::pitNumberOf(globalIndex));
}

// "коргоол", "коргоола", "коргоолов"
std::string stonesText(int count) {
    const int ten = count % 10;
    const int hundred = count % 100;
    const bool teen = hundred >= 11 && hundred <= 14;
    const char* word = !teen && ten == 1 ? " коргоол"
        : !teen && ten >= 2 && ten <= 4 ? " коргоола"
        : " коргоолов";
    return std::to_string(count) + word;
}

std::string moveText(const MoveResult& move) {
    std::string value = "без захвата";
    if (move.type == MoveType::Capture) {
        value = "захват, +" + std::to_string(move.capturedStones);
    } else if (move.type == MoveType::Tuz) {
        value = "туз в лунке " + std::to_string(move.tuzLocalIndex + 1) + ", +" + std::to_string(move.capturedStones);
    } else if (move.lastBoardPitIndex == -1) {
        value = "последний лёг в туз";
    }
    if (move.collectedStones > 0) {
        value += ", остаток +" + std::to_string(move.collectedStones);
    }
    return value;
}

std::pair<std::string, std::string> previewText(const Game& game) {
    const MovePreview& preview = game.currentPreview();
    const std::string confirm = " Нажмите лунку " + pitText(preview.startIndex) + " ещё раз, чтобы сходить.";
    if (!preview.lastStoneLandsOnBoard) {
        return {"Последний коргоол ляжет в туз", "Он уйдёт в казан, захвата не будет." + confirm};
    }

    const std::string target = "Последний коргоол ляжет в лунку " + pitText(preview.endIndex)
        + " стороны " + sideName(preview.endPlayerId);
    const std::string gain = "+" + std::to_string(preview.capturedStones) + " в казан " + sideName(preview.startPlayerId);
    if (preview.willCreateTuz) {
        return {"Туз: " + gain, target + ", она станет тузом." + confirm};
    }
    if (preview.willCapture) {
        return {"Захват: " + gain,
            target + ", там станет " + std::to_string(preview.capturedStones) + "." + confirm};
    }
    return {"Без захвата", target + "." + confirm};
}

std::pair<std::string, std::string> resultText(const Game& game) {
    if (game.isDraw()) {
        return {"Партия окончена", "У обоих игроков по 81 коргоолу, это ничья."};
    }
    const std::string winner = sideName(game.winnerId());
    if (!game.log().empty() && game.log().back().collectedStones > 0) {
        return {"Партия окончена", "Ходить нечем: " + winner + " побеждают по числу коргоолов."};
    }
    return {"Партия окончена",
        winner + " первыми собрали " + stonesText(game.player(game.winnerId()).kazan()) + "."};
}

std::pair<std::string, std::string> turnText(const Game& game) {
    const bool white = game.currentPlayerId() == Const::PlayerWhite;
    const std::string title = white ? "Ходит Ак (белые)" : "Ходит Кара (чёрные)";
    if (!game.log().empty() && game.log().back().type == MoveType::Tuz) {
        const MoveResult& last = game.log().back();
        const std::string owner = sideName(last.playerId);
        return {title, owner + " объявили туз в лунке " + std::to_string(last.tuzLocalIndex + 1)
            + ". Все коргоолы, которые туда попадут, уйдут в казан " + owner + "."};
    }
    return {title, std::string("Выберите лунку в ") + (white ? "нижнем" : "верхнем") + " ряду. " + Hint};
}
}

std::string Renderer::load(const std::filesystem::path& programDirectory) {
    const std::string probe = "assets/ui/board.png";
    std::filesystem::path root;
    for (const std::filesystem::path& candidate : {programDirectory, std::filesystem::path("."),
             std::filesystem::path(".."), std::filesystem::path("../..")}) {
        if (std::filesystem::exists(candidate / probe)) {
            root = candidate;
            break;
        }
    }

    const std::pair<std::string, FontFile*> fonts[] = {
        {"assets/fonts/Unbounded-SemiBold.ttf", &titleFont},
        {"assets/fonts/Unbounded-Bold.ttf", &numberFont},
        {"assets/fonts/GolosText-Regular.ttf", &textFont},
        {"assets/fonts/GolosText-Medium.ttf", &smallFont},
        {"assets/fonts/GolosText-SemiBold.ttf", &strongFont}
    };
    for (const auto& [name, file] : fonts) {
        file->data = readFile(root / name);
        if (file->data.empty() || !file->font.loadFromMemory(file->data.data(), file->data.size())) {
            return name;
        }
    }

    const std::pair<std::string, sf::Texture*> pictures[] = {
        {probe, &boardPicture},
        {"assets/ui/menu.png", &menuPicture},
        {"assets/ui/panel.png", &panelPicture},
        {"assets/ui/pits.png", &pitPictures},
        {"assets/ui/stones.png", &stonePictures},
        {"assets/ui/emblem.png", &emblemPicture}
    };
    for (const auto& [name, texture] : pictures) {
        const std::vector<char> data = readFile(root / name);
        sf::Image image;
        if (data.empty() || !image.loadFromMemory(data.data(), data.size())) {
            return name;
        }
        if (texture == &emblemPicture) {
            makeWhite(image);
        }
        if (!texture->loadFromImage(image)) {
            return name;
        }
        // The pictures are larger than their place in the window, so smaller copies are needed.
        texture->setSmooth(true);
        texture->generateMipmap();
    }
    return {};
}

void Renderer::draw(sf::RenderWindow& window, const Game& game, const UiState& ui, sf::Vector2f mouse) {
    if (ui.screen == Screen::Menu) {
        drawMenu(window);
    } else if (ui.screen == Screen::Rules) {
        drawRules(window);
    } else {
        drawGame(window, game, hitTestPit(mouse));
    }

    const Draw::TextStyle style{&strongFont.font, 16.0f, 24.0f};
    for (const ActionButton& item : buttons(game, ui)) {
        item.button.draw(window, style, item.button.contains(mouse));
    }
}

int Renderer::hitTestPit(sf::Vector2f point) const {
    for (int i = 0; i < Const::PitCount; ++i) {
        if (sf::FloatRect(pitPosition(i), {Const::PitW, Const::PitH}).contains(point)) {
            return i;
        }
    }
    return -1;
}

Renderer::Action Renderer::hitTestAction(const Game& game, const UiState& ui, sf::Vector2f point) const {
    for (const ActionButton& item : buttons(game, ui)) {
        if (item.button.contains(point)) {
            return item.action;
        }
    }
    return Action::None;
}

std::vector<Renderer::ActionButton> Renderer::buttons(const Game& game, const UiState& ui) const {
    using Kind = UIButton::Kind;

    if (ui.screen == Screen::Menu) {
        return {
            {Action::NewGame, {ui.confirmNewGame ? "Сбросить партию?" : "Новая партия", {128.0f, 362.0f, 280.0f, 48.0f}, Kind::Main}},
            {Action::Continue, {"Продолжить", {128.0f, 422.0f, 280.0f, 48.0f}, Kind::Normal, ui.gameStarted}},
            {Action::OpenRules, {"Правила", {128.0f, 482.0f, 280.0f, 48.0f}}},
            {Action::Exit, {"Выход", {128.0f, 542.0f, 280.0f, 48.0f}}}
        };
    }
    if (ui.screen == Screen::Rules) {
        const std::string label = ui.rulesFrom == Screen::Game ? "Вернуться к партии" : "Вернуться в меню";
        return {{Action::CloseRules, {label, {894.0f, 30.0f, 194.0f, 44.0f}}}};
    }
    if (game.isGameOver()) {
        return {
            {Action::NewGame, {"Новая партия", {480.0f, 482.0f, 146.0f, 44.0f}}},
            {Action::OpenMenu, {"Меню", {638.0f, 482.0f, 82.0f, 44.0f}}}
        };
    }
    return {
        {Action::Undo, {"Отменить ход", {767.0f, 16.0f, 146.0f, 44.0f}, Kind::Normal, game.canUndo()}},
        {Action::OpenRules, {"Правила", {921.0f, 16.0f, 105.0f, 44.0f}}},
        {Action::OpenMenu, {"Меню", {1034.0f, 16.0f, 82.0f, 44.0f}}}
    };
}

void Renderer::drawMenu(sf::RenderWindow& window) const {
    const sf::Color light = Draw::toSf(Const::TextLight);
    drawPicture(window, menuPicture, {0.0f, 0.0f}, Const::WindowWidth);

    const Draw::TextStyle title{&titleFont.font, 44.0f, 50.0f};
    Draw::text(window, title, "Тогуз", {128.0f, 166.0f}, light);
    Draw::text(window, title, "коргоол", {128.0f, 216.0f}, light);
    Draw::paragraph(window, {&textFont.font, 16.0f, 24.0f},
        "Кыргызская игра для двоих. Соберите в своём казане 82 коргоола раньше соперника.",
        {128.0f, 282.0f}, 380.0f, light);
}

void Renderer::drawGame(sf::RenderWindow& window, const Game& game, int hoveredPit) {
    drawPicture(window, boardPicture, {0.0f, 0.0f}, Const::WindowWidth);
    drawEmblem(window, {84.0f, 18.0f}, 40.0f, Const::TextLight);
    Draw::text(window, {&titleFont.font, 18.0f, 22.0f}, "Тогуз коргоол", {136.0f, 27.0f}, Draw::toSf(Const::TextLight));

    drawKazan(window, game.player(Const::PlayerBlack));
    drawKazan(window, game.player(Const::PlayerWhite));
    for (int i = 0; i < Const::PitCount; ++i) {
        drawPit(window, pitView(game, i, hoveredPit == i), pitPosition(i));
    }
    drawHint(window, game);
    drawLog(window, game);

    if (game.isGameOver()) {
        drawResult(window, game);
    }
}

void Renderer::drawRules(sf::RenderWindow& window) {
    struct Card {
        const char* title;
        const char* text;
        PitView pit;
    };
    static const Card cards[] = {
        {"Цель", "В каждой лунке по 9 коргоолов, всего 162. Побеждает тот, у кого в казане первым станет 82. "
                 "Счёт 81:81 означает ничью.",
            {Const::PlayerWhite, PitState::Normal, 9, 0, 1}},
        {"Ход", "Возьмите коргоолы из своей лунки, один оставьте в ней, остальные разложите по одному дальше по кругу. "
                "Одиночный коргоол просто переходит в следующую лунку.",
            {Const::PlayerWhite, PitState::Selected, 5, 0, 1}},
        {"Захват", "Если последний коргоол лёг в лунку соперника и в ней стало чётное число, все они уходят в ваш казан.",
            {Const::PlayerBlack, PitState::Target, 6, 0, 1}},
        {"Туз", "Если в лунке соперника стало ровно 3, она становится вашим тузом. "
                "Коргоолы оттуда идут в ваш казан до конца партии.",
            {Const::PlayerBlack, PitState::WhiteTuz, 0, 0, 7}},
        {"Когда туза нет", "Туз бывает один за партию. Нельзя взять девятую лунку и лунку с тем же номером, "
                           "что у туза соперника.",
            {Const::PlayerBlack, PitState::Normal, 3, 0, 9}},
        {"Конец партии", "Если ходить нечем, соперник забирает в казан все коргоолы, которые остались на его стороне.",
            {Const::PlayerWhite, PitState::Normal, 0, 0, 1}}
    };
    constexpr float CardW = 476.0f;
    constexpr float CardH = 204.0f;
    constexpr float TextW = 324.0f;

    // The borders are the same as on the board picture; the middle is covered with the plain field.
    drawPicture(window, boardPicture, {0.0f, 0.0f}, Const::WindowWidth);
    sf::RectangleShape field({1064.0f, static_cast<float>(Const::WindowHeight)});
    field.setPosition(68.0f, 0.0f);
    field.setFillColor(Draw::toSf(Const::Field));
    window.draw(field);

    Draw::text(window, {&titleFont.font, 26.0f, 34.0f}, "Правила", {112.0f, 35.0f}, Draw::toSf(Const::TextLight));

    const Draw::TextStyle titleStyle{&titleFont.font, 18.0f, 22.0f};
    const Draw::TextStyle textStyle{&textFont.font, 16.0f, 24.0f};
    for (int i = 0; i < 6; ++i) {
        const Card& card = cards[i];
        const sf::Vector2f corner{i % 2 == 0 ? 112.0f : 612.0f, 96.0f + 220.0f * static_cast<float>(i / 2)};
        const bool white = card.pit.owner == Const::PlayerWhite;
        const sf::Color color = Draw::toSf(white ? Const::TextDark : Const::TextLight);

        Draw::roundedRect(window, {corner, {CardW, CardH}}, 20.0f, Draw::toSf(white ? Const::WhiteSide : Const::BlackSide));
        drawPit(window, card.pit, corner + sf::Vector2f(12.0f, 20.0f));

        const float lines = static_cast<float>(Draw::wrap(textStyle, card.text, TextW).size());
        const float height = titleStyle.lineHeight + 6.0f + lines * textStyle.lineHeight;
        const sf::Vector2f textCorner = corner + sf::Vector2f(132.0f, (CardH - height) / 2.0f);
        Draw::text(window, titleStyle, card.title, textCorner, color);
        Draw::paragraph(window, textStyle, card.text, textCorner + sf::Vector2f(0.0f, 28.0f), TextW, color);
    }
}

void Renderer::drawResult(sf::RenderWindow& window, const Game& game) const {
    sf::RectangleShape shade({static_cast<float>(Const::WindowWidth), static_cast<float>(Const::WindowHeight)});
    shade.setFillColor(Draw::toSf(Const::Overlay));
    window.draw(shade);

    constexpr float CenterX = Const::WindowWidth / 2.0f;
    const sf::Color dark = Draw::toSf(Const::TextDark);
    drawPicture(window, panelPicture, {320.0f, 210.0f}, 560.0f);
    drawEmblem(window, {552.0f, 254.0f}, 96.0f, Const::TextDark);

    const int first = game.isDraw() ? Const::PlayerWhite : game.winnerId();
    const std::string title = game.isDraw() ? "Ничья" : "Победили " + sideName(first);
    const std::string score = std::to_string(game.player(first).kazan()) + " : "
        + std::to_string(game.player(Board::opponentOf(first)).kazan());
    Draw::text(window, {&titleFont.font, 26.0f, 34.0f}, title, {CenterX, 366.0f}, dark, Draw::Align::Center);
    Draw::text(window, {&titleFont.font, 44.0f, 50.0f}, score, {CenterX, 416.0f}, dark, Draw::Align::Center);
}

Renderer::PitView Renderer::pitView(const Game& game, int globalIndex, bool hovered) const {
    const Pit& pit = game.board().pit(globalIndex);
    const MovePreview& preview = game.currentPreview();
    const bool selected = game.hasSelectedPit() && game.selectedPitIndex() == globalIndex;
    const bool available = !game.isGameOver() && game.board().canMove(game.currentPlayerId(), globalIndex);

    PitView view;
    view.owner = pit.owner();
    view.stones = pit.stones();
    view.number = Board::pitNumberOf(globalIndex);
    if (preview.valid && !selected) {
        view.added = preview.stones[globalIndex] - pit.stones();
    }

    if (pit.isTuz()) {
        view.state = pit.tuzOwner() == Const::PlayerWhite ? PitState::WhiteTuz : PitState::BlackTuz;
    } else if (selected) {
        view.state = PitState::Selected;
    } else if (preview.valid && preview.endIndex == globalIndex) {
        view.state = PitState::Target;
    } else if (available) {
        view.state = hovered ? PitState::Hovered : PitState::Available;
    }
    return view;
}

void Renderer::drawPit(sf::RenderWindow& window, const PitView& pit, sf::Vector2f position) {
    const bool white = pit.owner == Const::PlayerWhite;
    const bool tuz = pit.state == PitState::WhiteTuz || pit.state == PitState::BlackTuz;

    const float scale = Const::PitW * 7.0f / static_cast<float>(pitPictures.getSize().x);
    const int cellW = static_cast<int>(pitPictures.getSize().x) / 7;
    const int cellH = static_cast<int>(pitPictures.getSize().y) / 2;
    sf::Sprite sprite(pitPictures, {static_cast<int>(pit.state) * cellW, white ? 0 : cellH, cellW, cellH});
    sprite.setScale(scale, scale);
    sprite.setPosition(position);
    window.draw(sprite);

    if (!tuz) {
        const int total = pit.stones + pit.added;
        const Pile& places = pile(total);
        const sf::Vector2f center = position + sf::Vector2f(PitCenterX, PileCenterY);
        for (int i = 0; i < total; ++i) {
            const sf::Vector2f& place = places.centers[static_cast<std::size_t>(i)];
            // The pile is computed for a pit with the wide end down; the top row is turned over.
            drawStone(window, center + sf::Vector2f(place.x, white ? place.y : -place.y),
                places.stoneSize, white ? i >= pit.stones : i < pit.added);
        }
    }

    const sf::Color color = Draw::toSf(white ? Const::TextDark : Const::TextLight);
    const Draw::TextStyle small{&smallFont.font, 14.0f, 18.0f};
    const float x = position.x + PitCenterX;
    const float countY = position.y + (white ? 142.0f : 0.0f);
    const float numberY = position.y + (white ? -4.0f : 150.0f);

    if (tuz) {
        Draw::text(window, small, "Туз", {x, countY}, color, Draw::Align::Center);
    } else {
        std::string count = std::to_string(pit.stones);
        if (pit.added > 0) {
            count += "+" + std::to_string(pit.added);
        }
        Draw::text(window, {&titleFont.font, 18.0f, 22.0f}, count, {x, countY}, color, Draw::Align::Center);
    }
    Draw::text(window, small, std::to_string(pit.number), {x, numberY}, color, Draw::Align::Center);
}

void Renderer::drawKazan(sf::RenderWindow& window, const Player& player) const {
    const bool white = player.id() == Const::PlayerWhite;
    const float textX = (white ? Const::WhiteKazanTextX : Const::BlackKazanTextX) + Const::KazanTextW / 2.0f;
    const sf::Color dark = Draw::toSf(Const::TextDark);
    const Draw::TextStyle small{&smallFont.font, 14.0f, 18.0f};
    const int kazan = player.kazan();

    Draw::text(window, small, player.name(), {textX, Const::KazanY + 28.0f}, dark, Draw::Align::Center);
    Draw::text(window, {&numberFont.font, kazan < 100 ? 46.0f : 36.0f, 50.0f}, std::to_string(kazan),
        {textX, Const::KazanY + 45.0f}, dark, Draw::Align::Center);
    Draw::text(window, small, kazan >= Const::WinScore ? "победа" : "до победы " + std::to_string(Const::WinScore - kazan),
        {textX, Const::KazanY + 100.0f}, dark, Draw::Align::Center);

    // Columns of six from the outer edge. More rows and smaller stones only when they do not fit.
    float scale = 1.0f;
    int rows = 6;
    for (;; ++rows) {
        scale = Const::KazanStonesH / (17.6f * static_cast<float>(rows - 1) + 16.0f);
        const int columns = static_cast<int>((Const::KazanStonesW - 15.0f * scale) / (17.0f * scale)) + 1;
        if (rows * columns >= kazan) {
            break;
        }
    }
    const float left = white ? Const::WhiteKazanStonesX : Const::BlackKazanStonesX;
    for (int i = 0; i < kazan; ++i) {
        const float dx = (7.5f + 17.0f * static_cast<float>(i / rows)) * scale;
        const float dy = (7.5f + 17.6f * static_cast<float>(i % rows)) * scale;
        drawStone(window, {white ? left + Const::KazanStonesW - dx : left + dx, Const::KazanStonesY + dy}, 15.0f * scale, false);
    }
}

void Renderer::drawHint(sf::RenderWindow& window, const Game& game) const {
    const auto [title, text] = game.isGameOver() ? resultText(game)
        : game.hasSelectedPit() ? previewText(game)
        : turnText(game);
    const sf::Color light = Draw::toSf(Const::TextLight);
    Draw::text(window, {&strongFont.font, 20.0f, 26.0f}, title, {Const::HintX, Const::FooterY}, light);
    Draw::paragraph(window, {&textFont.font, 16.0f, 24.0f}, text, {Const::HintX, Const::FooterY + 30.0f}, 540.0f, light);
}

void Renderer::drawLog(sf::RenderWindow& window, const Game& game) const {
    constexpr int VisibleMoves = 3;
    const sf::Color light = Draw::toSf(Const::TextLight);
    const Draw::TextStyle strong{&strongFont.font, 16.0f, 24.0f};
    const Draw::TextStyle regular{&textFont.font, 16.0f, 24.0f};
    const auto row = [&](int index, const std::string& player, const std::string& pit, const std::string& result) {
        const float y = Const::FooterY + 22.0f + 28.0f * static_cast<float>(index);
        Draw::text(window, strong, player, {Const::LogX, y}, light);
        Draw::text(window, regular, pit, {Const::LogX + 64.0f, y}, light);
        Draw::text(window, regular, result, {Const::LogX + 156.0f, y}, light);
    };

    Draw::text(window, {&smallFont.font, 14.0f, 18.0f}, "Последние ходы", {Const::LogX, Const::FooterY}, light);
    const std::vector<MoveResult>& log = game.log();
    if (log.empty()) {
        row(0, sideName(game.currentPlayerId()), "", "начинает партию");
    }
    // The newest move is the first one.
    const int count = std::min(VisibleMoves, static_cast<int>(log.size()));
    for (int i = 0; i < count; ++i) {
        const MoveResult& move = log[log.size() - 1 - static_cast<std::size_t>(i)];
        row(i, sideName(move.playerId), "лунка " + pitText(move.pitIndex), moveText(move));
    }
}

void Renderer::drawStone(sf::RenderWindow& window, sf::Vector2f center, float size, bool added) const {
    const int cell = static_cast<int>(stonePictures.getSize().y);
    const float side = size * Const::StoneCell / Const::StoneSize;
    sf::Sprite sprite(stonePictures, {added ? cell : 0, 0, cell, cell});
    sprite.setScale(side / static_cast<float>(cell), side / static_cast<float>(cell));
    sprite.setPosition(center.x - side / 2.0f, center.y - side / 2.0f);
    window.draw(sprite);
}

void Renderer::drawEmblem(sf::RenderWindow& window, sf::Vector2f position, float size, Const::Color color) const {
    const float scale = size / static_cast<float>(emblemPicture.getSize().x);
    sf::Sprite sprite(emblemPicture);
    sprite.setColor(Draw::toSf(color)); // The picture is white, so it takes any color.
    sprite.setScale(scale, scale);
    sprite.setPosition(position);
    window.draw(sprite);
}

void Renderer::drawPicture(sf::RenderWindow& window, const sf::Texture& texture, sf::Vector2f position, float width) const {
    const float scale = width / static_cast<float>(texture.getSize().x);
    sf::Sprite sprite(texture);
    sprite.setScale(scale, scale);
    sprite.setPosition(position);
    window.draw(sprite);
}

const Renderer::Pile& Renderer::pile(int count) {
    const auto found = piles.find(count);
    if (found != piles.end()) {
        return found->second;
    }

    Pile result;
    if (count <= 9) {
        static const std::vector<int> rowsOf[] = {
            {}, {1}, {2}, {1, 2}, {2, 2}, {2, 1, 2}, {3, 3}, {2, 3, 2}, {3, 2, 3}, {3, 3, 3}
        };
        constexpr float Step = 20.0f;
        const std::vector<int>& rows = rowsOf[count];
        for (std::size_t row = 0; row < rows.size(); ++row) {
            for (int i = 0; i < rows[row]; ++i) {
                result.centers.emplace_back(
                    (static_cast<float>(i) - static_cast<float>(rows[row] - 1) / 2.0f) * Step,
                    (static_cast<float>(row) - static_cast<float>(rows.size() - 1) / 2.0f) * Step);
            }
        }
        return piles.emplace(count, std::move(result)).first->second;
    }

    // Large piles: the biggest stones that fit into the egg shape in a honeycomb order.
    for (float size = 18.0f; ; size -= 0.5f) {
        const float stepX = size * 1.08f;
        const float stepY = size * 0.94f;
        const float a = 40.0f - size / 2.0f;
        const float b = 52.0f - size / 2.0f;

        for (const sf::Vector2f shift : {sf::Vector2f(0.0f, 0.0f), sf::Vector2f(0.5f, 0.0f),
                 sf::Vector2f(0.0f, 0.5f), sf::Vector2f(0.5f, 0.5f)}) {
            std::vector<sf::Vector2f> places;
            for (int row = -24; row <= 24; ++row) {
                for (int column = -24; column <= 24; ++column) {
                    const float odd = row % 2 == 0 ? 0.0f : 0.5f;
                    const sf::Vector2f place((static_cast<float>(column) + odd + shift.x) * stepX,
                        (static_cast<float>(row) + shift.y) * stepY);
                    // The pile is 4 units lower than the middle of the pit, towards its wide end.
                    const float t = (place.y + 4.0f) / b;
                    if (std::abs(t) < 1.0f && std::abs(place.x) <= a * std::sqrt(1.0f - t * t) * (1.0f + 0.2f * t) * 0.98f) {
                        places.push_back(place);
                    }
                }
            }
            if (static_cast<int>(places.size()) < count) {
                continue;
            }

            std::stable_sort(places.begin(), places.end(), [](sf::Vector2f one, sf::Vector2f two) {
                return one.x * one.x + one.y * one.y < two.x * two.x + two.y * two.y;
            });
            places.resize(static_cast<std::size_t>(count));
            std::stable_sort(places.begin(), places.end(), [](sf::Vector2f one, sf::Vector2f two) {
                return one.y != two.y ? one.y < two.y : one.x < two.x;
            });
            result.stoneSize = size;
            result.centers = std::move(places);
            return piles.emplace(count, std::move(result)).first->second;
        }
    }
}

sf::Vector2f Renderer::pitPosition(int globalIndex) {
    const int local = Board::localIndexOf(globalIndex);
    const bool white = globalIndex < Const::BlackStart;
    const int column = white ? local : Const::PitsPerPlayer - 1 - local;
    return {Const::PitStartX + Const::PitGapX * static_cast<float>(column), white ? Const::WhitePitY : Const::BlackPitY};
}
