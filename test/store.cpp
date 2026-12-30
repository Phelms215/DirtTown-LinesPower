// The file beside the player's saves
#include "../src/base/file.h"
#include "../src/base/store.h"
#include "check.h"
#include <chrono>
#include <filesystem>
#include <fstream>
using namespace base;
namespace fs = std::filesystem;
static const fs::path ROOT = fs::temp_directory_path() / "power_store_test";
static int minute = 0;
static void Saved(const std::string& f) {                          // the game writes its save, each later than the one before
    std::ofstream(f) << "game";
    fs::last_write_time(f, fs::file_time_type::clock::now() + std::chrono::minutes(++minute));
}
static Data With(double m) { Data d; d.Add("reel").Set("m", m).Set("at", Array{ 1.5, 2, 3 }); return d; }
static double Has(const Data& d) { const auto v = d.All("reel"); return v.empty() ? -1 : v[0]->Number("m"); }

int main() {
    fs::remove_all(ROOT);
    fs::create_directories(ROOT / "saves");
    const std::string home = (ROOT / "power").string(), a = (ROOT / "saves/valley.save").string(), b = (ROOT / "saves/valley 2.save").string();
    {   // saved, played on, left: that save comes back as it was. And one the game wrote while it closed has the latest
        Store t("lines"); t.Open(home, "valley.toml", ""); t.Put(With(1)); Saved(a);
        Check("tSaveda", t.Saved(a)); t.Mark(a, With(1)); Check("tSaveda", !t.Saved(a));
        t.Put(With(2)); t.Close(); Check("tTroubleempty", t.Trouble().empty());
        Store u("lines"); Check("HasuOpenhome valleytoml a  1", Has(u.Open(home, "valley.toml", a)) == 1);
        u.Put(With(3)); Saved(a); u.Close();
        Store v("lines"); Check("HasvOpenhome valleytoml a  3", Has(v.Open(home, "valley.toml", a)) == 3);
    }
    {   // the text
        Book k; k.now = With(3); k.saved = With(1); k.stamp = "12"; k.now.Add("job").Set("text", "job 1 \"x\"\n2\n");
        Book r; std::string why;
        Check("ReadPrintk r why  Printr  Printk  rstamp", Read(Print(k), &r, &why) && Print(r) == Print(k) && r.stamp == "12" && Has(r.saved) == 1 && r.saved.sections.size() == 1 && r.now.All("job")[0]->Text("text") == "job 1 \"x\"\n2\n");
        Check("Readformat  2n r why  Readwet r why", !Read("format = 2\n", &r, &why) && !Read("[[wet", &r, &why));
    }
    {   // another slot keeps its own, and a new game starts with nothing
        Store s("lines");
        s.Open(home, "valley.toml", a);
        s.Put(With(2)); Saved(a); s.Mark(a, With(2));
        s.Put(With(5)); Saved(b);
        Check("sSavedb", s.Saved(b));
        s.Mark(b, With(5));
        s.Close();
        Store t("lines");
        Check("HastOpenhome valleytoml a  2  HastOpenho", Has(t.Open(home, "valley.toml", a)) == 2 && Has(t.Open(home, "valley.toml", b)) == 5 && Has(t.Open(home, "valley.toml", "")) == -1);
    }
    {   // damaged: the copy before it, then none, and it says so
        const std::string f = home + "/sites/valley.toml";
        Store s("lines");
        s.Open(home, "valley.toml", a);
        s.Put(With(4)); s.Put(With(6)); s.Close();
        Saved(a);
        std::ofstream(f, std::ios::trunc) << "half a fi";
        Store t("lines");
        Check("HastOpenhome valleytoml a  4  tTroubleem", Has(t.Open(home, "valley.toml", a)) == 4 && t.Trouble().empty());
        t.Close();
        for (const char* tail : { "", ".1", ".2", ".3" }) std::ofstream(f + tail, std::ios::trunc) << "rubbish";
        Store u("lines");
        Check("HasuOpenhome valleytoml a  1  uTroubleem", Has(u.Open(home, "valley.toml", a)) == -1 && !u.Trouble().empty() && u.Trouble().empty() && fs::exists(f + ".broken"));
    }
    {   // no folder to write in
        std::ofstream(ROOT / "file") << "x";
        Store s("lines");
        s.Open((ROOT / "file").string(), "valley.toml", a);
        s.Put(With(1));
        Check("sTroubleempty", !s.Trouble().empty());
        Store t("lines");
        Check("HastOpen valleytoml a  1", Has(t.Open("", "valley.toml", a)) == -1);
        t.Put(With(1));
        Check("tTroubleempty", t.Trouble().empty());
    }
    fs::remove_all(ROOT);
    return Done();
}
