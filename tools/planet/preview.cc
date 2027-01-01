// Small browser host for the same C++ view and input map as the round device.
#include <stddef.h>

#include "ui/round_amoled/planet/view.h"
using namespace planet;
namespace {
alignas(4) uint8_t data[art::Bytes];
uint16_t pixels[View::Size * View::Size];
Game game;
View view(pixels, data);
Save slot;
}  // namespace

extern "C" {
void* memcpy(void* to, const void* from, size_t n) {
    auto* d = static_cast<uint8_t*>(to);
    auto* s = static_cast<const uint8_t*>(from);
    for (size_t i = 0; i < n; i++) d[i] = s[i];
    return to;
}
void* memset(void* to, int v, size_t n) {
    auto* d = static_cast<uint8_t*>(to);
    for (size_t i = 0; i < n; i++) d[i] = v;
    return to;
}
uint8_t* atlas() { return data; }
Save* record() { return &slot; }
int length() { return sizeof(slot); }
int restore() {
    if (!slot.Valid()) return 0;
    game.save = slot;
    return 1;
}
uint16_t* draw(uint32_t dt) {
    game.Tick(dt);
    view.Draw(game);
    return pixels;
}
int tap(int x, int y) {
    game.Act(view.Hit(x, y));
    slot = game.save;
    const bool changed = game.dirty;
    game.dirty = false;
    return changed;
}
}
