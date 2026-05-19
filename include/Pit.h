#pragma once

#include "Constants.h"

class Pit {
public:
    Pit() = default;
    Pit(int ownerId, int stones);

    int owner() const;
    int stones() const;
    bool empty() const;

    void setOwner(int ownerId);
    void setStones(int value);
    void addStone();
    int removeAll();

    bool isTuz() const;
    int tuzOwner() const;
    void makeTuz(int ownerId);
    void clearTuz();

private:
    int ownerId = Const::PlayerWhite;
    int stoneCount = Const::InitialStones;
    bool tuz = false;
    int tuzOwnerId = Const::NoPlayer;
};
