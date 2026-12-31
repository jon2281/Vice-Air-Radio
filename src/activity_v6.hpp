// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <windows.h>
#include <vise_game.hpp>
#include <cstdint>
#include <cstddef>
#include <cstring>
#include <cmath>
#include <optional>
#include "local_bulletins.hpp"

namespace fm::presence::v6 {
namespace N = vise::natives;
using Invoker = vise::game::NativeInvoker;
using Handle = vise::NativeHandle;

// Optional companion-created sidecar. Never append to, resize or reinterpret the v5 map.
struct Activity {
    LONG seq = 0;
    DWORD pid = 0;
    uint64_t tick = 0;
    uint32_t version = 0x36534156;
    int32_t stars = -1, pursuit = -1, health = -1, transport = 0;
    int32_t hour = -1, weather = 0, actor = 0;
};
static_assert(sizeof(Activity)==48 && offsetof(Activity,pid)==4 && offsetof(Activity,tick)==8 &&
              offsetof(Activity,version)==16 && offsetof(Activity,stars)==20 && offsetof(Activity,pursuit)==24 &&
              offsetof(Activity,health)==28 && offsetof(Activity,transport)==32 && offsetof(Activity,hour)==36 &&
              offsetof(Activity,weather)==40 && offsetof(Activity,actor)==44);

// v7 is optional and uses the same sample timestamp as both existing maps.
struct Motion {
    LONG seq = 0;
    DWORD pid = 0;
    uint64_t tick = 0;
    uint32_t version = 0x37534156;
    int32_t speedCms = -1, transport = 0, actor = 0;
};
static_assert(sizeof(Motion)==32 && offsetof(Motion,pid)==4 && offsetof(Motion,tick)==8 &&
              offsetof(Motion,version)==16 && offsetof(Motion,speedCms)==20 &&
              offsetof(Motion,transport)==24 && offsetof(Motion,actor)==28);

// Match VISE's typed argument packing and explicitly reject empty or short returns.
// An absent native must not look like zero health, no wanted stars or midnight.
template<typename T, typename... Args>
inline std::optional<T> read(const Invoker& inv, uint64_t native, const Args&... args) noexcept {
    vise::NativeCall call{};
    if (!(Invoker::push_arg(call,args) && ...) || !inv.call_raw(native,call)) return {};
    constexpr auto slots = std::is_same_v<T,Handle> ? 2u : 1u;
    if (call.ctx.return_count < slots) return {};
    return Invoker::read_return<T>(call);
}

inline int32_t weather(const Invoker& inv) noexcept {
    using W = vise::game::World;
    const auto state = W(inv).weather_state();
    if (!state) return 0;
    // Reuse the local DJ's policy for unsettled blends. No hashes leave the plugin.
    switch (fm::dj::stable_weather(state->prev_hash, state->next_hash, state->blend)) {
        case W::kWeatherSun: return 1;
        case W::kWeatherRain: return 3;
        case W::kWeatherThunder: return 4;
        case W::kWeatherFog: return 5;
        case W::kWeatherSnow: return 6;
        default: return 0;
    }
}

inline int32_t transport(const Invoker& inv, Handle ped, Motion* motion) noexcept {
    const auto vehicle = read<Handle>(inv, N::PED::GET_VEHICLE_PED_IS_USING, ped, false);
    if (!vehicle) return 0;
    if (!vehicle->valid()) return read<bool>(inv, N::PED::IS_PED_ON_FOOT, ped).value_or(false) ? 1 : 0;
    if (*vehicle==ped || !read<bool>(inv, N::ENTITY::DOES_ENTITY_EXIST, *vehicle).value_or(false)) return 0;
    if (motion) {
        // VISE reports scalar speed in m/s. Never derive speed from position.
        const auto speed = read<float>(inv, N::ENTITY::GET_ENTITY_SPEED, *vehicle);
        if (speed && std::isfinite(*speed) && *speed>=0.f && *speed<=500.f)
            motion->speedCms = static_cast<int32_t>(std::lround(double(*speed)*100.0));
    }
    // Entity::model_hash() returns a 64-bit CModelInfo key.
    const auto model = read<uint64_t>(inv, N::ENTITY::GET_ENTITY_MODEL, *vehicle).value_or(0);
    if (model) {
        auto is = [&](uint64_t native) { return read<bool>(inv, native, model).value_or(false); };
        if (is(N::VEHICLE::IS_THIS_MODEL_A_CAR)) return 3;
        if (is(N::VEHICLE::IS_THIS_MODEL_A_BIKE) || is(N::VEHICLE::IS_THIS_MODEL_A_BICYCLE)) return 4;
        if (is(N::VEHICLE::IS_THIS_MODEL_A_BOAT)) return 5;
        if (is(N::VEHICLE::IS_THIS_MODEL_A_HELI)) return 8;
        if (is(N::VEHICLE::IS_THIS_MODEL_A_PLANE)) return 7;
    }
    return 2;
}

inline void collect(Activity& a, const Invoker& inv, Handle ped, uint32_t lead, Motion* motion) noexcept {
    if ((lead!=1 && lead!=2) || !ped.valid() ||
        read<bool>(inv,N::PLAYER::_GET_PLAYER_CHARACTER_SWAP_ACTIVE).value_or(true)) return;
    a.actor = int32_t(lead);
    // VISE expects the ped handle (two slots), not a player index.
    const auto stars = read<int32_t>(inv,N::PLAYER::GET_PLAYER_WANTED_LEVEL,ped);
    if (stars && *stars>=0 && *stars<=vise::game::kMaxWantedLevel) {
        a.stars = *stars;
        if (!a.stars) a.pursuit = 0;
        else if (const auto n = read<int32_t>(inv,N::LAW::_GET_NUM_LAW_PURSUERS,ped);
                 n && *n>=0 && *n<=1024) a.pursuit = *n>0 ? 1 : 0;
    }
    const auto hp = read<int32_t>(inv,N::ENTITY::GET_ENTITY_HEALTH,ped);
    const auto max = read<int32_t>(inv,N::ENTITY::GET_ENTITY_MAX_HEALTH,ped);
    if (hp && max && *max>0 && *hp>=0 && *hp<=*max)
        a.health = int32_t(int64_t(*hp)*100 / *max);
    const int32_t kind = transport(inv,ped,motion);
    a.transport = kind>=7 ? 6 : kind; // v6 keeps its original generic aircraft value.
    if (motion) {
        motion->actor = a.actor;
        motion->transport = kind;
    }
    const auto hour = read<int32_t>(inv,N::CLOCK::GET_CLOCK_HOURS);
    if (hour && *hour>=0 && *hour<=23) a.hour = *hour;
    a.weather = weather(inv);
}

template<typename T> inline void commit(T* dest, const T& frame) noexcept {
    if (!(InterlockedIncrement(&dest->seq)&1)) InterlockedIncrement(&dest->seq);
    memcpy(&dest->pid,&frame.pid,sizeof(T)-sizeof(LONG));
    InterlockedIncrement(&dest->seq);
}

inline void publish(const Invoker& inv, Handle ped, uint32_t lead, DWORD pid, uint64_t tick) noexcept {
    wchar_t key[72]{};
    swprintf_s(key,L"Local\\ViceAirPresence6-%lu",pid);
    HANDLE map = OpenFileMappingW(FILE_MAP_WRITE,FALSE,key);
    if (!map) return; // No v6 reader, no extra game queries.
    auto* dest = static_cast<Activity*>(MapViewOfFile(map,FILE_MAP_WRITE,0,0,sizeof(Activity)));
    if (dest) {
        Activity a{};
        a.pid=pid;
        a.tick=tick;
        swprintf_s(key,L"Local\\ViceAirPresence7-%lu",pid);
        HANDLE motionMap = OpenFileMappingW(FILE_MAP_WRITE,FALSE,key);
        auto* target = motionMap ? static_cast<Motion*>(MapViewOfFile(motionMap,FILE_MAP_WRITE,0,0,sizeof(Motion))) : nullptr;
        Motion motion{};
        motion.pid=pid;
        motion.tick=tick;
        collect(a,inv,ped,lead,target ? &motion : nullptr);
        if (target) {
            commit(target,motion);
            UnmapViewOfFile(target);
        }
        if (motionMap) CloseHandle(motionMap);
        commit(dest,a);
        UnmapViewOfFile(dest);
    }
    CloseHandle(map);
}
}
