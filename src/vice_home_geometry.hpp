#pragma once
// A local measurement of the row our layout adapter already owns. Only
// numeric layout units leave the loader. Never copy a wallpaper or the UI.
#include "vice_home_layout.hpp"
#include <array>
#include <cmath>
#include <cstdint>
#include <span>
namespace vicehome {
struct Geometry {
    uint16_t w=0,h=0;
    std::array<uint16_t,4> heights{};
    uint8_t fixed=0;
    bool offset=false;
    unsigned top()const{return unsigned(heights[0])+heights[1]+heights[2];}
    // Keep dynamic grids intact. No attempt to estimate Reminders height,
    // visible notification count, safe zone or margins from the monitor.
    bool exact()const{
        return !offset && fixed==15 && w==864 && h==1536 &&
            top()>=110 && top()<=610 && heights[3]>=78 && heights[3]<=92;
    }
};
namespace geometry_detail {
using namespace va_rbf;
inline int numberValue(const Tokens& t,size_t item,const char* name){
    const auto i=detail::attribute(t,item,kFloat,name);
    if(!i)return -1;
    double value=-1;
    std::memcpy(&value,t[i].value.data(),sizeof(value));
    return std::isfinite(value) && value>=0 && value<=8192 && std::floor(value)==value?
        static_cast<int>(value):-1;
}
inline Geometry inspect(const Tokens& v){
    Geometry g;
    const auto grid=detail::named(v,"GRD_HomeScreenContent");
    if(!grid)return {};
    const auto lp=child(v,grid,"LayoutParams");
    if(lp){
        const auto w=numberValue(v,lp,"width"),h=numberValue(v,lp,"height");
        if(w>0)g.w=uint16_t(w);
        if(h>0)g.h=uint16_t(h);
        g.offset=child(v,lp,"margin") || child(v,lp,"Margin") ||
            !detail::value(v,child(v,lp,"widthContentMode"),"CONTENT_MODE_RAW") ||
            !detail::value(v,child(v,lp,"heightContentMode"),"CONTENT_MODE_RAW");
    }
    const auto sp=child(v,grid,"SpecializedLayoutParams");
    const auto rows=sp?child(v,sp,"rows"):0;
    if(!rows)return g;
    if(child(v,sp,"padding") || child(v,sp,"rowSpacing"))g.offset=true;
    size_t n=0;
    const auto end=past(v,rows)-1;
    for(size_t i=rows+1;i<end && n<4;i=past(v,i)){
        if(v[i].type!=kStruct || v[i].name!="Item")continue;
        int value=numberValue(v,i,"size");
        if(value>=0)g.heights[n]=uint16_t(value);
        if(value>=0 && detail::value(v,child(v,i,"type"),"SIZING_TYPE_PIXEL") &&
           !child(v,i,"BindingSet") && numberValue(v,i,"minSize")<=value &&
           (numberValue(v,i,"maxSize")<0 || numberValue(v,i,"maxSize")>=value))
            g.fixed|=uint8_t(1u<<n);
        ++n;
    }
    return g;
}
}
inline Geometry measureRow(std::span<const uint8_t> input)noexcept{
    try{
        va_rbf::Tokens doc;
        if(!va_rbf::read(input.data(),input.size(),doc))return {};
        return geometry_detail::inspect(doc);
    }catch(...){return {};}
}
} // namespace vicehome
