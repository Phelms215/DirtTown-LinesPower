#include "keep.h"
#include "api.h"
#include "base/rest.h"
#include "base/store.h"
#include "base/writer.h"
#include "bucket.h"
#include "cables.h"
#include "fit.h"
#include "game/known.h"
#include "game/machine.h"
#include "host.h"
#include "jobs.h"
#include "lamps.h"
#include "loads.h"
#include "mains.h"
#include "meters.h"
#include "plants.h"
#include "poles.h"
#include "pots.h"
#include "pulls.h"
#include "reels.h"
#include "tags.h"
#include "towers.h"
#include "trucks.h"
#include "line/pull.h"
#include "line/splice.h"
#include "wires.h"
#include "work.h"
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <windows.h>

using namespace host;
using base::Array;
using base::Data;
using base::Table;
namespace keep {
namespace fs = std::filesystem;
static base::Store store("the lines");

// ---- files are written on a thread of their own: they must not hold up the game
static base::Writer& writer = *new base::Writer;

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
// All there is in the file. A row that waits for its item pack, or that a newer version of ours wrote, stays there as it is: see base/rest.h
static const std::vector<base::RowKind> ROWS = {
    { "thing", "id", "thing", "id item at", "" }, { "guest", "id", "thing:guest", "id kind=building|source|line_source|clamp mod key title pole up tall turn at yaw size ends hand no_card", "pole=thing" },
    { "hookup", "id", "thing:hookup", "id sort<3 at yaw over top screws up", "" }, { "lamp", "id", "thing:lamp", "id kind=flood_light|wall_lantern|post_lamp|path_light at yaw on", "" }, { "light_mast", "id", "", "id up", "id=thing" },
    { "half_filled", "id", "", "id", "id=thing" }, { "stands", "id", "", "id at up front", "id=thing" }, { "tower", "id", "", "id on at yaw", "id=thing on=thing" }, { "pins", "pole", "", "pole pin", "pole=thing" },
    { "hook", "truck hook", "", "truck hook tool", "truck=thing" }, { "hole", "truck", "", "truck at level top carries stuff material", "truck=thing" }, { "hangs", "truck load", "", "truck load eye length lies", "truck=thing load=thing" },
    { "trailer", "id", "", "id metres high", "id=thing" }, { "wire", "id", "wire", "id ends tied metres sides splices first lies", "ends=thing" }, { "transformer", "id", "", "id pole bolts joined wire", "id=thing pole=thing" },
    { "cable", "id", "cable", "id ends metres lies", "ends/0=thing ends/2=thing" }, { "switch", "id", "", "id on", "id=thing" }, { "burned_out", "id", "", "id", "id=thing" }, { "pull", "", "", "text", "" }, { "place", "", "", "at", "" },
    { "laying", "contract id", "", "contract type id ends at yaw damaged off tag done", "" } };
static base::Rest rest;
static Data Now() {
    Data d;
    for (const tags::Saved& t : tags::Keep()) d.Add("thing").Set("id", (double)t.id).Set("item", t.item).Set("at", Three(t.at));
    api::Save(&d);
    for (const poles::Pole& p : poles::All()) if (p.state.grip && !p.state.firm) d.Add("half_filled").Set("id", (double)p.id);
    for (const poles::Pole& p : poles::All()) if (p.state.firm) d.Add("stands").Set("id", (double)p.id).Set("at", Three(p.at)).Set("up", Three(p.up)).Set("front", Three(p.front));
    for (const towers::Saved& t : towers::Keep()) d.Add("tower").Set("id", (double)t.id).Set("on", (double)t.on).Set("at", Three(t.foot)).Set("yaw", t.yaw);
    for (const auto& [id, on] : fit::Ons()) d.Add("pins").Set("pole", (double)id).Set("pin", Array{ on.pin[0], on.pin[1], on.pin[2] });
    for (const auto& [id, rim] : bucket::Rims()) for (int i = 0; i < bucket::HOOKS; i++) if (const bucket::Hook& h = rim.hook[i]; h.has)
        d.Add("hook").Set("truck", (double)id).Set("hook", i).Set("tool", goods::Id(h.t));
    for (const auto& [id, h] : trucks::Holes()) d.Add("hole").Set("truck", (double)id).Set("at", Array{ h.hole.x, h.hole.z }).Set("level", h.hole.level).Set("top", h.top)
        .Set("carries", h.hole.carries).Set("stuff", h.hole.stuff).Set("material", game::MaterialName(site, h.hole.stuff));
    for (const loads::Slung& s : loads::Keep()) d.Add("hangs").Set("truck", (double)s.truck).Set("load", (double)s.load).Set("eye", s.eye).Set("length", s.length)
        .Set("lies", Array{ s.lies.at[0], s.lies.at[1], s.lies.at[2], s.lies.turned[0], s.lies.turned[1], s.lies.turned[2], s.lies.turned[3] });
    for (const auto& [id, r] : reels::Metres()) { Table& t = d.Add("trailer").Set("id", (double)id).Set("metres", r.metres); if (r.high) t.Set("high", true); }
    for (const wires::Span& s : wires::All()) {
        Table& t = d.Add("wire").Set("id", (double)s.id).Set("ends", Array{ (double)s.end[0], (double)s.end[1] }).Set("tied", Array{ s.tied[0], s.tied[1] }).Set("metres", s.metres);
        if (s.side[0] || s.side[1]) t.Set("sides", Array{ (double)s.side[0], (double)s.side[1] });
        if (!s.sleeves.empty()) t.Set("splices", Array(s.sleeves.begin(), s.sleeves.end()));
        if (!s.Up()) { rope::Line l = s.loose; l.Release(); t.Set("first", s.first).Set("lies", l.Save()); }
    }
    for (const pots::Pot& p : pots::All()) d.Add("transformer").Set("id", (double)p.id).Set("pole", (double)p.pole).Set("bolts", Array{ p.bolt[0], p.bolt[1] }).Set("joined", p.joined).Set("wire", p.wire);
    for (const cables::Cable& c : cables::All()) d.Add("cable").Set("id", (double)c.id).Set("ends", Array{ (double)c.end[0].id, c.end[0].plug, (double)c.end[1].id, c.end[1].plug }).Set("metres", c.metres).Set("lies", c.line.Save());
    meters::Save(&d);
    lamps::Save(&d);
    mains::Save(&d);
    for (const std::string& s : pulls::Keep()) d.Add("pull").Set("text", s);
    for (const jobs::Place& n : jobs::Places()) d.Add("place").Set("at", n.line ? Array{ n.x, n.z, n.x2, n.z2 } : Array{ n.x, n.z });
    for (const jobs::Laying& l : jobs::Keep()) d.Add("laying").Set("contract", l.contract).Set("type", l.type).Set("id", l.id).Set("ends", Array{ l.ends[0], l.ends[1] }).Set("at", Three(l.at)).Set("yaw", l.yaw)
        .Set("damaged", l.damaged).Set("off", l.off).Set("tag", (double)l.tag).Set("done", l.done);
    base::Rest::Count(&d, "thing", tags::Next()); base::Rest::Count(&d, "wire", wires::Next()); base::Rest::Count(&d, "cable", cables::Next());
    rest.Add(&d);
    return d;
}
static bool Waits(const std::string& text) {                       // a line that is being pulled, and something it runs over or hangs on waits
    pull::Job j;
    if (!j.Load(text)) return true;
    const auto out = [](uint32_t id) { return id && rest.Out("thing", id); };
    if (out(j.reel) || out(j.winch) || std::any_of(j.poles.begin(), j.poles.end(), out)) return true;
    for (const rope::Line* l : { &j.guide, &j.wire }) if (std::any_of(l->holds.begin(), l->holds.end(), [&](const rope::Hold& h) { return (h.kind == rope::ROLLER || h.kind == rope::TIED) && out(h.id); })) return true;
    return false;
}
static void Take(Data d) {
    rest.Open(&d, ROWS, [](const std::string&, uint32_t, const Table* t) { const std::string i = t ? t->Text("item") : ""; return !i.empty() && !game::Known(ml, i.c_str()) && !machine::Find(site, i.c_str(), 0); });
    std::erase_if(d.sections, [](const base::Section& s) { const bool w = s.name == "pull" && Waits(s.table.Text("text")); if (w) rest.Hold(s); return w; });
    if (const size_t n = rest.Waits().size()) {                    // said at each opening: as long as it is so, the line stands there without them
        ml->Log(MOD, "%d things of this save wait: the game does not have them today (%s), as the items of Lines & Power are missing. They are kept, with all that is tied to them, until the items are back", (int)n, rest.Waits()[0].c_str());
        ml->Toast("Some of your poles and wires are not there: the items of Lines & Power are missing. They are kept for you");
    }
    std::vector<tags::Saved> things;
    for (const Table* t : d.All("thing")) if (const auto at = t->Numbers("at"); at.size() == 3 && Id(*t)) things.push_back({ t->Text("item"), Id(*t), { at[0], at[1], at[2] } });
    std::vector<poles::Stood> stood;
    for (const Table* t : d.All("stands")) if (const auto at = t->Numbers("at"), up = t->Numbers("up"), front = t->Numbers("front"); Id(*t) && at.size() == 3 && up.size() == 3 && front.size() == 3) {
        poles::Stood s;
        s.id = Id(*t);
        for (size_t i = 0; i < 3; i++) { s.at[i] = at[i]; s.up[i] = up[i]; s.front[i] = front[i]; }
        stood.push_back(s);
        for (tags::Saved& k : things) if (k.id == s.id) k.within = 15;
    }
    for (const Table* t : d.All("transformer")) for (tags::Saved& k : things) if (k.id == Id(*t)) k.within = 15;
    std::vector<towers::Saved> steel;
    for (const Table* t : d.All("tower")) if (const auto at = t->Numbers("at"); Id(*t) && Id(*t, "on") && at.size() == 3) {
        towers::Saved s;
        s.id = Id(*t); s.on = Id(*t, "on"); s.yaw = t->Number("yaw");
        for (size_t i = 0; i < 3; i++) s.foot[i] = at[i];
        steel.push_back(s);
        for (tags::Saved& k : things) if (k.id == s.id) k.within = 15;
    }
    tags::Open(things, base::Rest::Counted(d, "thing"));
    api::Open(d);                                                  // before the cables and wires that are tied to what other mods brought
    meters::Open(d);
    lamps::Open(d);
    plants::Open();
    std::vector<uint32_t> half;
    for (const Table* t : d.All("half_filled")) if (Id(*t)) half.push_back(Id(*t));
    poles::Open(half, std::move(stood));
    towers::Open(std::move(steel));
    fit::All pins;
    for (const Table* t : d.All("pins")) if (const auto p = t->Numbers("pin"); p.size() == 3 && Id(*t, "pole"))
        for (int i = 0; i < 3; i++) pins[Id(*t, "pole")].pin[i] = p[i] == 1 ? fit::LOOSE : p[i] == 2 ? fit::TIGHT : fit::EMPTY;
    bucket::All rims;
    for (const Table* t : d.All("hook")) {
        const double i = t->Number("hook", -1);
        goods::Thing g;
        if (Id(*t, "truck") && i >= 0 && i < bucket::HOOKS && goods::Named(t->Text("tool"), &g)) rims[Id(*t, "truck")].hook[(int)i] = { true, g };
        else rest.Hold({ "hook", true, *t });
    }
    std::map<uint32_t, trucks::Dug> holes;
    for (const Table* t : d.All("hole")) if (const auto at = t->Numbers("at"); at.size() == 2 && Id(*t, "truck")) {
        trucks::Dug h;
        h.hole.x = at[0]; h.hole.z = at[1]; h.hole.level = t->Number("level"); h.top = t->Number("top");
        h.hole.carries = std::clamp(t->Number("carries"), 0., 2.); h.hole.stuff = (int)t->Number("stuff", -1);
        if (const std::string m = t->Text("material"); !m.empty()) if (const int n = game::Material(site, m.c_str()); n >= 0) h.hole.stuff = n;      // another mod may have moved the numbers
        holes[Id(*t, "truck")] = h;
    }
    trucks::Open(holes);
    std::vector<loads::Slung> hung;
    for (const Table* t : d.All("hangs")) if (const double l = t->Number("length"); Id(*t, "truck") && Id(*t, "load") && l >= .5 && l < 60) {
        loads::Slung s{ Id(*t, "truck"), Id(*t, "load"), (int)std::clamp(t->Number("eye"), 0., 11.), l, {} };
        const auto n = t->Numbers("lies");
        if (n.size() == 7) for (size_t i = 0; i < 7; i++) if (i < 3) s.lies.at[i] = n[i]; else s.lies.turned[i - 3] = (float)n[i];
        else s.lies.turned[3] = 0;
        hung.push_back(s);
    }
    loads::Hang(hung);
    reels::All metres;
    for (const Table* t : d.All("trailer")) if (const double m = t->Number("metres", -1); Id(*t) && m >= 0) metres[Id(*t)] = { m, t->Flag("high") };
    reels::Open(metres);
    std::vector<wires::Span> spans;
    for (const Table* t : d.All("wire")) {
        wires::Span s;
        const auto ends = t->Numbers("ends");
        const base::Value* tied = t->Find("tied");
        const Array* on = tied ? std::get_if<Array>(&tied->v) : nullptr;
        s.id = Id(*t); s.metres = t->Number("metres");
        if (!s.id || ends.size() != 2 || !(ends[0] >= 1) || !(ends[1] >= 1) || !on || on->size() != 2 || !(s.metres > 0) || s.metres > 2000) { rest.Hold({ "wire", true, *t }); continue; }
        for (int e = 0; e < 2; e++) { s.end[e] = (uint32_t)ends[(size_t)e]; const bool* b = std::get_if<bool>(&(*on)[(size_t)e].v); s.tied[e] = b && *b; }
        if (const auto sides = t->Numbers("sides"); sides.size() == 2) for (size_t e = 0; e < 2; e++) s.side[e] = sides[e] == 1;
        s.first = t->Number("first") == 1;
        s.sleeves = splice::Good(t->Numbers("splices"), s.metres);
        if (!s.Up() && !s.loose.Load(t->Text("lies"))) { rest.Hold({ "wire", true, *t }); continue; }
        spans.push_back(std::move(s));
    }
    wires::Open(std::move(spans), base::Rest::Counted(d, "wire"));
    const auto flags = [](const Table& t, const char* key, bool out[2]) {
        const base::Value* v = t.Find(key);
        const Array* a = v ? std::get_if<Array>(&v->v) : nullptr;
        for (size_t i = 0; a && i < 2 && i < a->size(); i++) { const bool* b = std::get_if<bool>(&(*a)[i].v); out[i] = b && *b; }
    };
    std::vector<pots::Pot> hung_up;
    for (const Table* t : d.All("transformer")) if (Id(*t) && Id(*t, "pole")) {
        pots::Pot p;
        p.id = Id(*t); p.pole = Id(*t, "pole"); p.joined = t->Flag("joined"); p.wire = (int)std::clamp(t->Number("wire"), 0., 2.);
        flags(*t, "bolts", p.bolt);
        if (p.bolt[0] || p.bolt[1]) hung_up.push_back(p);
    }
    pots::Open(hung_up);
    std::vector<cables::Cable> cable;
    for (const Table* t : d.All("cable")) {
        cables::Cable c;
        const auto e = t->Numbers("ends");
        c.id = Id(*t); c.metres = std::clamp(t->Number("metres"), 0., 200.);
        if (!c.id || e.size() != 4 || !(e[0] >= 1) || !c.line.Load(t->Text("lies"))) { rest.Hold({ "cable", true, *t }); continue; }
        for (size_t i = 0; i < 2; i++) c.end[i] = { (uint32_t)std::max(0., e[i * 2]), (int)std::clamp(e[i * 2 + 1], 0., 3.) };
        cable.push_back(std::move(c));
    }
    cables::Open(std::move(cable), base::Rest::Counted(d, "cable"));
    mains::Open(d);
    std::vector<std::string> pulling;
    for (const Table* t : d.All("pull")) pulling.push_back(t->Text("text"));
    pulls::Open(pulling);
    std::vector<jobs::Laying> laying;
    for (const Table* t : d.All("laying")) if (const auto at = t->Numbers("at"), e = t->Numbers("ends"); at.size() == 3 && e.size() == 2) {
        jobs::Laying l;
        l.contract = t->Text("contract"); l.type = t->Text("type"); l.id = (int)t->Number("id"); l.yaw = t->Number("yaw"); l.damaged = t->Flag("damaged"); l.off = t->Flag("off"); l.tag = Id(*t, "tag"); l.done = t->Flag("done");
        for (size_t i = 0; i < 3; i++) l.at[i] = at[i];
        for (size_t i = 0; i < 2; i++) l.ends[i] = (int)e[i];
        laying.push_back(std::move(l));
    }
    std::vector<jobs::Place> places;
    for (const Table* t : d.All("place")) { const auto at = t->Numbers("at"); if (at.size() == 2) places.push_back({ at[0], at[1] }); else if (at.size() == 4) places.push_back({ at[0], at[1], at[2], at[3], true }); }
    jobs::Open(std::move(laying), std::move(places));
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
    if (ticks % 60 == 30) store.Again();
    if (const std::string note = store.Note(); !note.empty()) ml->Log(MOD, "%s", note.c_str());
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
