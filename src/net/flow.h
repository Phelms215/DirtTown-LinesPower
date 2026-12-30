// What flows through a net of joined places: current through wires, water or gas through pipes. Each link lets through so
// much per unit of difference between its ends; sources push, users draw. Power, water and gas all stand on this.
#pragma once
#include <utility>
#include <vector>
namespace net {
struct Flow {
    std::vector<std::vector<std::pair<int, double>>> beside;         // for each place: who it joins, and how well
    std::vector<double> own, push;                                 // drawn per unit of level; pushed in
    explicit Flow(size_t places) : beside(places), own(places), push(places) {}
    void Link(int a, int b, double g);
    std::vector<int> Reach(const std::vector<int>& from) const;    // everything that hangs together with these
    std::vector<double> Solve(const std::vector<int>& places);     // the level at each place, 0 at the others. Uses the net up
};
}
