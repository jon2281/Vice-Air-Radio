// This exercise uses the standalone Vice Air source and bundled font files.
// It is separate from vise_compat_test, which checks an existing custom theme.
#include <cstdio>
#include <cmath>
#include <string>
#include <filesystem>
#include "hud_font.hpp"
#include "radio_hud.hpp"
#define CHECK(v) do { if (!(v)) { std::fprintf(stderr,"FAIL at %d %s\n",__LINE__,#v);return 1; } }while(false)
namespace fs=std::filesystem;
int wmain(int argc,wchar_t** argv){
    CHECK(argc==3);
    namespace hf=fm::hud_font;
    fs::path data=argv[1],scripts=argv[2],theme=data/"radio-menu-theme";
    CHECK(!fs::exists(theme));
    CHECK(fs::exists(data/"fonts/barlow-OFL.txt"));
    auto fonts=hf::prepare(theme,scripts);
    CHECK(fonts.body>0.8f && fonts.body<2 && fonts.heading>0.8f && fonts.heading<2);
    CHECK(fonts.pictures==0);
    auto rel=scripts/hf::kDir;
    CHECK(hf::file_ratio(rel/"body.ttf")==hf::file_ratio(data/"fonts/Barlow-SemiBold.ttf"));
    CHECK(hf::file_ratio(rel/"heading.ttf")==hf::file_ratio(data/"fonts/BarlowCondensed-Bold.ttf"));
    CHECK(fs::is_empty(rel/"prompts"));
    auto second=hf::prepare(theme,scripts);
    CHECK(fonts.body==second.body && fonts.heading==second.heading && second.pictures==0);
    std::printf("PASS clean VISE font preparation with licensed Barlow files, no game fonts. Body %.3f, heading %.3f.\n",fonts.body,fonts.heading);
    unsigned tests=0;
    for(float size:{18.f,22.f,30.f,38.f,44.f,58.f}){
        for(bool xbox:{true,false}){
            auto pad=xbox?"X":"Square";
            for(const auto& label:{pad,xbox?"RT":"R2",xbox?"LT":"L2",xbox?"Menu":"Options",xbox?"B":"Circle",xbox?"Y":"Triangle",xbox?"A":"Cross",xbox?"View":"Create",xbox?"RS":"R3","D-pad Right","D-pad Left"}){
                const bool shape=(!xbox && (std::string(label)=="Square" || std::string(label)=="Triangle" || std::string(label)=="Cross" || std::string(label)=="Circle")) ||
                    std::string(label).starts_with("D-pad") || std::string(label)=="Menu" || std::string(label)=="Options" || std::string(label)=="View";
                const float w=std::string(label).size()*size*.286f,h=size*.54f;
                auto g=fm::hud::prompt(false,xbox,label,{w,h},size);
                int boxes=0,writes=0;bool valid=true;
                fm::hud::keycap(g,[&](float x,float y,float width,float height,float shade,float radius) {
                    ++boxes;
                    valid &= x>=-.01f && y>=-.01f && x+width<=g.w+.01f && y+height<=g.h+.01f && width>0 && height>0;
                },[&](float x,float y,const std::string& draw){
                    ++writes;
                    valid &= draw==label && x>=-.01f && y>=-.01f && x+w<=g.w+.01f && y+h<=g.h+.01f;
                });
                CHECK(valid && (shape ? boxes>=4 && !writes : boxes>=2 && writes==1));
                ++tests;
            }
        }
        for(auto label:{"P","=","-","O","U","0","9",".",",","["}){
            auto g=fm::hud::prompt(true,true,label,{size*.35f,size*.54f},size);
            unsigned writes=0;
            fm::hud::keycap(g,[](auto...){},[&](float,float,const std::string& key){writes+=key==label;});
            CHECK(writes==1);
            ++tests;
        }
    }
    std::printf("PASS %u keyboard, Xbox and PlayStation keycap cases at six sizes without external artwork.\n",tests);
}
