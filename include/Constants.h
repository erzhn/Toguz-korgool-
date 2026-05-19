#pragma once

#include <cstdint>

namespace Const {
constexpr int PlayerWhite = 0;
constexpr int PlayerBlack = 1;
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

constexpr float BoardX = 72.0f;
constexpr float BoardY = 160.0f;
constexpr float BoardW = 1056.0f;
constexpr float BoardH = 462.0f;

constexpr float PitRadius = 38.0f;
constexpr float PitStartX = 168.0f;
constexpr float PitGapX = 108.0f;
constexpr float BlackPitY = 254.0f;
constexpr float WhitePitY = 532.0f;

constexpr float BlackKazanX = 236.0f;
constexpr float WhiteKazanX = 704.0f;
constexpr float KazanY = 358.0f;
constexpr float KazanW = 260.0f;
constexpr float KazanH = 112.0f;

constexpr float OrnamentTopY = 104.0f;
constexpr float OrnamentBottomY = 642.0f;
constexpr float OrnamentH = 44.0f;

constexpr float LogX = 76.0f;
constexpr float LogY = 700.0f;
constexpr float LogW = 1048.0f;
constexpr float LogH = 66.0f;

constexpr float ButtonW = 158.0f;
constexpr float ButtonH = 42.0f;
constexpr float ButtonX = 1000.0f;
constexpr float NewGameButtonY = 24.0f;
constexpr float ExitButtonY = 76.0f;

struct Color {
    std::uint8_t r;
    std::uint8_t g;
    std::uint8_t b;
    std::uint8_t a = 255;
};

constexpr Color Background{18, 32, 29};
constexpr Color DiamondGrid{31, 54, 49, 78};
constexpr Color OrnamentRed{46, 72, 63};
constexpr Color OrnamentGold{205, 164, 83};
constexpr Color OrnamentCream{241, 220, 170};
constexpr Color BoardBorder{100, 75, 42};
constexpr Color BoardFill{155, 122, 72};
constexpr Color KazanBody{58, 32, 18};
constexpr Color KazanLid{46, 72, 63};
constexpr Color KazanBadge{238, 210, 144};
constexpr Color WhitePitFill{238, 222, 184};
constexpr Color WhitePitRim{151, 108, 53};
constexpr Color BlackPitFill{92, 47, 24};
constexpr Color BlackPitRim{45, 28, 16};
constexpr Color TuzGold{255, 215, 0};
constexpr Color HoverGold{224, 184, 102};
constexpr Color PreviewEnd{76, 220, 196};
constexpr Color ActiveTeal{30, 190, 165};
constexpr Color TuzTerracotta{144, 83, 56};
constexpr Color TuzDarkTeal{25, 98, 91};
constexpr Color StoneTeal{30, 190, 165};
constexpr Color StoneHighlight{210, 255, 244};
constexpr Color TextLight{245, 230, 200};
constexpr Color TextDark{30, 18, 8};
constexpr Color Overlay{0x00, 0x00, 0x00, 170};

constexpr Color Turquoise{30, 190, 165};
constexpr Color Cobalt{46, 72, 63};
constexpr Color Gold{205, 164, 83};
constexpr Color Pearl{245, 230, 200};
}
