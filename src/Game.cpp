#include "Game.h"

#include <sstream>

Game::Game()
    : players{Player(Const::PlayerWhite, "Белые"), Player(Const::PlayerBlack, "Черные")} {
    newGame();
}

void Game::newGame() {
    gameBoard.reset();
    for (Player& current : players) {
        current.resetKazan();
        current.clearTuz();
    }

    currentId = Const::PlayerWhite;
    gameOver = false;
    winner = Const::NoPlayer;
    draw = false;
    last = MoveResult{};
    clearSelection();
    moveLog.clear();
    pushLog("Новая игра. Первый ход: Белые.");
}

bool Game::handleMove(int globalPitIndex) {
    if (gameOver || !gameBoard.canMove(currentId, globalPitIndex)) {
        return false;
    }

    if (!hasSelected || selectedPit != globalPitIndex) {
        // First click only selects a pit and shows preview. It does not change the board.
        preview = gameBoard.previewMove(currentId, globalPitIndex, players);
        if (!preview.valid) {
            return false;
        }

        hasSelected = true;
        selectedPit = globalPitIndex;
        pushLog(preview.message);
        return true;
    }

    // Second click on the same selected pit performs the real move.
    const int mover = currentId;
    MoveResult result = gameBoard.makeMove(mover, globalPitIndex, players);
    if (!result.accepted) {
        return false;
    }

    clearSelection();

    std::ostringstream message;
    message << playerName(mover) << ": ход из лунки " << Board::pitNumberOf(globalPitIndex) << ". ";

    if (result.type == MoveType::Capture) {
        message << "Захват: +" << result.capturedStones << " в казан. ";
    } else if (result.type == MoveType::Tuz) {
        message << "Объявлен туз в лунке " << result.tuzLocalIndex + 1
                << ", +" << result.capturedStones << " в казан. ";
    } else {
        message << "Раздача без захвата. ";
    }

    finishIfNeeded(result);

    if (!gameOver) {
        switchTurn();
        finishByNoMoves(result);
    }

    if (gameOver) {
        result.gameFinished = true;
        result.winnerId = winner;
        result.draw = draw;

        if (draw) {
            result.type = MoveType::Draw;
            message << "Игра окончена: ничья.";
        } else {
            result.type = MoveType::GameOver;
            message << "Игра окончена. Победитель: " << playerName(winner) << ".";
        }
    } else {
        message << "Следующий ход: " << playerName(currentId) << ".";
    }

    result.message = message.str();
    last = result;
    pushLog(last.message);
    return true;
}

void Game::clearSelection() {
    hasSelected = false;
    selectedPit = -1;
    preview = MovePreview{};
}

const Board& Game::board() const {
    return gameBoard;
}

const Player& Game::player(int playerId) const {
    return players[playerId];
}

const Player& Game::currentPlayer() const {
    return players[currentId];
}

int Game::currentPlayerId() const {
    return currentId;
}

int Game::winnerId() const {
    return winner;
}

bool Game::isGameOver() const {
    return gameOver;
}

bool Game::isDraw() const {
    return draw;
}

const MoveResult& Game::lastMove() const {
    return last;
}

bool Game::hasSelectedPit() const {
    return hasSelected;
}

int Game::selectedPitIndex() const {
    return selectedPit;
}

const MovePreview& Game::currentPreview() const {
    return preview;
}

const std::vector<std::string>& Game::log() const {
    return moveLog;
}

void Game::switchTurn() {
    currentId = Board::opponentOf(currentId);
}

void Game::finishIfNeeded(MoveResult& result) {
    if (players[Const::PlayerWhite].kazan() == Const::DrawScore
        && players[Const::PlayerBlack].kazan() == Const::DrawScore) {
        gameOver = true;
        draw = true;
        winner = Const::NoPlayer;
    } else if (players[Const::PlayerWhite].kazan() >= Const::WinScore) {
        gameOver = true;
        winner = Const::PlayerWhite;
    } else if (players[Const::PlayerBlack].kazan() >= Const::WinScore) {
        gameOver = true;
        winner = Const::PlayerBlack;
    }

    result.gameFinished = gameOver;
}

void Game::finishByNoMoves(MoveResult& result) {
    if (gameBoard.hasValidMove(currentId)) {
        return;
    }

    const int collectingPlayer = Board::opponentOf(currentId);
    const int collected = gameBoard.collectSide(collectingPlayer);
    players[collectingPlayer].addToKazan(collected);
    result.capturedStones += collected;

    if (players[Const::PlayerWhite].kazan() == players[Const::PlayerBlack].kazan()) {
        draw = true;
        winner = Const::NoPlayer;
    } else {
        winner = players[Const::PlayerWhite].kazan() > players[Const::PlayerBlack].kazan()
            ? Const::PlayerWhite
            : Const::PlayerBlack;
    }

    gameOver = true;
    result.gameFinished = true;
}

void Game::pushLog(const std::string& message) {
    moveLog.push_back(message);
    if (moveLog.size() > 6) {
        moveLog.erase(moveLog.begin());
    }
}

std::string Game::playerName(int playerId) const {
    if (playerId == Const::PlayerWhite || playerId == Const::PlayerBlack) {
        return players[playerId].name();
    }
    return "Нет игрока";
}
