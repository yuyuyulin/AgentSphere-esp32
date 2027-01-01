#pragma once

#include <stdint.h>

namespace planet {

enum class Page { Home, Name, Care, Play, Catch, Memory, Garden, Shop, Reward, Book, Night, Evolve };
enum class Action {
    None,
    Pet,
    Name0,
    Name1,
    Name2,
    Back,
    Care,
    Feed,
    Apple,
    Bath,
    Nap,
    Play,
    Catch,
    Memory,
    Pick,
    Left,
    Middle,
    Right,
    Garden,
    Explore,
    Shop,
    BuyApple,
    Hat,
    Bow,
    Reward,
    Claim,
    Book,
    Night,
    Tomorrow,
    Evolve,
    Confirm
};
enum class Pose { Idle, Happy, Bite, Bath, Sleep, Jump, Shine };
enum Category { Care, Bond, Train };

// Fixed-width local mock save, shared by the device and the interactive preview.
// No timestamps from an untrusted wall clock. A game day ends by explicit choice.
struct Save {
    uint32_t version = 1;
    uint32_t name = 0, day = 1, coins = 25, apples = 1;
    uint32_t food = 42, energy = 80, mood = 68, friends = 0;
    uint32_t stars = 0, today[3] = {}, trained = 0;
    uint32_t agility = 1, wisdom = 1, fruit = 0, flights = 0;
    uint32_t clean = 0, nap = 0, pet = 0, visited = 0, claimed = 0;
    uint32_t items = 0, worn = 0, plant = 0, form = 0;
    bool Valid() const;
    uint32_t Total() const { return today[0] + today[1] + today[2]; }
    int Level() const { return stars >= 16 ? 5 : stars >= 3 ? 2 + stars / 6 : 1; }
    int Future() const { return fruit + wisdom >= flights + agility ? 1 : 2; }
    const char* Name() const;
};

class Game {
public:
    Save save;
    Page page = Page::Home;
    Pose pose = Pose::Idle;
    const char* message = nullptr;
    uint32_t elapsed = 0, effect = 0, sequence[4] = {}, score = 0, taps = 0;
    bool ate_apple = false;
    bool dirty = false, gained = false, storage_error = false;
    bool Tick(uint32_t ms);
    void Act(Action action);
    void Home();
    const char* Greeting() const;
    int CatchX() const;
    int CatchY() const;
    static constexpr uint32_t ShowTime = 3200, RoundTime = 15000;

private:
    void Say(const char* text, Pose show = Pose::Happy);
    void Award(Category group);
    void Finish(bool won);
    void Dress(uint32_t item, uint32_t price);
    void NextDay();
};
}  // namespace planet
