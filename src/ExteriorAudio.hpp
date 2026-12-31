#pragma once
#include "spatial_dsp.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace fm::exterior {
inline float safe(float value,float low=0.f,float high=1.f) {
    return std::isfinite(value)?std::clamp(value,low,high):0.f;
}
// The game ring already contains music_boost. Counter only positive dB
// when the game decoder hands its samples over to the Windows device.
inline float trim(float boostDb) {
    return std::pow(10.f,-safe(boostDb,0.f,18.f)/20.f);
}
inline float level(float exterior,float inverseBoost) {
    return safe(exterior)*safe(inverseBoost);
}
// Speech-only hold as in Custom Radio 2.0.3. Keep the existing envelope's
// ordinary call/cutscene release, including a user's longer custom hold.
inline double speechHold(double normal,bool speech,int requested,int speechMs) {
    if(!speech || requested<0 || requested>=100)return normal;
    return (std::max)(normal,std::clamp(speechMs,0,10000)/1000.0);
}
inline bool holdCustom(bool sameVehicle,double blankSeconds,uint32_t last,uint32_t custom) {
    return sameVehicle && last==custom && blankSeconds>=0 && blankSeconds<0.75;
}
inline SpatialParams bounded(SpatialParams s) {
    if(!s.active)return {};
    s.pan=safe(s.pan,-1.f,1.f);
    s.point=safe(s.point);
    s.muffle=safe(s.muffle);
    s.device=safe(s.device);
    s.room=safe(s.room);
    return s;
}
// CabinDoors already handles level. A cracked door should also let a
// little treble through, without bypassing distance or head shadow.
inline SpatialParams door(SpatialParams s,float cabin,int strength,float body) {
    if(!s.active)return {};
    s=bounded(s);
    const float depth=std::clamp(strength,0,80)*.01f;
    if(depth>0.f && std::isfinite(cabin)) {
        const float open=safe((cabin-(1.f-depth))/depth);
        s.muffle=safe(s.muffle-.45f*safe(body)*open);
    }
    return s;
}
}
