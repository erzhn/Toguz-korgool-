#include "Pit.h"

Pit::Pit(int ownerId, int stones)
    : ownerId(ownerId), stoneCount(stones) {
}

int Pit::owner() const {
    return ownerId;
}

int Pit::stones() const {
    return stoneCount;
}

bool Pit::empty() const {
    return stoneCount == 0;
}

void Pit::setOwner(int ownerIdValue) {
    ownerId = ownerIdValue;
}

void Pit::setStones(int value) {
    stoneCount = value < 0 ? 0 : value;
}

void Pit::addStone() {
    ++stoneCount;
}

int Pit::removeAll() {
    const int removed = stoneCount;
    stoneCount = 0;
    return removed;
}

bool Pit::isTuz() const {
    return tuz;
}

int Pit::tuzOwner() const {
    return tuzOwnerId;
}

void Pit::makeTuz(int ownerIdValue) {
    tuz = true;
    tuzOwnerId = ownerIdValue;
    stoneCount = 0;
}

void Pit::clearTuz() {
    tuz = false;
    tuzOwnerId = Const::NoPlayer;
}
