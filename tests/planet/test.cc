#include <cassert>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <vector>

#include "ui/round_amoled/planet/view.h"

using namespace planet;
static Game game;
static std::vector<uint16_t> frame(466 * 466);
static std::vector<uint8_t> atlas(art::Bytes);
static View view(frame.data(), atlas.data());

static void tap(int x, int y, Action expected) {
    view.Draw(game);
    assert(view.Hit(x, y) == expected);
    game.Act(expected);
    assert(game.save.Valid());
}
static void start() {
    game = Game{};
    assert(game.page == Page::Home);
    tap(233, 200, Action::Pet);
    tap(233, 179, Action::Name0);
    assert(std::strcmp(game.save.Name(), "团团") == 0);
}
static void sleep() {
    tap(155, 55, Action::Book);
    tap(233, 345, Action::Night);
    const auto old = game.save;
    tap(233, 314, Action::Tomorrow);
    assert(game.save.day == old.day + 1 && !game.save.Total() && game.save.stars == old.stars);
}
static void fruit() {
    tap(190, 379, Action::Play);
    tap(233, 174, Action::Catch);
    for (int i = 0; i < 5; i++) {
        game.Tick(771);
        tap(game.CatchX(), game.CatchY(), Action::Pick);
    }
    assert(game.page == Page::Home);
}
static void memory() {
    tap(190, 379, Action::Play);
    tap(233, 245, Action::Memory);
    tap(113, 227, Action::None);
    game.Tick(Game::ShowTime);
    for (auto n : game.sequence) tap(113 + n * 120, 227, Action(int(Action::Left) + n));
    assert(game.page == Page::Home);
}
static void growth(bool wings) {
    start();
    for (int d = 0; d < 4; ++d) {
        if (d) sleep();
        tap(233, 200, Action::Pet);
        tap(233, 200, Action::Pet);
        assert(game.save.Total() == 1);
        tap(107, 366, Action::Care);
        tap(233, 159, Action::Feed);
        tap(107, 366, Action::Care);
        tap(160, 284, Action::Bath);
        tap(275, 379, Action::Garden);
        tap(233, 339, Action::Explore);
        tap(233, 339, Action::Explore);
        assert(game.save.plant == uint32_t(d < 3 ? d + 1 : 3));
        tap(233, 401, Action::Back);
        assert(game.save.Total() == 4 && game.save.today[Care] == 2 && game.save.today[Bond] == 2);
        if (wings) fruit();
        assert(game.save.Total() == 4);
    }
    assert(game.save.stars == 16 && !game.save.form && game.save.coins == 25);
    tap(233, 200, Action::Pet);
    tap(233, 316, Action::Confirm);
    assert(game.save.form == uint32_t(wings ? 2 : 1));
}
int main() {
    std::ifstream file("main/ui/round_amoled/planet/planet.atlas", std::ios::binary);
    assert(file.read(reinterpret_cast<char*>(atlas.data()), atlas.size()));
    assert(file.peek() == EOF);
    start();
    tap(355, 366, Action::Shop);
    tap(233, 278, Action::Hat);
    assert(!game.save.items);
    tap(233, 340, Action::Reward);
    tap(233, 321, Action::Claim);
    auto saved = game.save;
    game = Game{};
    game.save = saved;
    tap(355, 366, Action::Shop);
    tap(233, 340, Action::Reward);
    tap(233, 321, Action::Claim);
    assert(game.save.coins == 40);
    tap(233, 401, Action::Back);
    tap(355, 366, Action::Shop);
    tap(233, 278, Action::Hat);
    assert(game.save.coins == 0 && game.save.worn == 1);
    tap(355, 366, Action::Shop);
    tap(233, 278, Action::Hat);
    assert(game.save.worn == 0 && game.save.items == 1);
    saved.version++;
    assert(!saved.Valid());
    saved = game.save;
    saved.name = 4;
    assert(!saved.Valid());
    start();
    tap(107, 366, Action::Care);
    tap(233, 220, Action::Apple);
    tap(107, 366, Action::Care);
    tap(233, 159, Action::Feed);
    assert(game.save.apples == 0 && game.save.food == 80 && game.save.stars == 1);
    tap(233, 401, Action::Back);
    tap(190, 379, Action::Play);
    tap(233, 174, Action::Catch);
    game.Tick(Game::RoundTime);
    assert(game.page == Page::Home && game.save.trained == 0);
    memory();
    fruit();
    fruit();
    assert(game.save.trained == 2 && game.save.agility == 3 && game.save.wisdom == 3);
    growth(false);
    growth(true);
    // Partial redraw must produce the same frame as a full redraw throughout an animation.
    view.Draw(game);
    for (unsigned i = 0; i < 48; i++) {
        game.Tick(100);
        view.Draw(game, true);
        auto partial = frame;
        view.Draw(game);
        assert(partial == frame);
    }
    tap(233, 200, Action::Pet);
    assert(game.page == Page::Home);
    puts(
        "Pocket Planet: touch, rewards, restore, limits, training, garden, both evolutions and redraw "
        "passed");
}
