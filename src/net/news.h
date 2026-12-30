// Telling other mods what has happened, and finding out what has. The parts of the mod do not call out: they are looked at once in a while,
// what is different becomes news, and the news goes out when nobody is in the middle of anything. No game calls: test/guests.cpp tries it.
#pragma once
#include <cstdint>
#include <functional>
#include <map>
#include <string>
#include <vector>

namespace news {
struct News { int what = 0; uint32_t id = 0; std::string mod, key; uint32_t ends[2] = {}; double amps = 0; };      // mod: "" for all of them

class Post {
public:
    using Fn = void (*)();                                         // whatever the others gave: the caller knows its real type
    void Tell(const std::string& mod, Fn fn);                      // one for each mod. Null: none any more
    void Add(News n) { waiting.push_back(std::move(n)); }
    // Calls out. What the called ones do may add news, for the next time, and may take anybody off the list, at once.
    // still: whether it is worth telling by now
    void Deliver(const std::function<bool(const News&)>& still, const std::function<void(const std::string& mod, Fn, const News&)>& call);
    void Drop() { waiting.clear(); }                               // another map
private:
    std::map<std::string, Fn> mods;
    std::vector<News> waiting;
};

class Watch {                                                      // poles and wires. The first look tells nothing
public:
    struct Wire { bool up = false; uint32_t ends[2] = {}; };
    struct Words { int firm, loose, gone, up, down; };             // what each is called outside
    void Look(const std::map<uint32_t, bool>& poles, const std::map<uint32_t, Wire>& wires, const Words& w, Post* to);
    void Forget() { seen = false; }
private:
    bool seen = false;
    std::map<uint32_t, bool> poles;                                // whether it is firm
    std::map<uint32_t, Wire> wires;
};
}
