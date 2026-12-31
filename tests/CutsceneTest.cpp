#include "Cutscene.hpp"
#include <cassert>
#include <cstdio>

int main(){
    viceair::Cutscene gate;
    int polls=0;
    auto sample=[&](uint64_t t,std::optional<bool> scene){
        return gate.sample(t,[&]{++polls;return scene;});
    };
    assert(!sample(10,std::nullopt) && gate.allow(true));
    assert(!sample(50,false) && gate.allow(true));
    assert(sample(90,true) && !gate.allow(true));
    assert(sample(100,false) && polls==3);
    assert(sample(180,false) && sample(640,false));
    assert(sample(680,true) && sample(1290,false));
    assert(!sample(1340,false) && gate.allow(true) && !gate.allow(false));
    assert(sample(1380,true) && sample(2200,std::nullopt) && !gate.allow(true));
    assert(!sample(4000,std::nullopt) && gate.allow(true));
    assert(!sample(4100,false));
    for(unsigned choices=0;choices<64;choices++){
        const bool manual=choices&1, menu=choices&2, call=choices&4;
        const bool tuned=choices&8, focused=choices&16, enabled=choices&32;
        const bool ready=enabled && tuned && !manual && !menu && !call && focused;
        const uint64_t start=6000+choices*2000;
        assert(sample(start,true) && !gate.allow(ready));
        assert(sample(start+200,false) && !gate.allow(ready));
        assert(!sample(start+800,false) && gate.allow(ready)==ready);
    }
    puts("PASS: scene edges, camera gaps, unavailable signal, and 64 manual, menu, call, focus and tuning combinations");
}
