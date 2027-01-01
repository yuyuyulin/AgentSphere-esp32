#include "planet/game.h"

namespace planet {
namespace {
uint32_t Add(uint32_t n, uint32_t amount) { return n + amount > 100 ? 100 : n + amount; }
uint32_t Spend(uint32_t n, uint32_t amount) { return n > amount ? n - amount : 0; }
}  // namespace
bool Save::Valid() const {
    return version == 1 && name <= 3 && day >= 1 && day <= 99999 && coins <= 2000000 && apples <= 999 &&
           food <= 100 && energy <= 100 && mood <= 100 && friends <= 100 && stars <= day * 4 &&
           today[Care] <= 2 && today[Bond] <= 2 && today[Train] <= 2 && Total() <= 4 && Total() <= stars &&
           trained <= 2 && agility <= 100 && wisdom <= 100 && fruit <= day * 8 && flights <= day * 2 &&
           clean <= 1 && nap <= 1 && pet <= 1 && visited <= 1 && claimed <= 1 && items <= 3 && worn <= 2 &&
           (items & worn) == worn && plant <= 3 && form <= 2 && (!form || stars >= 16);
}
const char* Save::Name() const {
    const char* names[] = {"星芽", "团团", "糯米", "泡泡"};
    return names[name];
}
void Game::Home() {
    page = Page::Home;
    message = nullptr;
    gained = false;
    pose = Pose::Idle;
    effect = elapsed = 0;
}
void Game::Say(const char* text, Pose show) {
    message = text;
    pose = show;
    effect = 2300;
}
void Game::Award(Category group) {
    dirty = true;
    if (save.Total() < 4 && save.today[group] < 2) {
        ++save.today[group];
        ++save.stars;
        gained = true;
    }
}
const char* Game::Greeting() const {
    if (storage_error) return "存档失败，请检查空间";
    if (message) return message;
    if (!save.name) return "摸摸我，给我取个名字";
    if (!save.form && save.stars >= 16) return "我发光啦！点我进化";
    if (save.energy < 20) return "想回小窝打个盹";
    if (save.food < 30) return "肚子咕咕叫了";
    if (save.Total() == 4) return "星星满啦，今晚做个好梦";
    if (!save.visited && save.plant) return "去花园看看那颗种子吧";
    if (save.worn == 1) return "戴着小帽子去兜风吧";
    if (!save.clean && save.trained) return "玩得有点脏，想洗个澡";
    if (save.pet) return "一起去接果子吧";
    return "摸摸我的小耳朵吧";
}

void Game::NextDay() {
    if (save.day == 99999) {
        Say("体验天数已满");
        return;
    }
    ++save.day;
    save.food = Spend(save.food, 45);
    save.energy = 100;
    save.today[0] = save.today[1] = save.today[2] = 0;
    save.trained = save.pet = save.clean = save.visited = save.nap = save.claimed = 0;
    dirty = true;
    Home();
    Say(save.plant ? "早呀，花园里有动静！" : "早安！今天去哪里玩？", Pose::Jump);
}
void Game::Dress(uint32_t item, uint32_t price) {
    if (!(save.items & item)) {
        if (save.coins < price) {
            Say("金币不够，可去领模拟奖励");
            return;
        }
        save.coins -= price;
        save.items |= item;
    }
    save.worn = save.worn == item ? 0 : item;
    dirty = true;
    Home();
    Say(save.worn ? "快看！我的新造型" : "先放回衣柜啦", Pose::Jump);
}
void Game::Finish(bool won) {
    const bool fast = page == Page::Catch;
    Home();
    if (!won) {
        Say(fast ? "再来一局就能接住啦" : "顺序不对，再试一次吧");
        return;
    }
    if (save.trained == 2) {
        Say("练习成功！明天再涨能力", Pose::Jump);
        return;
    }
    ++save.trained;
    save.energy = Spend(save.energy, 15);
    save.food = Spend(save.food, 10);
    save.mood = Add(save.mood, 12);
    if (fast) {
        save.agility = Add(save.agility, 2);
        ++save.flights;
    } else {
        save.wisdom = Add(save.wisdom, 2);
    }
    Award(Train);
    Say(fast ? "全接住啦！敏捷提升" : "记住啦！智慧提升", Pose::Jump);
}
int Game::CatchX() const {
    const int lane[] = {-1, 1, 0, 1, -1};
    return 233 + lane[score % 5] * 100;
}
int Game::CatchY() const { return 142 + int((elapsed + score * 350) % 2200) * 172 / 2200; }
bool Game::Tick(uint32_t ms) {
    elapsed += ms;
    if (page == Page::Catch && elapsed >= RoundTime) {
        Finish(false);
        return true;
    }
    if (effect) {
        if (ms >= effect) {
            effect = 0;
            pose = Pose::Idle;
            message = nullptr;
            gained = false;
            return true;
        }
        effect -= ms;
    }
    return false;
}

void Game::Act(Action action) {
    if (action == Action::None) return;
    if (action == Action::Back) {
        Home();
        return;
    }
    if (page == Page::Name) {
        if (action >= Action::Name0 && action <= Action::Name2) {
            save.name = 1 + int(action) - int(Action::Name0);
            dirty = true;
            Home();
            Say("有名字啦！再摸摸我", Pose::Shine);
        }
        return;
    }
    if (page == Page::Home && !save.name) {
        page = Page::Name;
        return;
    }
    if (page == Page::Catch) {
        if (action == Action::Pick && ++score == 5) Finish(true);
        return;
    }
    if (page == Page::Memory) {
        if (elapsed < ShowTime || action < Action::Left || action > Action::Right) return;
        if (sequence[score] != uint32_t(int(action) - int(Action::Left)))
            Finish(false);
        else if (++score == 4)
            Finish(true);
        return;
    }
    gained = false;
    message = nullptr;
    effect = 0;
    pose = Pose::Idle;
    switch (action) {
        case Action::Pet:
            if (save.stars >= 16 && !save.form) {
                page = Page::Evolve;
                break;
            }
            if (!save.pet) {
                save.pet = 1;
                save.friends = Add(save.friends, 6);
                save.mood = Add(save.mood, 10);
                Award(Bond);
            }
            elapsed = 0;
            ++taps;
            if (taps % 3 == 2 && save.plant >= 3)
                Say("还记得一起种的花吗？");
            else if (taps % 3 == 2 && save.trained)
                Say("跟你训练真开心！");
            else if (taps % 3 == 0 && save.friends >= 20)
                Say("我一眼就认出你啦！", Pose::Jump);
            else
                Say(taps % 3 == 1   ? "嘿嘿，耳朵好痒呀！"
                    : taps % 3 == 2 ? "再来一下，就这里！"
                                    : "最喜欢和你一起玩啦");
            break;
        case Action::Care:
            page = Page::Care;
            break;
        case Action::Feed:
        case Action::Apple: {
            const bool apple = action == Action::Apple;
            if (save.food >= 80) {
                Say("我吃饱啦，等会再吃");
                break;
            }
            if (apple && !save.apples) {
                Say("苹果用完了，来份口粮吧");
                break;
            }
            if (apple) {
                --save.apples;
                ++save.fruit;
                save.mood = Add(save.mood, 8);
            }
            save.food = Add(save.food, apple ? 38 : 30);
            save.energy = Add(save.energy, 5);
            Home();
            Award(Care);
            Say(apple ? "咔嚓！好甜的苹果" : "小饭团，香喷喷！", Pose::Bite);
            ate_apple = apple;
            break;
        }
        case Action::Bath:
            if (save.clean) {
                Say("已经洗得香香啦");
                break;
            }
            save.clean = 1;
            save.mood = Add(save.mood, 8);
            Home();
            Award(Care);
            Say("泡泡飞起来啦！", Pose::Bath);
            break;
        case Action::Nap:
            if (save.nap || save.energy == 100) {
                Say("睡醒啦，现在精神好");
                break;
            }
            save.nap = 1;
            save.energy = 100;
            Home();
            Award(Care);
            Say("呼呼，打个小盹", Pose::Sleep);
            break;
        case Action::Play:
            page = Page::Play;
            break;
        case Action::Catch:
        case Action::Memory:
            if (save.energy < 15 && save.trained < 2) {
                Say("先回去休息一下吧");
                break;
            }
            page = action == Action::Catch ? Page::Catch : Page::Memory;
            {
                uint32_t seed = elapsed + save.day * 131 + save.trained;
                for (auto& light : sequence) {
                    seed = seed * 1664525U + 1013904223U;
                    light = (seed >> 16) % 3;
                }
            }
            elapsed = score = 0;
            break;
        case Action::Garden:
            page = Page::Garden;
            break;
        case Action::Explore:
            if (save.visited) {
                Say("明天再来看看吧");
                break;
            }
            save.visited = 1;
            if (save.plant == 3) {
                if (save.apples < 999) {
                    ++save.apples;
                    Say("摘到了一个苹果！");
                } else
                    Say("苹果篮满了，明天再来吧");
            } else {
                ++save.plant;
                Say(save.plant == 1   ? "把星星种进土里啦"
                    : save.plant == 2 ? "真的发芽了！"
                                      : "花开啦！闻闻看");
            }
            save.friends = Add(save.friends, 4);
            Award(Bond);
            break;
        case Action::Shop:
            page = Page::Shop;
            break;
        case Action::BuyApple:
            if (save.coins < 3 || save.apples >= 999) {
                Say("检查金币和背包吧");
                break;
            }
            save.coins -= 3;
            ++save.apples;
            dirty = true;
            Say("苹果已放进食碗");
            break;
        case Action::Bow:
            Dress(2, 15);
            break;
        case Action::Hat:
            Dress(1, 40);
            break;
        case Action::Reward:
            page = Page::Reward;
            break;
        case Action::Claim:
            if (page != Page::Reward) break;
            if (save.claimed) {
                Say("今天已经领过了");
                break;
            }
            save.claimed = 1;
            save.coins += 15;
            dirty = true;
            page = Page::Shop;
            Say("收到模拟奖励 15 金币");
            break;
        case Action::Book:
            page = Page::Book;
            break;
        case Action::Night:
            page = Page::Night;
            break;
        case Action::Tomorrow:
            if (page == Page::Night) NextDay();
            break;
        case Action::Evolve:
            page = Page::Evolve;
            break;
        case Action::Confirm:
            if (page == Page::Evolve && save.stars >= 16 && !save.form) {
                save.form = save.Future();
                dirty = true;
                Home();
                Say(save.form == 1 ? "我长出了嫩叶！" : "我有翅膀啦！", Pose::Shine);
            }
            break;
        default:
            break;
    }
}
}  // namespace planet
