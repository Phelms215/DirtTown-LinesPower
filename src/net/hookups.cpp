#include "hookups.h"
#include <algorithm>
#include <cstring>

namespace hookups {
using namespace layout;
static const std::vector<Hookup> ALL{
    { HOOKUP_HOUSE, "power.hookup.house", "Power hookup, house, 200 A", "The meter on the outside wall. The service cable goes to the top of its pipe.", "House breaker box, 200 A", "lp_hookup_house", { { 0, .055, .45 } },
        { { -.15, .15, 0, .45, 0, .12 }, { -.09, .09, .22, .34, .12, .2 }, { -.06, .06, .19, .37, .12, .2 }, { -.07, .07, 1.2, 1.24, 0, .11 } } },
    { HOOKUP_SHOP, "power.hookup.shop", "Power hookup, shop, 400 A", "A meter and a main switch on the outside wall, for a big house, a garage or a shop.", "Shop breaker box, 400 A", "lp_hookup_shop", { { -.14, .08, .9 } },
        { { -.3, .3, 0, .9, 0, .2 }, { -.23, -.05, .58, .7, .2, .28 }, { -.2, -.08, .55, .73, .2, .28 }, { .04, .24, .1, .8, .2, .215 }, { .12, .16, .4, .6, .215, .27 }, { -.23, -.05, 1.6, 1.65, 0, .13 } } },
    { HOOKUP_WAREHOUSE, "power.hookup.warehouse", "Power hookup, warehouse, 1200 A", "A meter cabinet and a big main switch on the outside wall, with two pipes up.", "Warehouse breaker box, 1200 A", "lp_hookup_warehouse", { { -.35, .1, 1.65 }, { -.1, .1, 1.65 } },
        { { -.8, .1, 0, 1.4, 0, .3 }, { -.74, -.37, .06, 1.34, .3, .315 }, { -.33, .04, .06, 1.34, .3, .315 }, { -.65, -.47, .92, 1.04, .315, .39 }, { -.62, -.5, .89, 1.07, .315, .39 }, { .2, .8, .15, 1.3, 0, .28 }, { .26, .74, .21, 1.24, .28, .295 }, { -.8, .8, 1.45, 1.65, 0, .2 }, { -.5, -.4, 1.4, 1.45, .05, .15 }, { .45, .55, 1.3, 1.45, .05, .15 } } },
    { PLANT, "power.hookup.factory", "Power hookup, factory, 3000 A", "Its own transformer and switchgear, beside the building. A power line from the poles goes straight to it, not a service cable. The wires come in on its front.", "Factory switchboard, 3000 A", nullptr, {},
        { { -2.2, 2.2, 0, .15, -1.95, -.35 }, { -1.55, 1.55, 0, .15, .3, 1.8 }, { 1.65, 2.35, 0, .15, .7, 2.3 }, { -2.35, -1.65, 0, .15, .7, 2.3 },      // the feet of its three parts. Together they are the slab
          { -1.95, 1.95, .15, 2.45, -1.7, -.6 }, { -1.9, -.98, .25, 2.35, -.6, -.58 }, { -.94, -.02, .25, 2.35, -.6, -.58 }, { .02, .94, .25, 2.35, -.6, -.58 }, { .98, 1.9, .25, 2.35, -.6, -.58 },      // the switchgear
          { -1.1, 1.1, .25, 2.1, .4, 1.7 }, { -1.45, -1.1, .4, 1.9, .55, 1.55 }, { 1.1, 1.45, .4, 1.9, .55, 1.55 }, { -.4, .4, 1.4, 1.8, -.6, .4 },      // the transformer, its coolers and what joins the two
          { -2.1, -1.9, .15, 7.1, 1.4, 1.6, 8 }, { 1.9, 2.1, .15, 7.1, 1.4, 1.6, 8 }, { -2.2, 2.2, 7.1, 7.3, 1.4, 1.6 },      // the frame the line comes to
          { -.95, -.85, 7.3, 7.65, 1.45, 1.55, 6 }, { -.05, .05, 7.3, 7.65, 1.45, 1.55, 6 }, { .85, .95, 7.3, 7.65, 1.45, 1.55, 6 },
          { -.95, -.85, 2.1, 2.55, 1.45, 1.55, 6 }, { -.05, .05, 2.1, 2.55, 1.45, 1.55, 6 }, { .85, .95, 2.1, 2.55, 1.45, 1.55, 6 },
          { -.915, -.885, 2.55, 7.1, 1.485, 1.515 }, { -.015, .015, 2.55, 7.1, 1.485, 1.515 }, { .885, .915, 2.55, 7.1, 1.485, 1.515 } } },
};
const std::vector<Hookup>& All() { return ALL; }
const Hookup* Of(Kind k) { for (const Hookup& h : ALL) if (h.kind == k) return &h; return nullptr; }
const Hookup* Of(const char* type) { for (const Hookup& h : ALL) if (!strcmp(h.type, type)) return &h; return nullptr; }
double Top(const Hookup& h, double mast) { return std::max(mast > 0 ? mast : MAST, h.mast[0][2] + .3); }
looks::Look Look(const Hookup& h, double mast) {
    looks::Look v = h.look;
    const double top = Top(h, mast);
    for (const auto& m : h.mast) if (m[1] > 0) {                   // a pipe, and the bent cap that keeps the rain out
        const double r = m[1] / 2;
        v.push_back({ m[0] - r, m[0] + r, m[2], top, FROM_WALL - r, FROM_WALL + r, 8 });
        v.push_back({ m[0] - r * 1.6, m[0] + r * 1.6, top, top + .1 + r, FROM_WALL - r, FROM_WALL + r + .1 });
    }
    return v;
}
}
