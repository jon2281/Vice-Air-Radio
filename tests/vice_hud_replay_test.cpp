// Offline presentation check. No VISE process, windows, renderer hooks or audio.
// Only the viewport discovery is substituted. Use the production state handoff,
// label layout, frame upload and draw request all the way to a recording bridge.
#include "overlay.hpp"
#include <windows.h>
#include <cassert>
#include <array>
#include <set>
#include <string>
static const auto fakeView=reinterpret_cast<HWND>(static_cast<UINT_PTR>(7));
static BOOL testWindow(WNDENUMPROC,LPARAM out){
    *reinterpret_cast<HWND*>(out)=fakeView;
    return TRUE;
}
static BOOL testArea(HWND w,RECT* rc){
    assert(w==fakeView);
    *rc={0,0,2560,1440};
    return TRUE;
}
#define EnumWindows testWindow
#define GetClientRect testArea
#include "../src/overlay.cpp"
#undef GetClientRect
#undef EnumWindows
namespace fm {
// overlay_start must never run here. The harness doesn't install fonts.
std::wstring vise_scripts_folder(){assert(false);return {};}
}

namespace {
struct Receiver {
    struct Slot {uint32_t edge=0;int pixel=-1;};
    std::array<Slot,16> slots{};
    std::set<std::string> text;
    uint32_t width=2560,height=1440;
    int shown=-1,frames=0,uploads=0,alive=0,peak=0;
    bool refuse=false;
    static Receiver& self(void* p){return *static_cast<Receiver*>(p);}
    fm::UiBridge bridge(){
        fm::UiBridge b{};
        b.size=sizeof b;b.ctx=this;
        b.get_viewport_size=[](void* c,float* x,float* y){*x=float(self(c).width);*y=float(self(c).height);};
        b.draw_rect=[](void*,float,float,float,float,float,float,float,float,float){};
        b.draw_text=[](void* c,float,float,const char* t,float,float,float,float a){
            if(a>0.f)self(c).text.insert(t);
        };
        b.create_canvas=[](void* c,uint32_t w,uint32_t h)->uint32_t{
            auto& s=self(c);
            assert(w==h && w>0 && w<=512);
            for(uint32_t i=0;i<s.slots.size();++i)if(!s.slots[i].edge){
                s.slots[i]={w,-1};s.alive++;s.peak=std::max(s.peak,s.alive);
                return i+1;
            }
            return 0;
        };
        b.update_canvas=[](void* c,uint32_t id,const uint8_t* pixels,size_t n,uint32_t stride){
            auto& s=self(c);auto& dest=s.slots.at(id-1);
            assert(dest.edge && pixels && n==stride*dest.edge && stride==dest.edge*4);
            dest.pixel=int(pixels[0]);++s.uploads;
            return 1;
        };
        b.draw_canvas=[](void* c,uint32_t id,float x,float y,float w,float h,float,float,float,float a){
            auto& s=self(c);
            assert(w>0 && h>0 && x>=0 && y>=0 && x+w<=s.width && y+h<=s.height && a>0);
            if(s.refuse)return 0;
            assert(s.shown==-1);
            s.shown=s.slots.at(id-1).pixel;
            return 1;
        };
        b.destroy_canvas=[](void* c,uint32_t id){
            auto& s=self(c);auto& slot=s.slots.at(id-1);
            assert(slot.edge);slot={};--s.alive;
        };
        return b;
    }
    void frame(fm::OverlayState& data,const fm::UiBridge& b,int expected){
        text.clear();shown=-1;
        data.np_ms=GetTickCount64();
        fm::overlay_update(data);
        g_bridge_game=nullptr; // discovery uses only the synthetic viewport
        assert(bridge_draw(&b));
        assert(shown==expected);
        assert(text.count(data.np_title)==1 && text.count(data.np_artist)==1);
        ++frames;
    }
};
}
int main(){
    _set_error_mode(_OUT_TO_STDERR);
    SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);
    Receiver recorder;
    const auto b=recorder.bridge();
    fm::OverlayState state;
    state.game_w=3840;state.game_h=2160;
    state.wheel_open=true;state.np_wheel_live=true;
    state.wheel_fade.begin(GetTickCount64()-400);
    state.controls_title="CUSTOM RADIO CONTROLS";
    state.controls.push_back({"PLAY / PAUSE","P",""});
    // One wheel session. Delayed cover, a repeated title with a different
    // artist, successive skips, a rejected render, and a viewport resize.
    for(unsigned i=1;i<=48;i++){
        state.np_title="TRACK "+std::to_string(1+i/2);
        state.np_artist="ARTIST "+std::to_string(i);
        state.np_source=int((i/12)%2)-1;state.np_revision=i;
        if(i==25){recorder.width=1920;recorder.height=1080;}
        state.np_cover.reset();
        recorder.frame(state,b,-1);
        auto art=std::make_shared<fm::CoverImage>();
        art->w=art->h=i%5?192:512;
        art->rgba.assign(art->w*art->h*4,uint8_t(i));state.np_cover=art;
        if(i==30){recorder.refuse=true;recorder.frame(state,b,-1);recorder.refuse=false;}
        recorder.frame(state,b,i);
        for(int f=0;f<10;++f)recorder.frame(state,b,i);
        assert(recorder.uploads==int(i) && recorder.peak<=2);
    }
    printf("PASS %d frames, 48 title/artist/cover sets, %d uploads, %d peak surfaces, one open wheel\n",
           recorder.frames,recorder.uploads,recorder.peak);
}
