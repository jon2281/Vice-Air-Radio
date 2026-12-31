#include "src/capture_rate.hpp"
#include <cassert>
#include <cstdio>
int main(){
    fm::CaptureRate s;
    auto run=[&](unsigned samples, unsigned packets, double base, double period=.01){
        unsigned changes=0;
        for(unsigned i=0; i<packets; ++i)
            changes+=s.add(samples, base+i*period);
        return changes;
    };
    assert(run(480,1000,0)==0 && s.rate==48000);
    s.gap();
    assert(run(441,550,10)==0 && s.rate==48000);
    assert(run(441,450,15.5)==1 && s.rate==44100);
    assert(run(441,1000,20.5)==0 && s.rate==44100);
    assert(run(480,1000,32)==1 && s.rate==48000);
    assert(run(403,1300,42)==0 && s.rate==48000);

    // No agreement across an explicit discontinuity, a long pause or a clock restart.
    s = {};
    assert(run(441,450,0)==0);
    s.gap();
    assert(run(441,450,4.5)==0);
    assert(run(441,450,10)==0);
    assert(run(441,450,0)==0);
    assert(run(441,450,4.5)==1 && s.rate==44100);
    s.gap();
    assert(run(441,900,9)==0 && s.rate==44100);

    // Two slow windows of 480-frame packets can mimic 44.1 kHz during a stall.
    s = {};
    const double slow = 480.0 / 44100;
    assert(run(480,800,0,slow)==0 && s.measured==44100 && s.rate==48000);
    assert(run(480,1000,800*slow)==0 && s.rate==48000);
    s.gap();
    assert(run(480,1300,20,480.0/45000)==0 && s.rate==48000);

    // Genuine 44.1 kHz with a different packet duration still settles.
    s.gap();
    assert(run(882,450,35,.02)==0 && s.rate==48000);
    assert(run(882,200,44,.02)==1 && s.rate==44100);
    std::puts("PASS capture-rate transitions, pauses, discontinuities, slow deliveries and alternate packet sizes");
}
