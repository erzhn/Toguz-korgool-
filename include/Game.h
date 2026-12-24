#pragma once

#include "Board.h"
#include "MoveResult.h"
#include "Player.h"

#include <array>
#include <vector>

class Game {
public:
    Game();
    // Starts from a given position. Used by tests.
    Game(const Board& board, const std::array<Player, 2>& players, int currentPlayerId);

    void newGame();
    bool handleMove(int globalPitIndex);
    void clearSelection();
    bool canUndo() const;
    bool undo();

    const Board& board() const;
    const Player& player(int playerId) const;
    const Player& currentPlayer() const;
    int currentPlayerId() const;
    int winnerId() const;
    bool isGameOver() const;
    bool isDraw() const;
    bool hasSelectedPit() const;
    int selectedPitIndex() const;
    const MovePreview& currentPreview() const;
    const std::vector<MoveResult>& log() const; // The last moves, the newest one is at the end.

private:
    // Everything a move changes. Undo restores the previous copy.
    struct State {
        Board board;
        std::array<Player, 2> players;
        int currentId = Const::PlayerWhite;
        bool gameOver = false;
        int winner = Const::NoPlayer;
        bool draw = false;
        std::vector<MoveResult> log;
    };

    void switchTurn();
    void finishIfNeeded();
    void finishByNoMoves(MoveResult& result);
    void pushLog(const MoveResult& result);

    State state;
    std::vector<State> history;
    bool hasSelected = false;
    int selectedPit = -1;
    MovePreview preview;
};
