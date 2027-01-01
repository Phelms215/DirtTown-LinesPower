// The file tools/models.py wrote, read the way the plugin does, and every point the plugin asks for
#include "../src/base/figures.h"
#include "../src/base/file.h"
#include "check.h"
#include <cmath>
int main() {
    std::string text, why;
    base::Figures f;
    if (!base::ReadFile("build/lines_power/lines_power_models/figures.toml", &text)) { Check("no figures.toml: test/run.sh makes it", false); return Done(); }
    Check(("reads: " + why).c_str(), base::ReadFigures(text, &f, &why));
    if (!why.empty()) printf("%s\n", why.c_str());
    const char* const all[][16] = {
        { "bucket_crane", "hook", "hook_top", "line_end", "line_drop", "line_drum", "line_roller", "line_sheave", "auger_tip", "claw_middle", "bucket_floor", "bucket_levers", "tool_hook_1", "tool_hook_4" },
        { "crane_digger", "hook", "hook_top", "line_end", "line_drop", "line_drum", "line_roller", "line_sheave", "auger_tip", "claw_middle" },
        { "bucket_truck", "bucket_floor", "bucket_levers", "tool_hook_1", "tool_hook_4", "reel_stand" }, { "cherry_picker", "bucket_floor", "bucket_levers", "tool_hook_1", "tool_hook_4" },
        { "pole", "butt", "top", "eye", "claws", "insulator_1", "insulator_2", "insulator_3", "transformer", "transformer_bolt_1", "transformer_bolt_2", "service" },
        { "transformer", "eye", "pole", "bolt_1", "bolt_2", "high_1", "high_2", "low_1", "low_2", "low_3", "fuse" }, { "wire_trailer", "shaft", "wire_out", "brake" },
        { "house", "meter", "panel", "service", "service_in" }, { "workshop", "meter", "panel", "service", "service_in" }, { "supply", "high_1", "high_2", "high_3", "breaker" },
        { "generator", "plug_1", "breaker", "start" }, { "generator_trailer", "plug_1", "breaker", "start" }, { "pole_bundle", "pole_1", "pole_6" },
        { "hookup_house", "piece_house" }, { "hookup_shop", "piece_shop" }, { "hookup_warehouse", "piece_meter", "piece_main", "piece_gutter" },
        { "plant_switchgear", "breaker", "eye", "middle" }, { "plant_transformer", "bush_1", "bush_2", "bush_3", "eye", "middle" }, { "plant_frame", "high_1", "high_2", "high_3", "eye", "middle" },
        { "light_trailer", "start", "winch", "shine_1", "shine_4" }, { "road_light", "service", "meter", "shine_1", "eye", "middle" }, { "flood_lights", "piece_1", "piece_2" }, { "wall_lanterns", "piece_1", "piece_2" },
        { "post_lamps", "piece_1", "piece_2" }, { "path_lights", "piece_1", "piece_2", "piece_3", "piece_4" } };
    for (const auto& row : all) for (int i = 1; i < 16 && row[i]; i++) Check((std::string(row[0]) + " " + row[i]).c_str(), !f.At(row[0], row[i]).body.empty());
    for (const char* n : { "drill.grip", "cutters.cuts", "insulator.groove", "roller.groove" }) Check(n, f.points.count(n) == 1);
    Check("the hook's number", f.Number("bucket_crane", "hook_number", 0) == 8 && f.Number("crane_digger", "hook_number", 0) == 8);
    Check("rows", f.rows["panel.breakers"].size() > 6 && f.Number("pole", "eye_up", 0) == 9.2 && !f.At("pole", "nothing").there);
    return Done();
}
