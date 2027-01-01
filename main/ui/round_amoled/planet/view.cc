#include "view.h"

#include <stddef.h>

namespace planet {
namespace {
using namespace art;
constexpr uint32_t Ink = 0x122546, Gold = 0xffd066, Mint = 0x7aefd4;
uint16_t RGB(uint32_t c) { return ((c >> 8) & 0xf800) | ((c >> 5) & 0x07e0) | ((c >> 3) & 0x1f); }
void Blend(uint16_t& dst, uint16_t src, int a) {
    if (!a) return;
    if (a == 255) {
        dst = src;
        return;
    }
    const int b = 255 - a;
    dst = ((((src & 0xf81f) * a + (dst & 0xf81f) * b) >> 8) & 0xf81f) |
          ((((src & 0x07e0) * a + (dst & 0x07e0) * b) >> 8) & 0x07e0);
}
// The packaged vocabulary is ASCII plus UTF-8 BMP characters.
uint16_t Next(const char*& s) {
    uint16_t v = uint8_t(*s++);
    if (v < 128) return v;
    const bool three = v >= 224;
    v &= three ? 15 : 31;
    v = v * 64 + (uint8_t(*s++) & 63);
    if (three) v = v * 64 + (uint8_t(*s++) & 63);
    return v;
}
int Advance(uint16_t c) { return c < 128 ? 12 : 21; }
struct Line {
    char buf[84] = {};
    int n = 0;
    Line& Add(const char* s) {
        while (*s && n < 80) buf[n++] = *s++;
        return *this;
    }
    Line& Num(uint32_t v) {
        if (v > 9) Num(v / 10);
        if (n < 80) buf[n++] = '0' + v % 10;
        return *this;
    }
};
int Wave(uint32_t t, int span) {
    const int n = t % (span * 4);
    return n < span * 2 ? n - span : span * 3 - n;
}
}  // namespace
void View::Background(art::Sprite image, bool partial) {
    const auto* pixels = reinterpret_cast<const uint16_t*>(atlas_ + image.offset);
    const int x = partial ? Inset : 0, w = Size - 2 * x;
    for (int y = partial ? Top : 0; y < (partial ? Bottom : Size); ++y) {
        const int i = y * Size + x;
        __builtin_memcpy(frame_ + i, pixels + i, w * 2);
    }
}
void View::Sprite(art::Sprite im, int cx, int cy) {
    const auto* pixels = reinterpret_cast<const uint16_t*>(atlas_ + im.offset);
    const auto* a = atlas_ + im.offset + im.w * im.h * 2;
    for (int y = 0; y < im.h; y++) {
        int row = cy - im.h / 2 + y;
        if (row < 0 || row >= Size) continue;
        for (int x = 0; x < im.w; x++) {
            int col = cx - im.w / 2 + x;
            if (col < 0 || col >= Size) continue;
            int i = y * im.w + x;
            Blend(frame_[row * Size + col], pixels[i], a[i]);
        }
    }
}
void View::Box(int cx, int cy, int w, int h, int r, uint32_t rgb) {
    const uint16_t color = RGB(rgb);
    for (int y = 0; y < h; ++y) {
        const int dy = y < r ? r - y : y >= h - r ? y - h + 1 + r : 0;
        int start = 0;
        while (start < r && (r - start) * (r - start) + dy * dy > r * r) ++start;
        for (int x = start; x < w - start; ++x) frame_[(cy - h / 2 + y) * Size + cx - w / 2 + x] = color;
    }
}
void View::Text(const char* s, int x, int y, uint32_t color) {
    int width = 0;
    for (const char* p = s; *p;) width += Advance(Next(p));
    x -= width / 2;
    while (*s) {
        uint16_t ch = Next(s);
        int lo = 0, hi = sizeof(Code) / sizeof(Code[0]);
        while (lo < hi) {
            int m = (lo + hi) / 2;
            if (Code[m] < ch)
                lo = m + 1;
            else
                hi = m;
        }
        if (lo < int(sizeof(Code) / sizeof(Code[0])) && Code[lo] == ch) {
            const uint8_t* a = atlas_ + Alpha + lo * 24 * 26;
            for (int j = 0; j < 26; ++j)
                for (int i = 0; i < 24; ++i) {
                    if (x + i >= 0 && x + i < Size)
                        Blend(frame_[(y - 13 + j) * Size + x + i], RGB(color), a[j * 24 + i]);
                }
        }
        x += Advance(ch);
    }
}
void View::TargetAt(int x, int y, int w, int h, Action a) {
    if (count_ < 12) targets_[count_++] = {x, y, w, h, a};
}
Action View::Hit(int x, int y) const {
    if (x < 0 || y < 0 || x >= Size || y >= Size || (x - 233) * (x - 233) + (y - 233) * (y - 233) > 233 * 233)
        return Action::None;
    for (int i = count_ - 1; i >= 0; --i) {
        auto b = targets_[i];
        if (x >= b.x - b.w / 2 && x < b.x + b.w / 2 && y >= b.y - b.h / 2 && y < b.y + b.h / 2)
            return b.action;
    }
    return Action::None;
}
void View::Button(int x, int y, int w, const char* text, Action action, bool bright) {
    Box(x, y + 3, w, 48, 23, bright ? 0xac6437 : 0x0a1b36);
    Box(x, y, w, 48, 23, bright ? Gold : 0x286076);
    Text(text, x, y, bright ? Ink : 0xfff7de);
    TargetAt(x, y, w, 54, action);
}
void View::DrawHome(const Game& game, bool partial) {
    const auto& s = game.save;
    const int t = game.elapsed / 100;
    Background(Room, partial);
    Box(233, 294, 170, 26, 13, 0x145570);
    const int bob = Wave(t, 4);
    int x = 233 + Wave(t / 2, 3);
    if (game.pose == Pose::Happy) x += Wave(t * 3, 6);
    int y = 185 + bob;
    if (game.pose == Pose::Jump || game.pose == Pose::Shine) y -= 8 + Wave(t * 3, 8);
    if (s.form == 2 || (!s.form && s.stars >= 12 && s.Future() == 2))
        Sprite(Wings, x, y + 26 + Wave(t * 2, 6));
    Sprite(Body, x, y);
    Sprite(s.form == 2 ? SkyHead : s.form == 1 ? BudHead : Head, x, y - 20 + bob / 2);
    const bool asleep = game.pose == Pose::Sleep || game.elapsed > 35000;
    const bool smile = (t % 97 > 82 && s.mood >= 75) || game.pose == Pose::Happy || game.pose == Pose::Jump ||
                       game.pose == Pose::Bath;
    Sprite(asleep || (t + 15) % 37 < 2 ? Sleep : smile ? Joy : Face, x, y - 1 + bob / 2);
    if (s.form == 1 || (!s.form && s.stars >= 12 && s.Future() == 1))
        Sprite(Leaf, x + (s.worn == 1 ? -53 : 3), y - 78);
    if (s.worn == 1) Sprite(Hat, x, y - 80);
    if (s.worn == 2) Sprite(Bow, x + 58, y - 63);
    if (game.pose == Pose::Bite) Sprite(game.ate_apple ? art::Apple : Meal, x, y + 32 + Wave(t * 3, 7));
    if (game.effect && !asleep) {
        for (int i = 0; i < 3; ++i)
            Sprite(game.pose == Pose::Bath    ? Bubble
                   : game.pose == Pose::Shine ? Spark
                                              : Heart,
                   (i % 2 ? 112 : 347) + Wave(t + i, 7), 248 - ((t * 7 + 45 * i) % 128));
    }
    if (asleep)
        Text("...", x + 101, 144, 0xffffff);
    else
        Sprite(Spark, x + 112, 126 + Wave(t, 6));
    if (!s.name) {
        Box(233, 53, 164, 45, 22, Ink);
        Text("口袋星球", 233, 53, Gold);
        if (!partial)
            Button(233, 386, 218, "给星灵取名", Action::Pet, true);
        else
            TargetAt(233, 386, 218, 54, Action::Pet);
    } else {
        Box(185, 55, 154, 42, 22, Ink);
        Text(s.Name(), 139, 55);
        for (unsigned i = 0; i < 4; i++) {
            const int px = 174 + i * 23;
            if (i < s.Total())
                Sprite(Star, px, 55);
            else
                Box(px, 55, 15, 15, 7, 0x42617c);
        }
        TargetAt(185, 55, 164, 70, Action::Book);
        Box(314, 55, 92, 42, 22, Ink);
        Sprite(Coin, 288, 55);
        Text(s.coins > 999 ? "999+" : Line().Num(s.coins).buf, 330, 55);
        TargetAt(319, 55, 96, 64, Action::Shop);
        const art::Sprite icons[] = {Meal, Ball, art::Garden, Bag};
        const Action actions[] = {Action::Care, Action::Play, Action::Garden, Action::Shop};
        const char* labels[] = {"照顾", "训练", "花园", "小店"};
        for (int i = 0; i < 4; i++) {
            const int px = 107 + i * 84, py = i == 0 || i == 3 ? 366 : 379;
            if (!partial) {
                Sprite(art::Button, px, py);
                Sprite(icons[i], px, py - 2);
                Box(px, py + 44, 57, 29, 14, Ink);
                Text(labels[i], px, py + 44);
            }
            TargetAt(px, py + 9, 82, 105, actions[i]);
        }
    }
    TargetAt(233, 196, 242, 226, Action::Pet);
    Box(233, 313, 278, 36, 18, Ink);
    Text(game.Greeting(), game.gained ? 242 : 233, 313, game.gained ? Gold : 0xffffe8);
    if (game.gained) Sprite(Star, 113, 313);
}
void View::Draw(const Game& game, bool partial) {
    count_ = 0;
    if (game.page == Page::Home) {
        DrawHome(game, partial);
        return;
    }
    const auto& s = game.save;
    const auto p = game.page;
    Background(p == Page::Garden ? Sky : Panel, false);
    const char* titles[] = {"",         "你想叫我什么？", "星灵小屋",     "一起训练", "接果子",   "记忆星光",
                            "星光花园", "星星小店",       "模拟英语练习", "成长手记", "晚安小屋", "星灵进化"};
    Box(233, 56, 214, 48, 24, Ink);
    Text(titles[int(p)], 233, 56, Gold);
    Button(233, 406, 116, "返回", Action::Back);
    auto row = [&](int y, const char* label, Action a, bool hot = false) {
        Button(233, y, 260, label, a, hot);
    };
    auto info = [&](int y, const char* label) { Text(label, 233, y, Mint); };
    switch (p) {
        case Page::Name:
            Sprite(art::Heart, 233, 119);
            row(179, "团团", Action::Name0, true);
            row(248, "糯米", Action::Name1);
            row(317, "泡泡", Action::Name2);
            break;
        case Page::Care:
            info(104, Line().Add("饱食 ").Num(s.food).Add("   体力 ").Num(s.energy).buf);
            row(159, "喂饭团  免费", Action::Feed, true);
            row(220, Line().Add("喂苹果  剩 ").Num(s.apples).buf, Action::Apple);
            Button(160, 284, 136, "洗澡", Action::Bath);
            Button(306, 284, 136, "小睡", Action::Nap);
            row(347, "睡到明天", Action::Night);
            break;
        case Page::Play:
            info(110, Line().Add("今日正式训练 ").Num(s.trained).Add("/2").buf);
            row(174, "接果子  敏捷", Action::Catch, true);
            row(245, "记星光  智慧", Action::Memory);
            Text("成功后提升对应能力", 233, 303);
            info(338, "两次之后可自由练习");
            break;
        case Page::Catch:
            info(100, Line()
                          .Num((Game::RoundTime - game.elapsed + 999) / 1000)
                          .Add(" 秒   接到 ")
                          .Num(game.score)
                          .Add("/5")
                          .buf);
            Sprite(art::Apple, game.CatchX(), game.CatchY());
            TargetAt(game.CatchX(), game.CatchY(), 85, 85, Action::Pick);
            Text("点中五个移动的苹果", 233, 354);
            break;
        case Page::Memory: {
            const bool show = game.elapsed < Game::ShowTime;
            info(126, show ? "记住四次亮起的顺序" : "按刚才的顺序点亮");
            const int current = show ? int(game.elapsed / 800) : -1;
            const Action choices[] = {Action::Left, Action::Middle, Action::Right};
            for (int i = 0; i < 3; ++i) {
                const bool lit = show && game.elapsed % 800 < 630 && int(game.sequence[current]) == i;
                Box(113 + i * 120, 227, 94, 94, 47, lit ? Gold : 0x286076);
                Sprite(lit ? Spark : Star, 113 + i * 120, 227);
                if (!show) TargetAt(113 + i * 120, 227, 106, 106, choices[i]);
            }
            info(322, Line().Num(show ? current + 1 : game.score).Add("/4").buf);
            break;
        }
        case Page::Garden:
            Box(233, 122, 270, 41, 20, Ink);
            Text(s.plant == 0   ? "草地里藏着一颗种子"
                 : s.plant == 1 ? "土里透着星光"
                 : s.plant == 2 ? "嫩叶在跟我打招呼"
                                : "星星花开了！",
                 233, 122);
            Box(233, 280, 138, 18, 9, 0x155269);
            if (s.plant >= 2)
                Sprite(Pot, 233, 237);
            else
                Sprite(s.plant ? Leaf : Spark, 233, 254);
            if (s.plant == 3) Sprite(Star, 234, 192 + Wave(game.elapsed / 150, 4));
            row(339,
                s.visited      ? "今天已照料"
                : s.plant == 0 ? "种下种子"
                : s.plant == 1 ? "浇水"
                : s.plant == 2 ? "晒太阳"
                               : "采摘苹果",
                Action::Explore, true);
            break;
        case Page::Shop:
            info(103, Line().Num(s.coins).Add(" 金币   苹果 ").Num(s.apples).buf);
            row(154, "买苹果    3 金币", Action::BuyApple);
            row(216,
                s.worn == 2   ? "摘下蝴蝶结"
                : s.items & 2 ? "戴上蝴蝶结"
                              : "蝴蝶结   15 金币",
                Action::Bow);
            row(278,
                s.worn == 1   ? "摘下星星帽"
                : s.items & 1 ? "戴上星星帽"
                              : "星星帽   40 金币",
                Action::Hat);
            row(340, "模拟赚金币", Action::Reward, true);
            break;
        case Page::Reward:
            Sprite(Coin, 233, 122);
            info(169, "本地体验，每天一次");
            Text("模拟完成三轮口语", 233, 219);
            Text("不录音，不联网", 233, 256);
            row(321, s.claimed ? "今日已领取" : "领取 15 金币", Action::Claim, true);
            break;
        case Page::Book:
            info(105,
                 Line().Add(s.Name()).Add("   第 ").Num(s.day).Add(" 天   ").Num(s.Level()).Add(" 级").buf);
            Text(Line().Add("成长星 ").Num(s.stars).Add("    今日 ").Num(s.Total()).Add("/4").buf, 233, 144);
            Text(Line()
                     .Add("照顾 ")
                     .Num(s.today[0])
                     .Add("   陪伴 ")
                     .Num(s.today[1])
                     .Add("   训练 ")
                     .Num(s.today[2])
                     .buf,
                 233, 181);
            Text(Line().Add("心情 ").Num(s.mood).Add("    亲密 ").Num(s.friends).buf, 233, 221);
            Text(Line().Add("敏捷 ").Num(s.agility).Add("    智慧 ").Num(s.wisdom).buf, 233, 258);
            info(300, s.form          ? s.form == 1 ? "叶芽星灵" : "飞羽星灵"
                      : s.stars >= 16 ? "可以进化啦"
                                      : "攒满 16 星进化");
            row(345, s.form || s.stars < 16 ? "睡到明天" : "查看进化",
                s.form || s.stars < 16 ? Action::Night : Action::Evolve, true);
            break;
        case Page::Night:
            info(127, "模拟进入下一天");
            Text("恢复体力，刷新每日次数", 233, 189);
            Text("成长星和道具都会保留", 233, 233);
            row(314, "确认过夜", Action::Tomorrow, true);
            break;
        case Page::Evolve:
            Sprite(s.Future() == 1 ? Leaf : Spark, 233, 136);
            info(195, s.Future() == 1 ? "苹果与记忆训练" : "接果子训练");
            Text(s.Future() == 1 ? "即将进化为叶芽星灵" : "即将进化为飞羽星灵", 233, 241);
            row(316, "确认进化", Action::Confirm, true);
            break;
        default:
            break;
    }
    if (game.storage_error || game.message) {
        Box(233, p == Page::Garden ? 122 : 103, 304, 42, 20, Ink);
        Text(game.storage_error ? "存档失败，请检查空间" : game.message, 233, p == Page::Garden ? 122 : 103,
             Gold);
    }
}
}  // namespace planet
