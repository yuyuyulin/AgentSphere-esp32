#pragma once
#include "atlas.h"
#include "planet/game.h"

namespace planet {
class View {
public:
    static constexpr int Size = 466;
    // Upper bound is exclusive. Do not repaint translucent controls outside this area.
    static constexpr int Inset = 76, Top = 30, Bottom = 332;
    View(uint16_t* frame, const uint8_t* atlas) : frame_(frame), atlas_(atlas) {}
    void Draw(const Game& game, bool partial = false);
    Action Hit(int x, int y) const;

private:
    uint16_t* frame_;
    const uint8_t* atlas_;
    struct Target {
        int x, y, w, h;
        Action action;
    };
    Target targets_[12];
    int count_ = 0;
    void TargetAt(int x, int y, int w, int h, Action action);
    void Background(art::Sprite image, bool partial);
    void Sprite(art::Sprite image, int x, int y);
    void Box(int x, int y, int w, int h, int radius, uint32_t rgb);
    void Text(const char* text, int x, int y, uint32_t color = 0xfff5ce);
    void Button(int x, int y, int w, const char* text, Action a, bool bright = false);
    void DrawHome(const Game& game, bool partial);
};
}  // namespace planet
