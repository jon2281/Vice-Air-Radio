#include "../src/live_reserve.hpp"
#include <cassert>
#include <algorithm>
#include <cstdio>
using namespace fm;
struct Stats { int starts=0, gaps=0, lost=0; };
// 10 ms source packets, 5 ms game requests. A late worker delivers its
// backlog in order. Do not invent or discard samples to conceal a gap.
static Stats run(bool hotfix, int cap_ms, int late_ms) {
    constexpr int ms=48, tick=5*ms;
    const int capacity=cap_ms*ms;
    int arrived=0, played=0, fill=0, read=0;
    Stats result{};
    bool starting=true, began=false;
    for(int t=0;t<60000;t+=5){
        if(t%10==0 && (t%3000>=late_ms || t<3000)) arrived=t*ms;
        const int ready=arrived-read;
        const int request=std::min(capacity-fill,120*ms);
        const bool low=fill<capacity/3;
        int take=0;
        if(request>0){
            if(hotfix){
                const auto plan=live_read(starting,false,false,low,ready,fill,request);
                starting=plan.priming;
                result.gaps+=plan.depleted;
                take=int(plan.frames);
            }else{
                if(!starting && low && ready<=50*ms){starting=true; ++result.gaps;}
                if(starting && ready>=300*ms)starting=false;
                if(!starting)take=std::clamp(ready-(low?50:300)*ms,0,request);
            }
        }
        if (!began && take>0) {began=true;result.starts=t;}
        assert(take>=0 && take<=request && take<=ready);
        fill+=take;
        read+=take;
        if (began) {
            if(fill<tick)result.lost+=tick-fill;
            played+=std::min(fill,tick);
            fill=std::max(0,fill-tick);
        }
        assert(read==played+fill && read<=arrived);
    }
    return result;
}
int main(){
    assert(live_read(true,false,false,true,419*48,0,480).priming);
    assert(!live_read(true,false,false,true,420*48,0,480).priming);
    assert(live_read(true,true,false,true,96,0,480).frames==96);
    assert(live_read(false,false,false,true,48,20,480).frames==48);
    assert(!live_read(false,false,false,true,0,960,480).priming);
    assert(live_read(false,false,false,true,0,0,480).depleted);
    assert(!live_read(true,false,false,true,0,0,480).depleted);
    assert(live_read(false,false,true,true,48000,0,480).frames==0);
    assert(!live_read(false,false,true,true,0,0,480).depleted);
    for(int capacity: {60,120,300,600,1200}){
        for(int delay: {0,50,130,200,275}){
            const auto cur=run(true,capacity,delay);
            assert(cur.starts==420 && cur.gaps==0 && cur.lost==0);
        }
    }
    auto before=run(false,120,275),after=run(true,120,275);
    assert(before.gaps>0 && before.lost>0);
    std::printf("PASS 25 simulated 60 s live feeds, 275 ms burst (120 ms capacity): R5 %d refills, %.1f ms missed, R5.1 %d refills, %.1f ms missed\n",
        before.gaps,before.lost/48.,after.gaps,after.lost/48.);
    assert(run(true,120,800).gaps>0);
}
