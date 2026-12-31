#pragma once
// Private, local choices. No draft text is logged, sent to the game host as
// a command, written to radio.ini or looked up from the audio callback.
#include "nina_desk_link.hpp"
#include "json_lite.hpp"
#include <array>
#include <functional>
#include <string_view>
#include <cctype>
#include <cstdint>
#include <cstring>

namespace vice_air_desk::drafts {
using namespace fm::menu;
constexpr int slots=8;
using Digest=std::array<unsigned char,32>;
inline Digest digest(std::string_view s){
    Digest d{};BCRYPT_ALG_HANDLE alg{};
    if(BCryptOpenAlgorithmProvider(&alg,BCRYPT_SHA256_ALGORITHM,nullptr,0)<0)return {};
    const auto rc=BCryptHash(alg,nullptr,0,(PUCHAR)s.data(),ULONG(s.size()),d.data(),32);
    BCryptCloseAlgorithmProvider(alg,0);
    return rc<0?Digest{}:d;
}
inline bool same(std::string_view data,const unsigned char* expected){
    const auto d=digest(data);
    return d!=Digest{}&&!std::memcmp(d.data(),expected,32);
}
inline bool safe_line(const std::string& s){
    if(s.empty()||s.size()>740||s.find_first_of("<>[]~%")!=s.npos)return false;
    wchar_t wide[185]{};
    const int n=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,s.data(),int(s.size()),wide,185);
    if(n<4)return false;
    int words=0,letters=0;bool word=false;
    for(int i=0;i<n;++i){
        auto c=wide[i];
        if(c<32 || (c>=127&&c<=159) || (c>=0x200b && c<=0x200f) || (c>=0x2028 && c<=0x202f) ||
           (c>=0x2060 && c<=0x206f) || c==0xfeff || c==0xfffd || (c>=0xd800 && c<=0xdfff))return false;
        if(c==L' '){word=false;continue;}
        if(!word){++words;word=true;}
        if((c>=L'A'&&c<=L'Z')||(c>=L'a'&&c<=L'z')||(c>=L'0'&&c<=L'9'))++letters;
    }
    return words>=4&&words<=24&&letters>=5;
}
// Studio writes the newest items first, UTF-8, up to 24 strings. Use the
// existing string decoder, but reject incomplete arrays, bad escapes and junk.
inline bool parse(const std::string& input,std::vector<NinaDraft>& result){
    if(input.empty()||input.size()>32768)return false;
    fm::json::JsonParser p{input.data(),input.data()+input.size()};
    if(input.starts_with("\xef\xbb\xbf"))p.p+=3;
    p.ws();if(p.p==p.e||*p.p++!='[')return false;
    p.ws();size_t count=0;
    std::vector<NinaDraft> tmp;
    if(p.p<p.e&&*p.p!=']')for(;;){
        if(++count>24||p.p>=p.e||*p.p!='"')return false;
        // JavaScriptSerializer escapes apostrophes and non-ASCII punctuation.
        for(auto q=p.p+1;q<p.e && *q!='"';++q){
            if(static_cast<unsigned char>(*q)<32)return false;
            if(*q!='\\')continue;
            if(++q==p.e)return false;
            if(*q=='u'){
                for(int i=0;i<4;++i)if(++q==p.e||!std::isxdigit((unsigned char)*q))return false;
            }else if(*q!='"'&&*q!='\\'&&*q!='/')return false;
        }
        std::string s;
        if(!p.str(s))return false;
        if(tmp.size()<3&&safe_line(s)&&std::none_of(tmp.begin(),tmp.end(),[&](auto& v){return v.text==s;})){
            NinaDraft item{};item.text=s;tmp.push_back(std::move(item));
        }
        p.ws();if(p.p==p.e)return false;
        if(*p.p==']')break;
        if(*p.p++!=',')return false;
        p.ws();
    }
    if(p.p==p.e||*p.p++!=']')return false;
    p.ws();if(p.p!=p.e)return false;
    result=std::move(tmp);return true;
}
inline std::string processStamp(){
    FILETIME t{},a{},b{},c{};
    if(!GetProcessTimes(GetCurrentProcess(),&t,&a,&b,&c))return {};
    return std::to_string(GetCurrentProcessId())+"-"+std::to_string((uint64_t(t.dwHighDateTime)<<32)|t.dwLowDateTime);
}
inline Path storage(const Path& link){return link.parent_path()/L"RadioDrafts";}
inline Path pickPath(const Path& dir,int i){return dir/(L"pick"+std::to_wstring(i)+L".txt");}
inline Path audioPath(const Path& dir,int i){return dir/(L"take"+std::to_wstring(i)+L".nv");}
inline bool missing(const Path& path){
    return GetFileAttributesW(path.c_str())==INVALID_FILE_ATTRIBUTES&&GetLastError()==ERROR_FILE_NOT_FOUND;
}
inline bool getPick(const Path& dir,int i,std::string& s){
    s.clear();const auto p=pickPath(dir,i);
    if(missing(p))return true;
    return readFile(p,s,1024);
}
inline bool putPick(const Path& dir,int i,const std::string& expected,const std::string& next){
    if(i<0||i>=slots||next.size()>1024||!directory(dir))return false;
    // Serialize menu clicks and the audio worker's completion receipt. A stale
    // completion may never clear a replacement or a newer subscriber.
    Handle guard(CreateFileW((dir/L"picks.lock").c_str(),GENERIC_READ|GENERIC_WRITE,0,nullptr,OPEN_ALWAYS,
                       FILE_ATTRIBUTE_NORMAL|FILE_FLAG_OPEN_REPARSE_POINT,nullptr));
    std::string lock,now;
    if(!guard.valid()||!readHandle(guard.h,lock,0)||!getPick(dir,i,now)||now!=expected)return false;
    const auto file=pickPath(dir,i);
    auto tmp=file;tmp+=L"."+std::to_wstring(GetCurrentProcessId())+L".tmp";
    bool ok=false;
    {
        Handle f(CreateFileW(tmp.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr));
        if(!f.valid())return false;
        DWORD n=0;
        ok=WriteFile(f.h,next.data(),DWORD(next.size()),&n,nullptr)&&n==next.size()&&FlushFileBuffers(f.h);
    }
    if(ok&&MoveFileExW(tmp.c_str(),file.c_str(),MOVEFILE_WRITE_THROUGH|MOVEFILE_REPLACE_EXISTING))return true;
    DeleteFileW(tmp.c_str());return false;
}
inline std::string encode(const std::string& text,NinaChange choice,const std::string& stamp){
    if(choice.use==NinaUse::off)return {};
    return std::string(choice.use==NinaUse::once?"T":"K")+(choice.rewind?"W":"G")+"\n"+stamp+"\n"+text;
}
inline bool decode(const std::string& s,int slot,const std::string& stamp,NinaDraft& d){
    if(s.size()<8||(s[0]!='T'&&s[0]!='K'&&s[0]!='H')||(s[1]!='G'&&s[1]!='W')||s[2]!='\n')return false;
    const auto pos=s.find('\n',3);
    if(pos==s.npos||pos<=3||pos>48||s.find_first_not_of("0123456789-",3)!=pos)return false;
    const auto line=s.substr(pos+1);
    if(!safe_line(line))return false;
    d={};d.text=line;d.slot=slot;d.ticket=s;
    d.use=s[0]=='H'?NinaUse::off:s[0]=='T'?NinaUse::once:NinaUse::rotate;
    d.rewind=s[1]=='W';d.queuedThisDrive=s.substr(3,pos-3)==stamp;
    return true;
}
// Voice files have a short fixed header followed by mono signed 48 kHz PCM.
// An Inbox reorder or a stale render can never attach sound to another line.
inline bool take(const Path& dir,int slot,const std::string& text,std::vector<int16_t>* out=nullptr){
    if(slot<0 || slot>=slots)return false;
    Handle h(CreateFileW(audioPath(dir,slot).c_str(),GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_DELETE,nullptr,
                         OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL|FILE_FLAG_OPEN_REPARSE_POINT,nullptr));
    if(!h.valid())return false;
    BY_HANDLE_FILE_INFORMATION i{};
    constexpr size_t header=68;
    if(!GetFileInformationByHandle(h.h,&i)||i.nNumberOfLinks!=1||i.nFileSizeHigh||
       (i.dwFileAttributes&(FILE_ATTRIBUTE_REPARSE_POINT|FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_OFFLINE))||
       i.nFileSizeLow<=header+9600||i.nFileSizeLow>header+1152000||(i.nFileSizeLow&1))return false;
    unsigned char head[header]{};DWORD n=0;
    if(!ReadFile(h.h,head,header,&n,nullptr)||n!=header||std::memcmp(head,"NV16",4)||!same(text,head+4))return false;
    if(!out)return true;
    std::vector<int16_t> data((i.nFileSizeLow-header)/2);
    if(!ReadFile(h.h,data.data(),DWORD(data.size()*2),&n,nullptr)||n!=data.size()*2||
       !same(std::string_view((char*)data.data(),n),head+36))return false;
    int peak=0;uint64_t energy=0;
    for(int v:data){peak=std::max(peak,std::abs(v));energy+=uint64_t(v*v);}
    if(peak<32||peak>29000||energy>uint64_t(2800*2800)*data.size())return false;
    *out=std::move(data);return true;
}

enum class Read {ok,unlinked,busy};
inline Read catalog(const Path& link,const std::string& stamp,NinaInbox& box){
    box={};
    Path studio;
    if(!resolve(link,studio))return Read::unlinked;
    Handle exe(CreateFileW((studio/L"ViceAirStudio.exe").c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,
                          OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL|FILE_FLAG_OPEN_REPARSE_POINT,nullptr));
    if(!exe.valid()||!matches(exe.h))return Read::unlinked;
    const auto file=studio/L"drafts"/L"inbox.json";
    const auto dir=storage(link);
    std::string input;
    if(!missing(file)&&(!readFile(file,input,32768)||!parse(input,box.entries)))
        box.note="Inbox unavailable. Reopen the Nina page to try again.";
    box.fresh=box.entries.size();
    if(stamp.empty())return Read::ok; // Portable builds only browse the Studio inbox.
    if(!directory(dir))return Read::ok;
    for(int i=0;i<slots;++i){
        std::string raw; NinaDraft d;
        if(!getPick(dir,i,raw))return Read::busy;
        if(raw.empty()||!decode(raw,i,stamp,d))continue;
        d.ready=take(dir,i,d.text);
        d.failed=d.use!=NinaUse::off && !d.ready && !d.queuedThisDrive;
        auto found=std::find_if(box.entries.begin(),box.entries.end(),[&](auto& item){return item.text==d.text;});
        if(found==box.entries.end()){if(d.use!=NinaUse::off||d.ready)box.entries.push_back(d);}
        else if(found->slot<0)*found=d;
    }
    return Read::ok;
}
inline NinaInbox browse(const Path& link,bool textOnly=false){
    NinaInbox box;
    const auto state=catalog(link,textOnly?std::string{}:processStamp(),box);
    if(state==Read::unlinked)box.note="Link Studio to see your drafts.";
    else if(state==Read::busy&&box.note.empty())box.note="The picks are busy. Reopen this page.";
    return box;
}
using Launch=std::function<bool(const Path&,const Path&,const std::string&)>;
inline std::string choose(const Path& link,const NinaDraft& seen,NinaChange choice,const Launch& prepare){
    const auto stamp=processStamp();
    const auto dir=storage(link);
    const auto retry="The picks changed. Check the updated list and try again.";
    if(stamp.empty()||!safe_line(seen.text))return retry;
    NinaInbox box;
    if(catalog(link,stamp,box)!=Read::ok)return "Check the Studio link and next-drive helper.";
    const auto it=std::find_if(box.entries.begin(),box.entries.end(),[&](auto& t){return t.text==seen.text;});
    if(it==box.entries.end()||it->ticket!=seen.ticket||it->slot!=seen.slot||it->use!=seen.use)return retry;
    int slot=it->slot;
    std::string expected=it->ticket;
    if(choice.use==NinaUse::off){
        if(slot<0||!putPick(dir,slot,expected,{}))return retry;
        return "Off air. Your original recordings are unchanged.";
    }
    if(slot<0){
        int finished=-1;
        for(int n=0;n<slots;++n){
            std::string old;
            if(!getPick(dir,n,old))return retry;
            if(old.empty()){
                if(slot<0)slot=n;
                if(take(dir,n,seen.text)){slot=n;break;}
            }else if(old.starts_with("H")&&finished<0)finished=n;
        }
        if(slot<0 && finished>=0){
            slot=finished;
            if(!getPick(dir,slot,expected)||!expected.starts_with("H"))return retry;
        }
        if(slot<0)return "Eight picks are active. Switch one off to make room.";
    }
    const auto next=encode(seen.text,choice,stamp);
    if(expected==next)return "Already queued.";
    Path studio;
    if(!resolve(link,studio))return retry;
    const auto options=load(studio/L"drafts");
    std::vector<int16_t> audio;
    const bool ready=take(dir,slot,seen.text,&audio);
    if(!ready&&(!options.local||!options.linked))return "Enable AI Desk writer to prepare this recording.";
    if(!putPick(dir,slot,expected,next))return retry;
    if(!ready){
        bool started=false;
        try{started=prepare&&prepare(dir,studio,stamp);}catch(...){}
        if(!started){
            if(!putPick(dir,slot,next,expected))return "Could not start the voice helper. Check this pick.";
            return "Could not start the voice helper. Your pick has not changed.";
        }
    }
    return ready?"Ready for the next drive.":"Saved. Nina's voice will be prepared locally when you quit.";
}

// Loader thread only. The audio callback signals completion with one atomic
// flag. A cut-short clip cannot spend a one-time pick. No per-frame file I/O.
class Bank {
    Path dir;
    std::string stamp;
    std::array<int,2> next{},cooldown{};
    std::array<std::string,slots> completed{};
    NinaDraft playing{};
public:
    explicit Bank(Path folder={},std::string current=processStamp()):dir(std::move(folder)),stamp(std::move(current)){}
    int fill(bool rewind,std::vector<int16_t>& clip){
        playing={};
        if(dir.empty()||stamp.empty()||!directory(dir))return 0;
        const int bucket=rewind?1:0;
        const bool spare=cooldown[bucket]>0;
        if(spare)--cooldown[bucket];
        std::array<NinaDraft,slots> pool{};
        for(int j=0;j<slots;++j){
            const int i=(next[bucket]+j)%slots;
            std::string raw;NinaDraft d;
            if(!getPick(dir,i,raw)||raw.empty()||raw==completed[i]||!decode(raw,i,stamp,d)||
               d.queuedThisDrive||d.use==NinaUse::off||d.rewind!=rewind)continue;
            pool[j]=std::move(d);
        }
        for(auto mode:{NinaUse::once,NinaUse::rotate}){
            if(spare&&mode==NinaUse::rotate)continue;
            for(auto& d:pool)if(d.use==mode&&take(dir,d.slot,d.text,&clip)){
                std::string raw;
                if(!getPick(dir,d.slot,raw)||raw!=d.ticket)continue;
                playing=d;
                return mode==NinaUse::once?2301:2302;
            }
        }
        return 0;
    }
    void heard(){
        auto d=std::move(playing);playing={};
        if(d.slot<0)return;
        const int b=d.rewind?1:0;
        next[b]=(d.slot+1)%slots;
        if(d.use==NinaUse::once){
            completed[d.slot]=d.ticket;
            auto done=d.ticket;done[0]='H';
            putPick(dir,d.slot,d.ticket,done);
        }else if(d.use==NinaUse::rotate)cooldown[b]=2;
    }
};
} // namespace vice_air_desk::drafts
