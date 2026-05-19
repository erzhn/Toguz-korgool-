#include "Player.h"

#include <utility>

Player::Player(int idValue, std::string nameValue)
    : playerId(idValue), playerName(std::move(nameValue)) {
}

int Player::id() const {
    return playerId;
}

const std::string& Player::name() const {
    return playerName;
}

int Player::kazan() const {
    return kazanCount;
}

void Player::addToKazan(int stones) {
    if (stones > 0) {
        kazanCount += stones;
    }
}

void Player::resetKazan() {
    kazanCount = 0;
}

bool Player::hasTuz() const {
    return tuzLocalPitIndex != Const::NoTuz;
}

int Player::tuzPitIndex() const {
    return tuzLocalPitIndex;
}

void Player::setTuzPitIndex(int localPitIndex) {
    tuzLocalPitIndex = localPitIndex;
}

void Player::clearTuz() {
    tuzLocalPitIndex = Const::NoTuz;
}
