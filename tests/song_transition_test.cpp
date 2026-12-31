// Private Vice Air preview. No audio files or device access.
#include "spotify_capture.hpp"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <limits>

namespace {
constexpr double goal = 0.16;
using Level = fm::SpotifyResumeLevel;
void pass(Level& s, double rms, unsigned n, bool stable = true, double peak = 0.) {
    s.observe(rms*rms, n, stable, goal, peak);
    for (unsigned i=0; i<n; ++i) s.next(rms>0.);
}
Level resume(double learned) {
    Level s;
    s.mean_square = (goal/learned)*(goal/learned);
    s.gain = learned;
    s.begin(true);
    return s;
}
}
int main() {
    int cases=0;
    double worst=0.;
    for (unsigned packets : {120u,240u,480u,960u,1920u}) {
        for (double learned : {2.5, 5.55, 8.0, 16.0}) {
            for (unsigned wait : {0u, 9500u, 9600u, 9650u, 12000u, 48000u, 144000u}) {
                for (bool mixed : {false,true}) {
                    auto s=resume(learned);
                    for (unsigned left=wait; left;) {
                        const unsigned n=(std::min)(left,packets);
                        pass(s,goal/learned,n);
                        left-=n;
                    }
                    assert(std::abs(s.gain-learned)<1e-6);
                    if (mixed) {
                        for (int q=0; q<5; ++q) pass(s,1.,packets,false,1.6);
                        assert(std::abs(s.gain-learned)<1e-6);
                    }
                    for (int i=0; i<30; ++i) {
                        pass(s, goal, packets, true, 0.56);
                        worst=(std::max)(worst,s.output_gain);
                        assert(s.output_gain<=1.0001 && s.output_gain>=0.9999);
                    }
                    assert(std::abs(s.gain-1.)<0.0001);
                    ++cases;
                }
            }
        }
    }
    std::printf("PASS %d quiet-tail / loud-song transitions, max gain %.3fx, 2.5-40 ms packets\n",cases,worst);
    auto s=resume(16.);
    for(int i=0; i<50; ++i) pass(s,0.01,480,true,0.033);
    assert(s.position==Level::ramp_frames && std::abs(s.gain-16.)<1e-6);
    // A single 0.9 sample among 959 quiet samples is physically
    // realizable, unlike a packet with 0.01 RMS and the same peak.
    const double click=std::sqrt((0.9*0.9 + 959*0.01*0.01)/960.);
    pass(s,click,480,true,0.90);
    assert(s.output_gain*0.90<=1.0001 && s.output_gain>=1.);
    assert(s.gain>15.98 && s.gain<=16.);
    pass(s,0.01,480,true,0.033);
    assert(s.output_gain>15.98 && s.surge_frames==0);
    pass(s,0.015,480,true,0.36);
    assert(s.output_gain*0.36<=1.0001 && s.gain>15.97);
    pass(s,0.01,480,true,0.033);
    assert(s.output_gain>15.97);
    // Silence or an uncertain mixer breaks a surge streak.
    for (int trial=0;trial<3;++trial) {
        auto z=resume(16.);
        z.position=Level::ramp_frames;
        pass(z,goal,480,true,0.4);
        assert(z.output_gain<=1.0001 && z.surge_frames==480);
        if(trial==0) pass(z,0.,480);
        if(trial==1) pass(z,goal,480,false);
        if(trial==2) z.begin(true);
        assert(z.surge_frames==0 && z.gain>15.);
    }
    const auto last=s.gain;
    s.observe(0.1,480,true,goal,std::numeric_limits<double>::infinity());
    s.observe(NAN,480,true,goal,1.);
    s.observe(1.,0,true,goal,1.);
    assert(last==s.gain);
    // No new cut for a short, ordinary +4 dB accent on a settled song.
    s=resume(3.);
    for (int i=0; i<100; ++i) pass(s,goal/3.,480,true,0.18);
    pass(s,goal*1.6/3.,480,true,0.26);
    assert(s.gain>2.995 && s.gain<=3.001);
    // A full-level track at unity should keep its natural dynamics.
    s=resume(1.);
    pass(s,goal,480,true,0.99);
    assert(s.gain==1.);
    s.begin(false);
    assert(s.gain==1. && s.position==0 && s.inherited==1.);
    std::puts("PASS single real peak, no prolonged volume dip, surge reset, invalid input, normal accent, same source and app change");
}
