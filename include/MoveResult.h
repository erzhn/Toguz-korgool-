#pragma once

#include "Constants.h"

#include <array>

enum class MoveType {
    None,
    Quiet,
    Capture,
    Tuz
};

struct MoveResult {
    bool accepted = false;
    MoveType type = MoveType::None;
    int playerId = Const::NoPlayer;
    int pitIndex = -1;
    int lastBoardPitIndex = -1;
    int capturedStones = 0;
    int collectedStones = 0; // Left on the board when the next player had no moves.
    int tuzLocalIndex = Const::NoTuz;
    bool gameFinished = false;
    int winnerId = Const::NoPlayer;
    bool draw = false;
};

struct MovePreview {
    bool valid = false;
    int startPlayerId = Const::NoPlayer;
    int startIndex = -1;
    int endPlayerId = Const::NoPlayer;
    int endIndex = -1;
    bool lastStoneLandsOnBoard = false;
    bool willCapture = false;
    bool willCreateTuz = false;
    int capturedStones = 0;
    std::array<int, Const::PitCount> stones{}; // After sowing, before capture.
};
