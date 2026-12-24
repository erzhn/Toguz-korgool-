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
    // Result of sowing, before capture and tuz rules are applied.
    struct Sowing {
        std::array<int, Const::PitCount> stones{};
        std::array<int, 2> toKazan{};
        int lastPitIndex = -1; // -1: the last stone went into a tuz, so it is not on the board.
    };

    Sowing sow(int startIndex) const;
    MoveType outcomeOf(int playerId, const Sowing& sowing, const std::array<Player, 2>& players) const;
    bool canDeclareTuz(int playerId, int globalIndex, const std::array<Player, 2>& players) const;

    std::array<Pit, Const::PitCount> pitList;
};
