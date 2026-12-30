// What a substation is put together from. The power comes from off the map at a source, goes at 138 kV over towers, through breakers and
// disconnect switches, and a big transformer makes it the 12 kV of the street's poles. No calls into the game.
#pragma once
#include <cstdint>
#include <string>

namespace station {
enum Role { SOURCE, OPENS, JOINT, STEP, HOUSE };                   // OPENS: a switch between its two sides. STEP: high on side a, the street's on side b
struct Piece {
    const char *item, *title, *said;                               // said: within a sentence, at its start
    Role role;
    bool two;                                                      // it has a side b, to +z of it. Side a is to -z
    double kg;
};
inline constexpr Piece PIECES[] = {
    { "lp_hv_source", "Off-map power source", "The off-map power source", SOURCE, false, 1500 },
    { "lp_hv_switch", "Disconnect switch", "The disconnect switch", OPENS, true, 900 },
    { "lp_hv_breaker", "Circuit breaker", "The circuit breaker", OPENS, true, 1800 },
    { "lp_hv_transformer", "Substation transformer", "The substation transformer", STEP, true, 2900 },
    { "lp_hv_frame", "Dead-end frame", "The dead-end frame", JOINT, false, 2200 },
    { "lp_hv_bus", "Bus stand", "The bus stand", JOINT, true, 520 },
    { "lp_hv_house", "Control house", "The control house", HOUSE, false, 2800 },
};
inline const Piece* Of(const std::string& item) { for (const Piece& p : PIECES) if (item == p.item) return &p; return nullptr; }
constexpr uint32_t BACK = 0x80000000;                              // with a piece's number: its side b, as a place of the grid
}
