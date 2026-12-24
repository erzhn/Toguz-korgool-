#include "Board.h"

#include <stdexcept>

Board::Board() {
    reset();
}

void Board::reset() {
    for (int i = 0; i < Const::PitCount; ++i) {
        const int owner = i < Const::PitsPerPlayer ? Const::PlayerWhite : Const::PlayerBlack;
        pitList[i] = Pit(owner, Const::InitialStones);
        pitList[i].clearTuz();
    }
}

const Pit& Board::pit(int globalIndex) const {
    if (globalIndex < 0 || globalIndex >= Const::PitCount) {
        throw std::out_of_range("Pit index is out of range.");
    }
    return pitList[globalIndex];
}

Pit& Board::pit(int globalIndex) {
    if (globalIndex < 0 || globalIndex >= Const::PitCount) {
        throw std::out_of_range("Pit index is out of range.");
    }
    return pitList[globalIndex];
}

const std::array<Pit, Const::PitCount>& Board::pits() const {
    return pitList;
}

bool Board::isOwnPit(int playerId, int globalIndex) const {
    return globalIndex >= 0
        && globalIndex < Const::PitCount
        && pitList[globalIndex].owner() == playerId;
}

bool Board::isOpponentPit(int playerId, int globalIndex) const {
    return globalIndex >= 0
        && globalIndex < Const::PitCount
        && pitList[globalIndex].owner() == opponentOf(playerId);
}

bool Board::canMove(int playerId, int globalIndex) const {
    if (!isOwnPit(playerId, globalIndex)) {
        return false;
    }
    const Pit& selected = pitList[globalIndex];
    return !selected.empty() && !selected.isTuz();
}

bool Board::hasValidMove(int playerId) const {
    for (int i = 0; i < Const::PitCount; ++i) {
        if (canMove(playerId, i)) {
            return true;
        }
    }
    return false;
}

Board::Sowing Board::sow(int startIndex) const {
    Sowing sowing;
    for (int i = 0; i < Const::PitCount; ++i) {
        sowing.stones[i] = pitList[i].stones();
    }

    int stonesInHand = sowing.stones[startIndex];
    sowing.stones[startIndex] = 0;

    int currentIndex = startIndex;
    if (stonesInHand > 1) {
        // The first stone stays in the selected pit. A single stone goes to the next pit.
        sowing.stones[startIndex] = 1;
        --stonesInHand;
    }

    for (; stonesInHand > 0; --stonesInHand) {
        currentIndex = nextIndex(currentIndex);
        const Pit& target = pitList[currentIndex];

        if (target.isTuz()) {
            ++sowing.toKazan[target.tuzOwner()];
            sowing.lastPitIndex = -1;
        } else {
            ++sowing.stones[currentIndex];
            sowing.lastPitIndex = currentIndex;
        }
    }

    return sowing;
}

MoveType Board::outcomeOf(int playerId, const Sowing& sowing, const std::array<Player, 2>& players) const {
    if (!isOpponentPit(playerId, sowing.lastPitIndex)) {
        return MoveType::Quiet;
    }

    const int lastCount = sowing.stones[sowing.lastPitIndex];
    if (lastCount == 3 && canDeclareTuz(playerId, sowing.lastPitIndex, players)) {
        return MoveType::Tuz;
    }
    return lastCount % 2 == 0 ? MoveType::Capture : MoveType::Quiet;
}

MovePreview Board::previewMove(int playerId, int globalPitIndex, const std::array<Player, 2>& players) const {
    MovePreview preview;
    preview.startPlayerId = playerId;
    preview.startIndex = globalPitIndex;

    if (!canMove(playerId, globalPitIndex)) {
        return preview;
    }

    const Sowing sowing = sow(globalPitIndex);
    preview.valid = true;
    preview.stones = sowing.stones;
    preview.endIndex = sowing.lastPitIndex;
    preview.lastStoneLandsOnBoard = sowing.lastPitIndex != -1;

    if (!preview.lastStoneLandsOnBoard) {
        return preview;
    }

    const MoveType outcome = outcomeOf(playerId, sowing, players);
    preview.endPlayerId = pitList[sowing.lastPitIndex].owner();
    preview.willCreateTuz = outcome == MoveType::Tuz;
    preview.willCapture = outcome == MoveType::Capture;
    if (outcome != MoveType::Quiet) {
        preview.capturedStones = sowing.stones[sowing.lastPitIndex];
    }

    return preview;
}

MoveResult Board::makeMove(int playerId, int globalPitIndex, std::array<Player, 2>& players) {
    MoveResult result;
    result.playerId = playerId;
    result.pitIndex = globalPitIndex;

    if (!canMove(playerId, globalPitIndex)) {
        return result;
    }

    const Sowing sowing = sow(globalPitIndex);
    result.accepted = true;
    result.type = outcomeOf(playerId, sowing, players);
    result.lastBoardPitIndex = sowing.lastPitIndex;

    for (int i = 0; i < Const::PitCount; ++i) {
        pitList[i].setStones(sowing.stones[i]);
    }
    for (int id = 0; id < 2; ++id) {
        players[id].addToKazan(sowing.toKazan[id]);
    }

    if (result.type == MoveType::Quiet) {
        return result;
    }

    Pit& lastPit = pitList[sowing.lastPitIndex];
    result.capturedStones = lastPit.removeAll();
    players[playerId].addToKazan(result.capturedStones);

    if (result.type == MoveType::Tuz) {
        result.tuzLocalIndex = localIndexOf(sowing.lastPitIndex);
        lastPit.makeTuz(playerId);
        players[playerId].setTuzPitIndex(result.tuzLocalIndex);
    }

    return result;
}

int Board::collectSide(int playerId) {
    int collected = 0;
    for (Pit& currentPit : pitList) {
        if (currentPit.owner() == playerId) {
            collected += currentPit.removeAll();
        }
    }
    return collected;
}

int Board::opponentOf(int playerId) {
    return playerId == Const::PlayerWhite ? Const::PlayerBlack : Const::PlayerWhite;
}

int Board::localIndexOf(int globalIndex) {
    return globalIndex < Const::BlackStart ? globalIndex : globalIndex - Const::BlackStart;
}

int Board::pitNumberOf(int globalIndex) {
    return localIndexOf(globalIndex) + 1;
}

int Board::globalIndexOf(int playerId, int localIndex) {
    return (playerId == Const::PlayerWhite ? Const::WhiteStart : Const::BlackStart) + localIndex;
}

int Board::nextIndex(int globalIndex) {
    return (globalIndex + 1) % Const::PitCount;
}

bool Board::canDeclareTuz(int playerId, int globalIndex, const std::array<Player, 2>& players) const {
    const int localIndex = localIndexOf(globalIndex);
    const Player& current = players[playerId];
    const Player& opponent = players[opponentOf(playerId)];

    if (current.hasTuz()) {
        return false;
    }
    if (localIndex == Const::PitsPerPlayer - 1) {
        return false;
    }
    if (opponent.hasTuz() && opponent.tuzPitIndex() == localIndex) {
        return false;
    }
    return !pitList[globalIndex].isTuz();
}
