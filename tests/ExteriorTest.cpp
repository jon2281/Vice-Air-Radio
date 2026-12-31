#include "ExteriorAudio.hpp"
#include "parked_volume.hpp"
#include "spotify_dialogue.hpp"
#include <cassert>
#include <cstdio>
#include <limits>
#include <numbers>
using namespace fm;
using namespace fm::exterior;
// Pure synthetic input into the project's actual DSP. No device or music.
double response(double freq,SpatialParams sp) {
    SpatialDsp dsp; dsp.prepare(48000);
    double energy=0; int samples=0;
    for(int b=0;b<70;++b){
        int16_t pcm[960]{};
        for(int i=0;i<480;++i){
            double p=2*std::numbers::pi*freq*(480*b+i)/48000.;
            pcm[i*2]=pcm[i*2+1]=int16_t(24000*std::sin(p));
        }
        dsp.process(pcm,480,sp,[](size_t){return .5f;});
        for(auto s:pcm){
            assert(std::abs(int(s))<32767);
            if(b>=40){energy+=double(s)*s; ++samples;}
        }
    }
    return std::sqrt(energy/samples);
}
int main(){
    constexpr float eps=.0001f;
    const float old=SpotifySpeakerLevel::outside(false,.70f,35,0,1,1);
    const float current=level(old,trim(6));
    assert(std::abs(old-.455f)<eps && std::abs(current-.22804f)<eps);
    assert(std::abs(current*std::pow(10.f,.3f)-old)<eps && trim(-6)==1 && trim(0)==1);
    assert(level(.5f,1.f)==.5f && level(2.f,2.f)==1 && level(NAN,1.f)==0);
    float prior=1;
    for(int i=0;i<=2600;++i){
        float g=parked_spotify_gain(.01f*i,25,.7f,false);
        float gain=level(SpotifySpeakerLevel::outside(true,.7f,35,g,.65f,1.f),trim(6));
        float quiet=level(SpotifySpeakerLevel::outside(true,.7f,35,g,.65f,.25f),trim(6));
        assert(gain<=prior && gain>=0 && gain<=current+eps && std::abs(gain*.25f-quiet)<eps);
        if(i>=2500)assert(gain==0);
        prior=gain;
    }
    SpatialParams parked{true,0,1,.5f,.4f,0};
    auto closed=door(parked,.65f,35,.5f), opened=door(parked,1.f,35,.5f);
    assert(!door({},.65f,35,.5f).active && door(parked,1.f,0,.5f).muffle==.5f);
    assert(std::abs(closed.muffle-.5f)<eps && opened.muffle<closed.muffle);
    auto damaged=bounded({true,NAN,5.f,INFINITY,-2,2});
    assert(damaged.pan==0 && damaged.point==1 && damaged.muffle==0 && damaged.device==0 && damaged.room==1);
    const double dry=response(8000,{}), high=response(8000,closed), open=response(8000,opened);
    const double low=response(400,closed), lowDry=response(400,{});
    assert(high/dry<.4 && open>high*1.4 && low/lowDry>.70);
    std::printf("PASS exterior gain %.4f -> %.4f at +6 dB, 25 m falloff, single duck; closed 8 kHz %.1f dB, open %.1f dB, closed 400 Hz %.1f dB\n",
        old,current,20*std::log10(high/dry),20*std::log10(open/dry),20*std::log10(low/lowDry));
    assert(holdCustom(true,.74,4,4) && !holdCustom(true,.75,4,4) && !holdCustom(false,.03,4,4) && !holdCustom(true,.04,5,4));
    assert(speechHold(.6,false,15,3000)==.6 && speechHold(.6,true,100,3000)==.6 &&
           speechHold(.6,true,25,0)==.6 && speechHold(.6,true,25,3000)==3.);
    SpotifyDialogue d;
    auto step=[&](int request,bool speech){
        auto g=d.mix(true,.05,[&]{return request;},{120,600,900});
        d.remaining=speechHold(d.remaining,speech,d.requested,3000);
        return g;
    };
    for(int i=0;i<8;++i)step(25,true);
    for(int i=0;i<52;++i)assert(std::abs(step(-1,false)-.25f)<eps);
    for(int i=0;i<6;++i)step(25,true);
    for(int i=0;i<58;++i)assert(std::abs(step(-1,false)-.25f)<eps);
    for(int i=0;i<22;++i)step(-1,false);
    assert(!d.low());
    for(int i=0;i<6;++i)step(15,false);
    for(int i=0;i<31;++i)step(-1,false);
    assert(!d.low());
    std::puts("PASS same-car blank grace, speech gaps, call timing, recovery and invalid samples");
}
