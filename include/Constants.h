#pragma once

#include <cstdint>

namespace Const {
constexpr int PlayerWhite = 0; // "Ак", the bottom row.
constexpr int PlayerBlack = 1; // "Кара", the top row.
constexpr int NoPlayer = -1;

constexpr int PitCount = 18;
constexpr int PitsPerPlayer = 9;
constexpr int WhiteStart = 0;
constexpr int BlackStart = 9;
constexpr int InitialStones = 9;
constexpr int TotalStones = 162;
constexpr int WinScore = 82;
constexpr int DrawScore = 81;
constexpr int NoTuz = -1;

constexpr unsigned WindowWidth = 1200;
constexpr unsigned WindowHeight = 780;
constexpr unsigned FrameRateLimit = 60;

// Sizes of the pictures in assets/ui, in window units. The files are larger for sharp scaling.
constexpr float PitW = 100.0f;
constexpr float PitH = 164.0f;
constexpr float StoneCell = 22.0f; // A stone of 20 units with a margin of 1.
constexpr float StoneSize = 20.0f;

constexpr float PitStartX = 105.0f;
constexpr float PitGapX = 111.0f;
constexpr float BlackPitY = 92.0f;
constexpr float WhitePitY = 444.0f;

constexpr float KazanY = 275.0f;
constexpr float KazanStonesY = 299.0f;
constexpr float KazanStonesW = 254.0f;
constexpr float KazanStonesH = 104.0f;
constexpr float BlackKazanTextX = 146.0f;
constexpr float BlackKazanStonesX = 264.0f;
constexpr float WhiteKazanTextX = 944.0f;
constexpr float WhiteKazanStonesX = 682.0f;
constexpr float KazanTextW = 110.0f;

constexpr float HintX = 92.0f;
constexpr float LogX = 664.0f;
constexpr float FooterY = 644.0f;

struct Color {
    std::uint8_t r;
    std::uint8_t g;
    std::uint8_t b;
    std::uint8_t a = 255;
};

// The "Саймалуу-Таш" palette from the design file.
constexpr Color Field{0x36, 0x40, 0x4B};
constexpr Color ButtonFill{0x23, 0x2A, 0x32};
constexpr Color ButtonHover{0x15, 0x1A, 0x1F};
constexpr Color MainButtonFill{0xB4, 0x43, 0x20};
constexpr Color MainButtonHover{0x9A, 0x38, 0x1A};
constexpr Color WhiteSide{0xCF, 0x8A, 0x48};
constexpr Color BlackSide{0x23, 0x2A, 0x32};
constexpr Color TextLight{0xF4, 0xEE, 0xE3};
constexpr Color TextDark{0x1B, 0x12, 0x13};
constexpr Color Overlay{0x1B, 0x12, 0x13, 153};
}
