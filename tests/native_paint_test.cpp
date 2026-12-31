// Offline state-machine tests. No game, graphics device or live native calls.
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <iostream>
#include <optional>
#include <tuple>
#include <type_traits>
#include "vice_home_paint.hpp"

namespace {
namespace n = vise::natives;
using Handle = vise::NativeHandle;
constexpr Handle ped{1,2}, phone{3,4}, other{3,5};
constexpr uint32_t model = 730, texture = 0x98765432u;
constexpr uint64_t picture = 0x12345678ABCDEF01ull;
constexpr int original = 15, mine = 26, competing = 32;

struct Mock {
    // Right hand holds an unrelated object. Low halves of both handles match.
    Handle right = other, left = phone;
    std::optional<bool> exists = true;
    bool drawFails = false, deferRestore = false, deferAttach = false;
    mutable bool failResetOnce = false;
    mutable int target = 0, screen = original;
    mutable unsigned allocs = 0, draws = 0, binds = 0, restores = 0, frees = 0;

    template<typename R, typename... Args>
    std::optional<R> try_call(uint64_t hash, Args... args) const {
        const auto a = std::tuple{args...};
        if constexpr (sizeof...(args) == 0) {
            assert(hash == n::HUD::GET_DEFAULT_SCRIPT_RENDERTARGET_RENDER_ID);
            return 0;
        } else if constexpr (std::is_same_v<R,Handle>) {
            assert(std::get<0>(a) == ped);
            if (hash == n::ENTITY::_GET_ENTITY_ATTACHED_TO_PED_RIGHT_HAND) return right;
            assert(hash == n::ENTITY::_GET_ENTITY_ATTACHED_TO_PED_LEFT_HAND);
            return left;
        } else if constexpr (std::is_same_v<R,bool>) {
            assert(hash == n::ENTITY::DOES_ENTITY_EXIST && std::get<0>(a) == phone);
            return exists;
        } else if constexpr (sizeof...(args) == 1) {
            const auto h = std::get<0>(a);
            if (hash == n::MOBILE::_GET_MOBILE_PHONE_MODEL_FOR_PED) {
                assert(h == ped);
                return model;
            }
            assert(hash == n::ENTITY::GET_ENTITY_MODEL && (h == phone || h == other));
            return h == phone ? model : model + 1;
        } else if constexpr (sizeof...(args) == 4) {
            assert(hash == n::GRAPHICS::_ALLOCATE_RENDER_TARGET);
            assert((a == std::tuple{690,1206,28,false}));
            assert(allocs == frees);
            ++allocs;
            return mine;
        } else {
            assert(std::get<0>(a) == phone && std::get<1>(a) == 0);
            if constexpr (sizeof...(args) == 2) {
                assert(hash == n::HUD::_GET_ENTITY_RENDER_TARGET_ID);
                return screen;
            } else {
                assert(hash == n::GRAPHICS::_UPDATE_RENDER_TARGET_ON_ENTITY);
                assert(target == 0 && screen != competing);
                const auto id = std::get<2>(a);
                if (id == mine) {
                    assert(draws >= 3 && screen == original);
                    ++binds;
                    if (!deferAttach) screen = mine;
                } else {
                    assert(id == original);
                    ++restores;
                    if (!deferRestore) screen = original;
                }
                return 1;
            }
        }
    }

    mutable int order=4;
    mutable bool defaultTarget=false,orderFails=false;
    template<typename... Args>
    bool invoke_void(uint64_t hash, Args... args) const {
        const auto a=std::tuple{args...};
        if constexpr (sizeof...(args)==1){
            int value=std::get<0>(a);
            if(hash==n::HUD::SET_TEXT_RENDER_ID){
                assert(value==0 || value==original);
                if(value==0 && failResetOnce){failResetOnce=false;return false;}
                target=value;return true;
            }
            assert(hash==n::GRAPHICS::SET_SCRIPT_GFX_DRAW_ORDER && target==original);
            if(value==5 && orderFails)return false;
            assert(value==5 || value==4);
            order=value;return true;
        }else{
            assert(hash==n::GRAPHICS::_DRAW_SCRIPT_SPRITE_WITH_UV && order==5 && target==original);
            assert(std::get<0>(a)==picture && std::get<1>(a)!=0);
            const auto x=std::get<2>(a),y=std::get<3>(a),w=std::get<4>(a),h=std::get<5>(a);
            // The real focus stack starts at 480 out of 744, on the right.
            assert((x-w*.5f)*864.f>=59.9f && (x+w*.5f)*864.f<540.f);
            assert((y-h*.5f)*1536.f>320 && (y+h*.5f)*1536.f<404);
            assert(std::get<13>(a)>0.64f && std::get<13>(a)<0.645f);
            assert(std::get<14>(a)==1.f);
            ++draws;return !drawFails;
        }
    }
};
}
int main(){
    using namespace vicehome;
    using Result=NativePaint::Result;
    Geometry g{864,1536,{60,10,250,84},15,false};
    assert(g.exact());
    LiveFrames f;f.active=1;f.bound=true;f.alias=700;
    f.pages[1].owned=picture;f.pages[0].owned=77;f.pages[0].pending=true;
    Mock m;NativePaint p;
    auto paint=[&](bool ok=true){return p.paint(m,ped,f,g,ok,1,0);};
    assert(paint()==Result::inactive && !m.draws);
    f.pages[0].refused=1;assert(paint()==Result::inactive);
    f.pages[0].refused=2;
    g.offset=true;assert(paint()==Result::unknownLayout);g.offset=false;
    assert(paint(false)==Result::inactive);
    m.left=other;assert(paint()==Result::unavailable);
    m.left=phone;m.screen=0;assert(paint()==Result::unavailable);
    m.screen=original;assert(paint()==Result::unavailable);
    assert(paint()==Result::submitted && m.draws==1 && !m.target && m.order==4);
    m.screen=competing;assert(paint()==Result::unavailable && m.draws==1);
    assert(paint(false)==Result::inactive);
    m.screen=original;assert(paint()==Result::unavailable);
    m.failResetOnce=true;assert(paint()==Result::stopped && !m.target && m.order==4);
    assert(paint()==Result::stopped);
    for(int i=0;i<2;++i){
        p={};m={};
        m.orderFails=i==0;m.drawFails=i==1;
        assert(paint()==Result::unavailable);
        assert(paint()==Result::stopped && !m.target && m.order==4);
        assert(!m.allocs && !m.frees && !m.binds && !m.restores);
        assert(m.draws==unsigned(i));
    }
    std::puts("PASS native-only refresh: same device, positive target, 2 busy reports, source crop, call gate and error unwind");
}
