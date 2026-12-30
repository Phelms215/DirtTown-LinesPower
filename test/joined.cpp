#include "../src/net/joined.h"
#include "check.h"
#define CHECK(x) Check(#x, x)
using namespace joined;
int main() {
    // a row of three, the middle one new and half a metre off; and somebody's own line elsewhere, which is nobody's business here
    std::vector<Post> p{ { 1, 0, 0 }, { 2, .5, 21 }, { 3, 0, 42 }, { 8, 200, 0 }, { 9, 200, 30 } };
    std::vector<Link> l{ { 2, 1 }, { 8, 9 } };
    CHECK(Stands(p, 0, 21)); CHECK(!Stands(p, 0, 60));
    CHECK(Runs(p, l, 0, 0, 0, 21)); CHECK(Runs(p, l, 0, 21, 0, 0));
    CHECK(!Runs(p, l, 0, 21, 0, 42));
    l.push_back({ 2, 3 }); CHECK(Runs(p, l, 0, 21, 0, 42));
    // over one more pole than there was
    l = { { 1, 4 }, { 4, 3 } }; p.push_back({ 4, 9, 20 }); CHECK(Runs(p, l, 0, 0, 0, 42));
    p.pop_back(); CHECK(!Runs(p, l, 0, 0, 0, 42));                 // that pole has come down
    CHECK(!Runs({}, l, 0, 0, 0, 42));
    return Done();
}
