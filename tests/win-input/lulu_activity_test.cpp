#include "../../windows/src/LuluActivity.hpp"
#include <cassert>
#include <cstdio>

int main() {
    LuluActivity a;
    auto tick = [&](double now, unsigned stamp, bool paused=false, bool mouse=false, bool exact=false) {
        return a.tick(now,stamp,1,paused,mouse,exact);
    };
    assert(!tick(0,12));
    assert(!tick(.1,13));
    assert(tick(.17,13));
    assert(!tick(.3,13));
    assert(!tick(.5,14));
    assert(!tick(.55,14,false,false,true));
    assert(!tick(.65,14));
    assert(!tick(.8,15,false,true));
    assert(!tick(.9,15));
    assert(!tick(1.,16));
    assert(!tick(1.1,17,true));
    assert(!tick(1.16,18));
    assert(!tick(1.4,18));
    assert(!a.tick(1.5,19,230,false,false,false));
    assert(!tick(1.6,19));
    assert(!tick(1.7,20));
    assert(tick(1.78,20));
    std::puts("Lulu activity checks passed");
}
