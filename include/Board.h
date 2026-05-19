#pragma once

#include "Constants.h"
#include "MoveResult.h"
#include "Pit.h"
#include "Player.h"

#include <array>

class Board {
public:
    Board();

    void reset();

    const Pit& pit(int globalIndex) const;
    Pit& pit(int globalIndex);
    const std::array<Pit, Const::PitCount>& pits() const;

    bool isOwnPit(int playerId, int globalIndex) const;
    bool isOpponentPit(int playerId, int globalIndex) const;
    bool canMove(int playerId, int globalIndex) const;
    bool hasValidMove(int playerId) const;

    MovePreview previewMove(int playerId, int globalPitIndex, const std::array<Player, 2>& players) const;
    MoveResult makeMove(int playerId, int globalPitIndex, std::array<Player, 2>& players);
    int collectSide(int playerId);

    static int opponentOf(int playerId);
    static int localIndexOf(int globalIndex);
    static int pitNumberOf(int globalIndex);
    static int globalIndexOf(int playerId, int localIndex);
    static int nextIndex(int globalIndex);

private:
    bool canDeclareTuz(int playerId, int globalIndex, const std::array<Player, 2>& players) const;
    void depositToKazan(std::array<Player, 2>& players, int playerId, int stones) const;

    std::array<Pit, Const::PitCount> pitList;
};
