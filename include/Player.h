#pragma once

#include "Constants.h"

#include <string>

class Player {
public:
    Player() = default;
    Player(int id, std::string name);

    int id() const;
    const std::string& name() const;

    int kazan() const;
    void addToKazan(int stones);
    void resetKazan();

    bool hasTuz() const;
    int tuzPitIndex() const;
    void setTuzPitIndex(int localPitIndex);
    void clearTuz();

private:
    int playerId = Const::PlayerWhite;
    std::string playerName = "White";
    int kazanCount = 0;
    int tuzLocalPitIndex = Const::NoTuz;
};
