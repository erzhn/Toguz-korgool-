#include "Board.h"

#include <sstream>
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

MovePreview Board::previewMove(int playerId, int globalPitIndex, const std::array<Player, 2>& players) const {
    MovePreview preview;
    preview.startPlayerId = playerId;
    preview.startIndex = globalPitIndex;

    if (!canMove(playerId, globalPitIndex)) {
        preview.message = "Предпросмотр недоступен: выберите свою непустую лунку.";
        return preview;
    }

    // Preview is calculated on a copy. The real board changes only after the second click.
    std::array<int, Const::PitCount> simulatedStones{};
    for (int i = 0; i < Const::PitCount; ++i) {
        simulatedStones[i] = pitList[i].stones();
    }

    const int stonesInHand = simulatedStones[globalPitIndex];
    simulatedStones[globalPitIndex] = 0;

    int stonesToDistribute = stonesInHand;
    int currentIndex = globalPitIndex;
    int lastBoardIndex = -1;

    if (stonesInHand > 1) {
        simulatedStones[globalPitIndex] = 1;
        --stonesToDistribute;
        lastBoardIndex = globalPitIndex;
    }

    while (stonesToDistribute > 0) {
        currentIndex = nextIndex(currentIndex);

        if (!pitList[currentIndex].isTuz()) {
            ++simulatedStones[currentIndex];
            lastBoardIndex = currentIndex;
        }

        --stonesToDistribute;
    }

    preview.valid = true;
    preview.lastStoneLandsOnBoard = lastBoardIndex != -1;
    preview.endIndex = lastBoardIndex;
    preview.endPlayerId = lastBoardIndex == -1 ? Const::NoPlayer : pitList[lastBoardIndex].owner();

    std::ostringstream message;
    if (lastBoardIndex == -1) {
        message << "Предпросмотр: последний камень попадет в туз и уйдет в казан. Захвата нет.";
        preview.message = message.str();
        return preview;
    }

    const bool opponentPit = isOpponentPit(playerId, lastBoardIndex);
    const int finalCount = simulatedStones[lastBoardIndex];
    const std::string sideName = preview.endPlayerId == Const::PlayerWhite ? "белых" : "черных";

    preview.willCreateTuz = opponentPit
        && finalCount == 3
        && canDeclareTuz(playerId, lastBoardIndex, players);
    preview.willCapture = !preview.willCreateTuz
        && opponentPit
        && finalCount > 0
        && finalCount % 2 == 0;

    if (preview.willCreateTuz || preview.willCapture) {
        preview.capturedStones = finalCount;
    }

    message << "Предпросмотр: последний камень попадет в лунку "
            << pitNumberOf(lastBoardIndex) << " " << sideName << ". ";

    if (preview.willCreateTuz) {
        message << "Возможен туз.";
    } else if (preview.willCapture) {
        message << "Возможен захват: +" << preview.capturedStones << " в казан.";
    } else {
        message << "Захвата нет.";
    }

    preview.message = message.str();
    return preview;
}

MoveResult Board::makeMove(int playerId, int globalPitIndex, std::array<Player, 2>& players) {
    MoveResult result;
    result.playerId = playerId;
    result.pitIndex = globalPitIndex;

    if (!canMove(playerId, globalPitIndex)) {
        return result;
    }

    result.accepted = true;
    result.type = MoveType::Quiet;

    Pit& selected = pitList[globalPitIndex];
    const int stonesInHand = selected.removeAll();
    int stonesToDistribute = stonesInHand;
    int currentIndex = globalPitIndex;
    int lastBoardIndex = -1;

    if (stonesInHand > 1) {
        selected.addStone();
        --stonesToDistribute;
        lastBoardIndex = globalPitIndex;
    }

    while (stonesToDistribute > 0) {
        currentIndex = nextIndex(currentIndex);
        Pit& target = pitList[currentIndex];

        if (target.isTuz()) {
            depositToKazan(players, target.tuzOwner(), 1);
        } else {
            target.addStone();
            lastBoardIndex = currentIndex;
        }

        --stonesToDistribute;
    }

    result.lastBoardPitIndex = lastBoardIndex;
    if (lastBoardIndex == -1 || !isOpponentPit(playerId, lastBoardIndex)) {
        return result;
    }

    Pit& lastPit = pitList[lastBoardIndex];
    const int lastCount = lastPit.stones();

    if (lastCount == 3 && canDeclareTuz(playerId, lastBoardIndex, players)) {
        const int localIndex = localIndexOf(lastBoardIndex);
        const int captured = lastPit.removeAll();
        lastPit.makeTuz(playerId);
        players[playerId].setTuzPitIndex(localIndex);
        depositToKazan(players, playerId, captured);

        result.type = MoveType::Tuz;
        result.capturedStones = captured;
        result.tuzLocalIndex = localIndex;
        return result;
    }

    if (lastCount > 0 && lastCount % 2 == 0) {
        const int captured = lastPit.removeAll();
        depositToKazan(players, playerId, captured);

        result.type = MoveType::Capture;
        result.capturedStones = captured;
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

void Board::depositToKazan(std::array<Player, 2>& players, int playerId, int stones) const {
    if (playerId == Const::PlayerWhite || playerId == Const::PlayerBlack) {
        players[playerId].addToKazan(stones);
    }
}
