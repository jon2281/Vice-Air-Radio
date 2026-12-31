#include "../src/local_bulletins.hpp"
#include <cassert>
#include <cstdio>
using namespace fm::dj;
int main(){
    assert(stable_weather(1,2,0.5f)==0 && stable_weather(1,2,.1f)==1 && stable_weather(1,2,.9f)==2);
    LocalDesk d;
    Observation a;
    auto advance=[&](int secs){for(int i=0;i<secs*4;++i)d.advance(.25);};
    advance(6); d.observe(a);d.observe(a);assert(!d.report(1));
    a.hour=7;a.stars=0;a.area=Area::city;
    d.observe(a);assert(!d.report(1));d.observe(a);assert(d.report(1)==15);
    advance(6); a.stars=4;d.observe(a);d.observe(a);assert(d.report(1)==0);
    assert(d.studio_joke()>=45);
    advance(54);assert(d.report(1)==24);
    a.stars=0;d.observe(a);assert(!d.clear_pending);d.observe(a);assert(d.clear_pending);advance(60);
    assert(d.report(1)==25);assert(!d.clear_pending);
    d.reset();a.hour=23;a.sky=Sky::sun;
    advance(10);d.observe(a);d.observe(a);assert(d.report(1)==18);
    advance(62);a.sky=Sky::rain;d.observe(a);d.observe(a);assert(d.report(1)==19);
    advance(62);a.sky=Sky::sun;d.observe(a);d.observe(a);assert(d.report(1)==26);
    d.reset();advance(5);a.stars=2;d.observe(a);d.observe(a);
    d.lose_contact();a.stars=0;d.observe(a);d.observe(a);assert(!d.clear_pending);
    a.stars=1;d.observe(a);d.observe(a);a.stars=0;d.observe(a);d.observe(a);
    assert(d.studio_joke()==78);assert(!d.clear_pending);
    assert(!studio_random(73) && !studio_random(44) && !studio_random(27) && studio_random(55));
    std::puts("PASS time, weather, pursuit, cooldown, lost contact and conditional lines");
}
