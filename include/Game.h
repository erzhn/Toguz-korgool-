#pragma once

#include "Board.h"
#include "MoveResult.h"
#include "Player.h"

#include <array>
#include <string>
#include <vector>

class Game {
public:
    Game();

    void newGame();
    bool handleMove(int globalPitIndex);
    void clearSelection();

    const Board& board() const;
    const Player& player(int playerId) const;
    const Player& currentPlayer() const;
    int currentPlayerId() const;
    int winnerId() const;
    bool isGameOver() const;
    bool isDraw() const;
    const MoveResult& lastMove() const;
    bool hasSelectedPit() const;
    int selectedPitIndex() const;
    const MovePreview& currentPreview() const;
    const std::vector<std::string>& log() const;

private:
    void switchTurn();
    void finishIfNeeded(MoveResult& result);
    void finishByNoMoves(MoveResult& result);
    void pushLog(const std::string& message);
    std::string playerName(int playerId) const;

    Board gameBoard;
    std::array<Player, 2> players;
    int currentId = Const::PlayerWhite;
    bool gameOver = false;
    int winner = Const::NoPlayer;
    bool draw = false;
    MoveResult last;
    bool hasSelected = false;
    int selectedPit = -1;
    MovePreview preview;
    std::vector<std::string> moveLog;
};
