#include "keep.h"
#include "base/store.h"
#include "bucket.h"
#include "fit.h"
#include "host.h"
#include "poles.h"
#include "tags.h"
#include "trucks.h"
#include "work.h"
#include <condition_variable>
#include <deque>
#include <filesystem>
#include <mutex>
#include <thread>
#include <windows.h>

using namespace host;
using base::Array;
using base::Data;
using base::Table;
namespace keep {
namespace fs = std::filesystem;
static base::Store store("the lines");

// ---- files are written on a thread of their own: they must not hold up the game
static struct Writer {
    std::mutex lock;
    std::condition_variable news;
    std::deque<base::Store::Job> jobs;
    bool started = false, busy = false;
    void Run() {
        std::unique_lock<std::mutex> l(lock);
        for (;;) {
            news.wait(l, [&] { return !jobs.empty(); });
            const base::Store::Job job = std::move(jobs.front());
            jobs.pop_front();
            busy = true;
            l.unlock();
            job();
            l.lock();
            busy = false;
            news.notify_all();
        }
    }
    void Add(base::Store::Job job) {
        const std::lock_guard<std::mutex> l(lock);
        if (!started) { started = true; std::thread([this] { Run(); }).detach(); }
        jobs.push_back(std::move(job));
        news.notify_all();
    }
    void Wait() {
        std::unique_lock<std::mutex> l(lock);
        news.wait(l, [&] { return jobs.empty() && !busy; });
    }
}& writer = *new Writer;                                           // never taken down: the thread may outlive everything else

// ---- where our files are: <the player's folder>/lines_power
static fs::path P(const std::string& s) { return fs::path(std::u8string(s.begin(), s.end())); }
static std::string S(const fs::path& p) { const auto u = p.generic_u8string(); return std::string(u.begin(), u.end()); }
static std::string Profile() {                                     // while no save names it: the one played in last
    std::error_code e;
    wchar_t roaming[MAX_PATH] = L"";
    GetEnvironmentVariableW(L"APPDATA", roaming, MAX_PATH);
    std::string best;
    fs::file_time_type last{};
    if (!*roaming) return best;
    for (const auto& d : fs::directory_iterator(fs::path(roaming) / "Dirt Town", e)) {
        const std::string n = S(d.path().filename());
        if (!d.is_directory(e) || n.empty() || n.find_first_not_of("0123456789") != std::string::npos) continue;
        const auto t = fs::last_write_time(d.path(), e);
        if (best.empty() || t > last) { last = t; best = S(d.path() / MOD); }
    }
    return best;
}

// ---- what is kept
static Array Three(const double p[3]) { return { p[0], p[1], p[2] }; }
static uint32_t Id(const Table& t, const char* key = "id") { const double n = t.Number(key); return n >= 1 && n < 4e9 ? (uint32_t)n : 0; }
static Data Now() {
    Data d;
    for (const tags::Saved& t : tags::Keep()) d.Add("thing").Set("id", (double)t.id).Set("item", t.item).Set("at", Three(t.at));
    for (const poles::Pole& p : poles::All()) if (p.state.grip && !p.state.firm) d.Add("half_filled").Set("id", (double)p.id);
    for (const auto& [id, on] : fit::Ons()) d.Add("pins").Set("pole", (double)id).Set("pin", Array{ on.pin[0], on.pin[1], on.pin[2] });
    for (const auto& [id, rim] : bucket::Rims()) for (int i = 0; i < bucket::HOOKS; i++) if (const bucket::Hook& h = rim.hook[i]; h.has)
        d.Add("hook").Set("truck", (double)id).Set("hook", i).Set("kind", (int)h.t.kind).Set("n", h.t.n);
    for (const auto& [id, h] : trucks::Holes()) d.Add("hole").Set("truck", (double)id).Set("at", Array{ h.hole.x, h.hole.z }).Set("level", h.hole.level).Set("top", h.top)
        .Set("carries", h.hole.carries).Set("stuff", h.hole.stuff);
    return d;
}
static void Take(const Data& d) {
    std::vector<tags::Saved> things;
    for (const Table* t : d.All("thing")) if (const auto at = t->Numbers("at"); at.size() == 3 && Id(*t)) things.push_back({ t->Text("item"), Id(*t), { at[0], at[1], at[2] } });
    tags::Open(things);
    std::vector<uint32_t> half;
    for (const Table* t : d.All("half_filled")) if (Id(*t)) half.push_back(Id(*t));
    poles::Open(half);
    fit::All pins;
    for (const Table* t : d.All("pins")) if (const auto p = t->Numbers("pin"); p.size() == 3 && Id(*t, "pole"))
        for (int i = 0; i < 3; i++) pins[Id(*t, "pole")].pin[i] = p[i] == 1 ? fit::LOOSE : p[i] == 2 ? fit::TIGHT : fit::EMPTY;
    bucket::All rims;
    for (const Table* t : d.All("hook")) {
        const double i = t->Number("hook", -1), k = t->Number("kind", -1), n = t->Number("n");
        if (Id(*t, "truck") && i >= 0 && i < bucket::HOOKS && k >= 0 && k < (int)goods::KINDS && n >= 0 && n <= goods::FULL) rims[Id(*t, "truck")].hook[(int)i] = { true, { (goods::Kind)(int)k, (int)n } };
    }
    std::map<uint32_t, trucks::Dug> holes;
    for (const Table* t : d.All("hole")) if (const auto at = t->Numbers("at"); at.size() == 2 && Id(*t, "truck")) {
        trucks::Dug h;
        h.hole.x = at[0]; h.hole.z = at[1]; h.hole.level = t->Number("level"); h.top = t->Number("top");
        h.hole.carries = std::clamp(t->Number("carries"), 0., 2.); h.hole.stuff = (int)t->Number("stuff", -1);
        holes[Id(*t, "truck")] = h;
    }
    trucks::Open(holes);
    goods::Open();
    bucket::Open(rims);
    fit::Open(pins);
    work::Open();
}

void Join() {
    store.later = [](base::Store::Job job) { writer.Add(std::move(job)); };
    store.wait = [] { writer.Wait(); };
}
static bool open = false;
static std::string was;                                            // as it was written last
void Open(const std::string& map, const std::string& save) {
    const std::string home = save.empty() ? Profile() : S(P(save).parent_path().parent_path() / MOD);
    if (home.empty()) ml->Log(MOD, "the player's folder was not found: what is on the poles is not saved");
    Take(store.Open(home, map, save));
    open = true; was.clear();
}
static void Put() {
    Data d = Now();
    if (std::string text = base::Write(d); text != was) { was = std::move(text); store.Put(std::move(d)); }
}
void Tick(uintptr_t s) {
    if (!open) return;
    if (ticks % 120 == 0) Put();
    std::string f, save, title;
    if (ticks % 15 == 0 && game::SiteFiles(s, &f, &save, &title) && store.Saved(save)) store.Mark(save, Now());
    if (const std::string trouble = store.Trouble(); !trouble.empty()) {
        ml->Log(MOD, "%s", trouble.c_str());
        ml->Toast("The lines could not be saved");
    }
}
void Close() {
    if (open) Put();
    open = false;
    store.Close();
}
}
