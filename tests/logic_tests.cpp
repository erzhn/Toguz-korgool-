// Tests of the game rules. No SFML and no test framework: exit code 0 means success.
#include "Game.h"

#include <cstdio>
#include <initializer_list>
#include <random>
#include <utility>

namespace {
constexpr int White = Const::PlayerWhite;
constexpr int Black = Const::PlayerBlack;

int failures = 0;

#define CHECK(condition) \
    do { \
        if (!(condition)) { \
            std::printf("  FAILED %s:%d: %s\n", __FILE__, __LINE__, #condition); \
            ++failures; \
        } \
    } while (false)

// Pit numbers in tests are the ones players see: 1..9 on each side.
int white(int number) { return Board::globalIndexOf(White, number - 1); }
int black(int number) { return Board::globalIndexOf(Black, number - 1); }

struct Position {
    Board board;
    std::array<Player, 2> players{Player(White, "Белые"), Player(Black, "Черные")};

    explicit Position(std::initializer_list<std::pair<int, int>> stones) {
        for (int i = 0; i < Const::PitCount; ++i) {
            board.pit(i).setStones(0);
        }
        for (const auto& [pit, count] : stones) {
            board.pit(pit).setStones(count);
        }
    }

    void tuz(int owner, int pit) {
        board.pit(pit).makeTuz(owner);
        players[owner].setTuzPitIndex(Board::localIndexOf(pit));
    }

    MoveResult move(int player, int pit) { return board.makeMove(player, pit, players); }
    int stones(int pit) const { return board.pit(pit).stones(); }
    int kazan(int player) const { return players[player].kazan(); }
};

int totalStones(const Board& board, int whiteKazan, int blackKazan) {
    int total = whiteKazan + blackKazan;
    for (const Pit& pit : board.pits()) {
        total += pit.stones();
    }
    return total;
}

// A move in the game is two clicks: select, then confirm.
bool play(Game& game, int pit) {
    return game.handleMove(pit) && game.handleMove(pit);
}

void startPosition() {
    Game game;
    for (const Pit& pit : game.board().pits()) {
        CHECK(pit.stones() == 9);
        CHECK(!pit.isTuz());
    }
    CHECK(totalStones(game.board(), 0, 0) == Const::TotalStones);
    CHECK(game.currentPlayerId() == White);
    CHECK(!game.isGameOver());
}

void forbiddenMoves() {
    Position p({{white(1), 5}, {black(1), 5}});
    p.tuz(Black, white(3));
    p.board.pit(white(3)).setStones(1);
    CHECK(!p.move(White, black(1)).accepted);
    CHECK(!p.move(White, white(2)).accepted);
    CHECK(!p.move(White, white(3)).accepted);
    CHECK(!p.move(White, -1).accepted);
    CHECK(!p.move(White, Const::PitCount).accepted);
    CHECK(p.stones(white(1)) == 5);
}

void sowing() {
    Position p({{white(1), 3}});
    const MoveResult result = p.move(White, white(1));
    CHECK(result.type == MoveType::Quiet);
    CHECK(result.lastBoardPitIndex == white(3));
    CHECK(p.stones(white(1)) == 1);
    CHECK(p.stones(white(2)) == 1);
    CHECK(p.stones(white(3)) == 1);
}

void singleStoneMovesOn() {
    Position p({{white(1), 1}});
    p.move(White, white(1));
    CHECK(p.stones(white(1)) == 0);
    CHECK(p.stones(white(2)) == 1);
}

void fullCircle() {
    Position p({{white(1), 19}});
    p.move(White, white(1));
    CHECK(p.stones(white(1)) == 2);
    CHECK(p.stones(black(9)) == 1);
}

void capture() {
    Position even({{white(9), 2}, {black(1), 5}});
    CHECK(even.move(White, white(9)).type == MoveType::Capture);
    CHECK(even.kazan(White) == 6);
    CHECK(even.stones(black(1)) == 0);

    Position odd({{white(9), 2}, {black(1), 4}});
    CHECK(odd.move(White, white(9)).type == MoveType::Quiet);
    CHECK(odd.stones(black(1)) == 5);

    Position ownSide({{white(1), 2}, {white(2), 5}});
    CHECK(ownSide.move(White, white(1)).type == MoveType::Quiet);
    CHECK(ownSide.kazan(White) == 0);
}

void tuz() {
    Position p({{white(9), 2}, {black(1), 2}});
    const MoveResult result = p.move(White, white(9));
    CHECK(result.type == MoveType::Tuz);
    CHECK(result.tuzLocalIndex == 0);
    CHECK(p.board.pit(black(1)).tuzOwner() == White);
    CHECK(p.stones(black(1)) == 0);
    CHECK(p.kazan(White) == 3);
}

void tuzRestrictions() {
    Position second({{white(9), 2}, {black(1), 2}});
    second.tuz(White, black(5));
    CHECK(second.move(White, white(9)).type == MoveType::Quiet);
    CHECK(second.stones(black(1)) == 3);

    Position ninth({{white(9), 10}, {black(9), 2}});
    CHECK(ninth.move(White, white(9)).type == MoveType::Quiet);
    CHECK(ninth.stones(black(9)) == 3);

    Position symmetrical({{white(9), 2}, {black(1), 2}});
    symmetrical.tuz(Black, white(1));
    CHECK(symmetrical.move(White, white(9)).type == MoveType::Quiet);
}

void stonePassesThroughTuz() {
    Position p({{white(9), 4}, {black(3), 3}});
    p.tuz(White, black(2));
    CHECK(p.move(White, white(9)).type == MoveType::Capture);
    CHECK(p.kazan(White) == 1 + 4);
    CHECK(p.stones(black(2)) == 0);
}

// The last stone goes to a kazan, so the pit before the tuz must not be scored.
void lastStoneInTuz() {
    Position noCapture({{white(9), 4}, {black(2), 1}});
    noCapture.tuz(White, black(3));
    const MovePreview preview = noCapture.board.previewMove(White, white(9), noCapture.players);
    const MoveResult result = noCapture.move(White, white(9));
    CHECK(preview.valid && !preview.lastStoneLandsOnBoard && !preview.willCapture);
    CHECK(result.type == MoveType::Quiet);
    CHECK(result.lastBoardPitIndex == -1);
    CHECK(noCapture.stones(black(2)) == 2);
    CHECK(noCapture.kazan(White) == 1);

    Position otherSide({{black(1), 11}, {white(1), 1}});
    otherSide.tuz(Black, white(2));
    CHECK(otherSide.move(Black, black(1)).type == MoveType::Quiet);
    CHECK(otherSide.stones(white(1)) == 2);
    CHECK(otherSide.kazan(Black) == 1);

    Position single({{white(9), 1}});
    single.tuz(White, black(1));
    CHECK(single.move(White, white(9)).lastBoardPitIndex == -1);
    CHECK(single.kazan(White) == 1);
}

void winAt82() {
    Position p({{white(9), 2}, {white(1), 5}, {black(1), 5}, {black(5), 8}});
    p.players[White].addToKazan(76);
    Game game(p.board, p.players, White);
    CHECK(play(game, white(9)));
    CHECK(game.player(White).kazan() == 82);
    CHECK(game.isGameOver() && game.winnerId() == White && !game.isDraw());
    CHECK(!game.handleMove(black(5)));
}

void drawAt81() {
    Position p({{white(9), 1}, {black(1), 1}});
    p.players[White].addToKazan(79);
    p.players[Black].addToKazan(81);
    Game game(p.board, p.players, White);
    CHECK(play(game, white(9)));
    CHECK(game.isGameOver() && game.isDraw());
    CHECK(game.winnerId() == Const::NoPlayer);
}

void noMoves() {
    Position p({{white(1), 3}, {white(5), 4}});
    p.players[White].addToKazan(75);
    p.players[Black].addToKazan(80);
    Game game(p.board, p.players, White);
    CHECK(play(game, white(1)));
    CHECK(game.isGameOver());
    CHECK(game.player(White).kazan() == 82);
    CHECK(game.winnerId() == White);
    CHECK(game.log().back().type == MoveType::Quiet && game.log().back().collectedStones == 7);
    CHECK(game.log().back().gameFinished && game.log().back().winnerId == White);
    CHECK(totalStones(game.board(), game.player(White).kazan(), game.player(Black).kazan()) == Const::TotalStones);
}

void selectionAndLog() {
    Game game;
    const std::size_t lines = game.log().size();
    CHECK(game.handleMove(white(1)));
    CHECK(game.hasSelectedPit() && game.selectedPitIndex() == white(1));
    CHECK(game.board().pit(white(1)).stones() == 9);
    CHECK(game.log().size() == lines); // A preview is not a move.
    CHECK(!game.handleMove(black(1)));
    game.clearSelection();
    CHECK(!game.hasSelectedPit() && !game.currentPreview().valid);
    CHECK(play(game, white(1)));
    CHECK(game.log().size() == lines + 1);
    CHECK(game.log().back().playerId == White && game.log().back().pitIndex == white(1));
    CHECK(game.currentPlayerId() == Black);
}

void undo() {
    Game game;
    CHECK(!game.canUndo() && !game.undo());
    CHECK(play(game, white(1)));
    CHECK(play(game, black(3)));
    CHECK(game.undo());
    CHECK(game.currentPlayerId() == Black);
    CHECK(game.board().pit(black(3)).stones() == 9);
    CHECK(game.board().pit(white(1)).stones() == 1);
    CHECK(game.undo());
    CHECK(game.currentPlayerId() == White);
    for (const Pit& pit : game.board().pits()) {
        CHECK(pit.stones() == 9);
    }
    CHECK(game.player(White).kazan() == 0 && game.player(Black).kazan() == 0);
    CHECK(!game.canUndo());

    CHECK(play(game, white(1)));
    game.newGame();
    CHECK(!game.canUndo());

    Position last({{white(9), 1}, {black(1), 1}});
    last.players[White].addToKazan(80);
    last.players[Black].addToKazan(80);
    Game finished(last.board, last.players, White);
    CHECK(play(finished, white(9)) && finished.isGameOver());
    CHECK(finished.undo() && !finished.isGameOver());
    CHECK(finished.winnerId() == Const::NoPlayer);
}

// Plays random games and checks every move against a separate, stone-by-stone version of the rules.
void randomGames() {
    std::mt19937 random(2026);
    int finished = 0;
    int tuzEndings = 0;

    for (int number = 0; number < 2000; ++number) {
        Game game;
        for (int ply = 0; ply < 2000 && !game.isGameOver(); ++ply) {
            const int mover = game.currentPlayerId();
            std::array<int, 9> options{};
            int count = 0;
            for (int i = 0; i < Const::PitCount; ++i) {
                if (game.board().canMove(mover, i)) {
                    options[count++] = i;
                }
            }
            if (count == 0) {
                CHECK(count > 0);
                return;
            }
            const int start = options[random() % count];

            std::array<int, Const::PitCount> expected{};
            std::array<int, 2> kazans{game.player(White).kazan(), game.player(Black).kazan()};
            for (int i = 0; i < Const::PitCount; ++i) {
                expected[i] = game.board().pit(i).stones();
            }
            const int hand = expected[start];
            const int first = hand == 1 ? start + 1 : start;
            expected[start] = 0;
            int end = -1;
            bool endInTuz = false;
            for (int k = 0; k < hand; ++k) {
                end = (first + k) % Const::PitCount;
                endInTuz = game.board().pit(end).isTuz();
                if (endInTuz) {
                    ++kazans[game.board().pit(end).tuzOwner()];
                } else {
                    ++expected[end];
                }
            }
            const std::array<int, Const::PitCount> sown = expected;
            tuzEndings += endInTuz;
            const bool scoring = !endInTuz && end / 9 != mover;
            const Player& me = game.player(mover);
            const Player& other = game.player(1 - mover);
            const bool newTuz = scoring && expected[end] == 3 && !me.hasTuz() && end % 9 != 8
                && other.tuzPitIndex() != end % 9;
            const bool take = scoring && expected[end] % 2 == 0;
            if (newTuz || take) {
                kazans[mover] += expected[end];
                expected[end] = 0;
            }

            CHECK(game.handleMove(start));
            const MovePreview preview = game.currentPreview();
            CHECK(preview.willCapture == take && preview.willCreateTuz == newTuz);
            CHECK(preview.lastStoneLandsOnBoard == !endInTuz);
            for (int i = 0; i < Const::PitCount; ++i) {
                CHECK(preview.stones[i] == sown[i]);
            }
            CHECK(game.handleMove(start));

            CHECK(totalStones(game.board(), game.player(White).kazan(), game.player(Black).kazan()) == Const::TotalStones);
            if (!game.isGameOver()) {
                for (int i = 0; i < Const::PitCount; ++i) {
                    CHECK(game.board().pit(i).stones() == expected[i]);
                }
                CHECK(game.player(White).kazan() == kazans[White] && game.player(Black).kazan() == kazans[Black]);
                CHECK(newTuz == (game.board().pit(end).isTuz() && !endInTuz));
            }
            if (failures > 20) {
                return;
            }
        }
        finished += game.isGameOver();
    }

    std::printf("  %d of 2000 games finished, %d moves ended in a tuz\n", finished, tuzEndings);
    CHECK(finished == 2000);
    CHECK(tuzEndings > 0);
}
}

int main() {
    const std::pair<const char*, void (*)()> tests[] = {
        {"start position", startPosition},
        {"forbidden moves", forbiddenMoves},
        {"sowing", sowing},
        {"single stone moves on", singleStoneMovesOn},
        {"full circle", fullCircle},
        {"capture", capture},
        {"tuz", tuz},
        {"tuz restrictions", tuzRestrictions},
        {"stone passes through a tuz", stonePassesThroughTuz},
        {"last stone in a tuz", lastStoneInTuz},
        {"win at 82", winAt82},
        {"draw at 81:81", drawAt81},
        {"no moves", noMoves},
        {"selection and log", selectionAndLog},
        {"undo", undo},
        {"random games", randomGames},
    };

    for (const auto& [name, test] : tests) {
        std::printf("%s\n", name);
        test();
    }

    std::printf(failures == 0 ? "All tests passed\n" : "%d checks failed\n", failures);
    return failures == 0 ? 0 : 1;
}
