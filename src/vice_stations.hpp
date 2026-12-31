// Shared by the in-game settings and the optional Windows station editor.
// Local edits only. Adding a station never starts playback or checks a URL.
#pragma once
#include "menu_settings.hpp"
#include <algorithm>
#include <cctype>
#include <cstdlib>

namespace viceair::stations {
struct Item {std::string name,url,host;};
inline std::string strip(std::string s){
    auto a=s.find_first_not_of(" \t\r\n");
    if(a==s.npos)return {};
    return s.substr(a,s.find_last_not_of(" \t\r\n")-a+1);
}
inline std::string lower(std::string s){
    for(auto& c:s)if(c>='A' && c<='Z')c+=32;
    return s;
}
inline std::string candidate(std::string text,Item& out){
    out={};
    text=strip(std::move(text));
    if(text.empty() || text.size()>2200 || text.find_first_of("\r\n")!=text.npos ||
       text.find('\0')!=text.npos)return "Copy one direct radio stream link.";
    const auto marker=text.find("://");
    const auto eq=text.find('=');
    std::string name;
    if(eq!=text.npos && eq<marker){
        name=strip(text.substr(0,eq));
        text=strip(text.substr(eq+1));
    }
    const auto colon=text.find(':');
    if(colon>5)return "Use a direct HTTP or HTTPS radio stream.";
    text.replace(0,colon,lower(text.substr(0,colon)));
    if(text.size()>2048 || fm::menu::stream_url(text)!=text ||
       text.find_first_of("#\x7f")!=text.npos)return "Use a direct HTTP or HTTPS radio stream.";
    const auto from=colon+3;
    const auto end=text.find_first_of("/?",from);
    auto host=lower(text.substr(from,end-from));
    const auto port=host.find(':');
    if(port!=host.npos){
        const auto n=host.substr(port+1);
        if(n.empty() || n.size()>5 || n.find_first_not_of("0123456789")!=n.npos ||
           std::atoi(n.c_str())<1 || std::atoi(n.c_str())>65535)return "Check the stream's port.";
        host.resize(port);
    }
    if(host.empty() || host.size()>253 || host.front()=='.' || host.back()=='.' ||
       host.find("..")!=host.npos || host.find('.')==host.npos ||
       host.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789.-")!=host.npos)
        return "Use a public station link without sign-in details.";
    for(auto d:{"youtube.com","youtu.be","spotify.com","soundcloud.com","apple.com","tidal.com"}){
        if(host==d || host.ends_with(std::string(".")+d))
            return "Use Music player or YouTube Links for this service.";
    }
    if(name.empty())name=host.substr(0,48);
    if(name.size()>64 || name[0]=='#' || name[0]==';' ||
       name.find_first_of("=<>|\\\"")!=name.npos || lower(name).find("http")!=name.npos ||
       std::any_of(name.begin(),name.end(),[](unsigned char c){return c<32 || c==127;}) ||
       MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,name.data(),int(name.size()),nullptr,0)<=0)
        return "Use a short station name without links or special characters.";
    if(fm::menu::stream_url(name+"="+text)!=text)return "Check the station name and link.";
    out={name,text,host};return {};
}
inline std::vector<Item> existing(const std::string& input){
    std::vector<Item> items;
    size_t pos=input.starts_with("\xef\xbb\xbf")?3:0;
    while(pos<input.size()){
        const auto end=input.find('\n',pos);
        auto s=strip(input.substr(pos,end-pos));
        const auto url=fm::menu::stream_url(s);
        if(!url.empty()){
            auto name=strip(s.substr(0,s.find(url)));
            if(!name.empty() && name.back()=='='){name.pop_back();name=strip(name);}
            if(name.empty())name="Live Radio "+std::to_string(items.size()+1);
            items.push_back({name,url,{}});
        }
        if(end==input.npos)break;
        pos=end+1;
    }
    return items;
}
inline std::string append(const std::filesystem::path& path,const Item& item){
    Item safe;
    const auto err=candidate(item.name+"="+item.url,safe);
    if(!err.empty() || safe.name!=item.name || safe.url!=item.url)
        return err.empty()?"Check the station name and link.":err;
    std::string old;
    if(!fm::menu::read_file(path,old) || old.size()>1024*1024)
        return "Could not read this profile's streams.txt.";
    auto all=existing(old);
    for(const auto& s:all){
        if(s.url==item.url)return "That link is already saved.";
        if(lower(s.name)==lower(item.name))return "Use a different name. This one is taken.";
    }
    if(all.size()>=64)return "Station list is full.";
    const std::string nl=old.find("\r\n")!=old.npos?"\r\n":"\n";
    auto next=old;
    if(!next.empty() && next.back()!='\n')next+=nl;
    next+=item.name+"="+item.url+nl;
    std::string why;
    if(!fm::menu::replace_file(path,old,next,why))return why;
    return {};
}
} // namespace viceair::stations
