// Work for a company: what a contract has standing on its site, laid out once when it is signed, and what contracts count
#pragma once
#include <cstdint>
#include <string>
#include <vector>

struct EconomyPiece;
namespace jobs {
constexpr const char* METRICS[] = { "poles", "line_m", "transformers", "powered", "kw", "broken" };
struct Laying {                                                    // a piece that is on its way: a machine takes a moment before it can be set right
    std::string contract, type;
    int id = 0, ends[2] = {};
    double at[3] = {}, yaw = 0;
    bool damaged = false, off = false;
    uint32_t tag = 0;                                              // its number once it is on the map
    bool done = false;
    uintptr_t m = 0;
};
struct Place { double x = 0, z = 0, x2 = 0, z2 = 0; bool line = false; };      // of the last contract's site: here a pole has to stand, or a line has to run from here to there
void Open(std::vector<Laying> was, std::vector<Place> places);
const std::vector<Laying>& Keep();
const std::vector<Place>& Places();
int Lay(uintptr_t site, const char* contract, const EconomyPiece* pieces, int count, char* why, int n);
void Tick();
}
