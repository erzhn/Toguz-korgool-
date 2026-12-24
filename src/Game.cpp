#include "Game.h"

Game::Game() {
    newGame();
}

Game::Game(const Board& board, const std::array<Player, 2>& players, int currentPlayerId) {
    state.board = board;
    state.players = players;
    state.currentId = currentPlayerId;
}

void Game::newGame() {
    state = State{};
    state.players = {Player(Const::PlayerWhite, "Ак"), Player(Const::PlayerBlack, "Кара")};
    history.clear();
    clearSelection();
}

bool Game::handleMove(int globalPitIndex) {
    if (state.gameOver || !state.board.canMove(state.currentId, globalPitIndex)) {
        return false;
    }

    if (!hasSelected || selectedPit != globalPitIndex) {
        // First click only selects a pit and shows preview. It does not change the board.
        preview = state.board.previewMove(state.currentId, globalPitIndex, state.players);
        if (!preview.valid) {
            return false;
        }

        hasSelected = true;
        selectedPit = globalPitIndex;
        return true;
    }

    // Second click on the same selected pit performs the real move.
    const int mover = state.currentId;
    history.push_back(state);
    MoveResult result = state.board.makeMove(mover, globalPitIndex, state.players);
    if (!result.accepted) {
        history.pop_back();
        return false;
    }

    clearSelection();

    finishIfNeeded();
    if (!state.gameOver) {
        switchTurn();
        finishByNoMoves(result);
    }

    result.gameFinished = state.gameOver;
    result.winnerId = state.winner;
    result.draw = state.draw;
    pushLog(result);
    return true;
}

void Game::clearSelection() {
    hasSelected = false;
    selectedPit = -1;
    preview = MovePreview{};
}

bool Game::canUndo() const {
    return !history.empty();
}

bool Game::undo() {
    if (history.empty()) {
        return false;
    }
    state = history.back();
    history.pop_back();
    clearSelection();
    return true;
}

const Board& Game::board() const {
    return state.board;
}

const Player& Game::player(int playerId) const {
    return state.players[playerId];
}

const Player& Game::currentPlayer() const {
    return state.players[state.currentId];
}

int Game::currentPlayerId() const {
    return state.currentId;
}

int Game::winnerId() const {
    return state.winner;
}

bool Game::isGameOver() const {
    return state.gameOver;
}

bool Game::isDraw() const {
    return state.draw;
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

const std::vector<MoveResult>& Game::log() const {
    return state.log;
}

void Game::switchTurn() {
    state.currentId = Board::opponentOf(state.currentId);
}

void Game::finishIfNeeded() {
    if (state.players[Const::PlayerWhite].kazan() == Const::DrawScore
        && state.players[Const::PlayerBlack].kazan() == Const::DrawScore) {
        state.gameOver = true;
        state.draw = true;
        state.winner = Const::NoPlayer;
    } else if (state.players[Const::PlayerWhite].kazan() >= Const::WinScore) {
        state.gameOver = true;
        state.winner = Const::PlayerWhite;
    } else if (state.players[Const::PlayerBlack].kazan() >= Const::WinScore) {
        state.gameOver = true;
        state.winner = Const::PlayerBlack;
    }
}

void Game::finishByNoMoves(MoveResult& result) {
    if (state.board.hasValidMove(state.currentId)) {
        return;
    }

    const int collectingPlayer = Board::opponentOf(state.currentId);
    const int collected = state.board.collectSide(collectingPlayer);
    state.players[collectingPlayer].addToKazan(collected);
    result.collectedStones = collected;

    if (state.players[Const::PlayerWhite].kazan() == state.players[Const::PlayerBlack].kazan()) {
        state.draw = true;
        state.winner = Const::NoPlayer;
    } else {
        state.winner = state.players[Const::PlayerWhite].kazan() > state.players[Const::PlayerBlack].kazan()
            ? Const::PlayerWhite
            : Const::PlayerBlack;
    }

    state.gameOver = true;
}

void Game::pushLog(const MoveResult& result) {
    state.log.push_back(result);
    if (state.log.size() > 6) {
        state.log.erase(state.log.begin());
    }
}
