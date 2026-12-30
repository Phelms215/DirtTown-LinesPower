#include "news.h"
#include <utility>

namespace news {
void Post::Tell(const std::string& mod, Fn fn) { if (fn) mods[mod] = fn; else mods.erase(mod); }
void Post::Deliver(const std::function<bool(const News&)>& still, const std::function<void(const std::string&, Fn, const News&)>& call) {
    const std::vector<News> now = std::exchange(waiting, {});
    for (const News& n : now) {
        std::vector<std::string> to;
        for (const auto& [mod, fn] : mods) if (n.mod.empty() || n.mod == mod) to.push_back(mod);
        for (const std::string& mod : to) if (const auto i = mods.find(mod); i != mods.end() && still(n)) call(mod, i->second, n);
    }
}
void Watch::Look(const std::map<uint32_t, bool>& p, const std::map<uint32_t, Wire>& w, const Words& say, Post* to) {
    const auto tell = [&](int what, uint32_t id, const Wire* wire = nullptr) {
        News n;
        n.what = what; n.id = id;
        if (wire) { n.ends[0] = wire->ends[0]; n.ends[1] = wire->ends[1]; }
        to->Add(std::move(n));
    };
    if (seen) {
        for (const auto& [id, was] : wires) if (const auto i = w.find(id); was.up && (i == w.end() || !i->second.up)) tell(say.down, id, &was);      // before its pole
        for (const auto& [id, firm] : poles) if (!p.count(id)) tell(say.gone, id);
        for (const auto& [id, firm] : p) if (const auto i = poles.find(id); firm != (i != poles.end() && i->second)) tell(firm ? say.firm : say.loose, id);
        for (const auto& [id, now] : w) if (const auto i = wires.find(id); now.up && (i == wires.end() || !i->second.up)) tell(say.up, id, &now);
    }
    seen = true; poles = p; wires = w;
}
}
