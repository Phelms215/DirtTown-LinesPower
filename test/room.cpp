#include "../src/line/room.h"
#include "check.h"
#include <cmath>
#define CHECK(x) Check(#x, x)
int main() {
    using room::Box;
    const double me[3] = { 10, 30, 5 };
    Box over{ { 10, 33, 5 }, { .25, .25, 3 }, { 1, 0, 0 }, { 0, 1, 0 }, { 0, 0, 1 } };
    CHECK(std::fabs(room::Left(me, over) - (33 - .25 - 31.6 - .3)) < 1e-6);
    over.at[1] = 31.9; CHECK(room::Left(me, over) < .1);
    over.at[0] = 12; CHECK(std::fabs(room::Left(me, over) - (2 - .25 - .3)) < .01);                  // it goes by beside them
    over.at[0] = 10; over.at[1] = 30.2; CHECK(room::Left(me, over) > .1);                            // at their feet the bucket is in between
    const float a = std::sqrt(.5f);                                                                  // a boom that comes up over them at 45 degrees
    Box slant{ { 10, 33, 5 }, { .25, .25, 6 }, { 1, 0, 0 }, { 0, a, -a }, { 0, a, a } };
    const double l = room::Left(me, slant); CHECK(l > .3 && l < .6);
    slant.at[2] = 7; CHECK(room::Left(me, slant) < 0);
    return Done();
}
