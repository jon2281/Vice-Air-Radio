// Use VISE's public select action. This is not a settings page and never owns Back/Quit.
#pragma once
#include "menu_vise_pause.hpp"
#include "support_ring.hpp"
#include <atomic>
#include <string>
#include <cstdint>
namespace va_support {
class Menu {
    using Ops=fm::pause_row::api15::Operations;
    using Entry=fm::pause_row::api15::Entry;
    Ops ops{};
    void* context=nullptr;
    vise_handle_t row{};
    bool waiting=false;
    std::atomic<bool> live{false};
    std::atomic<uint64_t> requested{0};
    uint64_t last=0;
    static int32_t VISE_CALL accept(void* u,vise_handle_t v) noexcept {
        auto& me=*static_cast<Menu*>(u);
        if(!me.live.load(std::memory_order_acquire) || !v.id || me.row.id!=v.id || me.row.generation!=v.generation)return 0;
        uint64_t none=0;
        me.requested.compare_exchange_strong(none,GetTickCount64());
        return 1; // Suppress the cloned Settings action. Never send from a game callback.
    }
public:
    bool defer(const vise_host_api_v1* host,bool verified,bool installed){
        if(waiting||row.id||!verified||!installed||!host||host->abi_major!=1||host->abi_minor<10||
           host->size<fm::pause_row::api15::offset+sizeof(Ops)||!host->query_capability)return false;
        int32_t available=0;
        if(host->query_capability(host->ctx,{"pause_menu",10},&available)!=VISE_OK||!available)return false;
        std::memcpy(&ops,reinterpret_cast<const unsigned char*>(host)+fm::pause_row::api15::offset,sizeof(ops));
        if(!ops.add||!ops.remove)return false;
        context=host->ctx;waiting=true;return true;
    }
    bool add(){
        if(!waiting||row.id)return false;
        waiting=false;
        static constexpr char name[]="Report an issue";
        const Entry entry{sizeof(Entry),1u,{name,sizeof(name)-1},accept,nullptr,this};
        vise_handle_t h{};
        if(ops.add(context,&entry,&h)!=VISE_OK || !h.id)return false;
        row=h;live.store(true,std::memory_order_release);return true;
    }
    uint64_t take(bool paused,bool focused,uint64_t now){
        const uint64_t mark=requested.exchange(0);
        if(!mark||!live||!paused||!focused||now<mark||now-mark>2000||(last&&now-last<1200))return 0;
        last=now;return mark;
    }
    void close(){
        live.store(false,std::memory_order_release);
        if(row.id)ops.remove(context,row);
        row={};waiting=false;requested=0;last=0;ops={};context=nullptr;
    }
};
inline bool alreadyHasExit(bool nativeQuit,bool knownTequila,bool turnedOff,bool confirmedVise){
    return nativeQuit||confirmedVise||(knownTequila&&!turnedOff);
}
inline bool file(const std::wstring& s){
    const auto a=GetFileAttributesW(s.c_str());
    return a!=INVALID_FILE_ATTRIBUTES && !(a&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT));
}
inline std::wstring folderOf(HMODULE dll){
    wchar_t path[1024]{};auto n=GetModuleFileNameW(dll,path,1024);
    if(!n||n>=1024)return {};
    std::wstring p(path,n);auto i=p.rfind(L'\\');
    return i==std::wstring::npos?std::wstring{}:p.substr(0,i);
}
inline bool hostHasExit(){
    // Check known host names AND the adjacent launcher. Never guess from an arbitrary executable or translate UI text.
    bool other=GetModuleHandleW(L"NativeQuit.asi")!=nullptr;
    wchar_t env[12]{},exe[1024]{};
    DWORD n=GetModuleFileNameW(nullptr,exe,1024);
    if(!n||n>=1024)return other;
    std::wstring full(exe,n), base=folderOf(nullptr);
    auto fileName=full.substr(full.rfind(L'\\')+1);
    const bool native=!_wcsicmp(base.substr(base.rfind(L'\\')+1).c_str(),L"native");
    const std::wstring root=native?base.substr(0,base.rfind(L'\\')):base;
    const bool tequila=!_wcsicmp(fileName.c_str(),L"tequila.exe") && file(root+L"\\tequila-launcher.exe");
    const bool disabled=GetEnvironmentVariableW(L"LARP_EXIT_GAME",env,12)==1 && env[0]==L'0';
    // Only count VISE when this session actually reported a registered row.
    // The presence of vise-menu.asi alone says nothing about the user's switch.
    bool confirmed=false;
    HMODULE menu=GetModuleHandleW(L"vise-menu.asi");
    if(menu){
        std::wstring dir=folderOf(menu);
        if(!dir.empty()){
            const auto path=dir+L"\\..\\vise.log";
            HANDLE h=CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
            if(h!=INVALID_HANDLE_VALUE){
                FILETIME start{},a{},b{},c{},written{};
                if(GetProcessTimes(GetCurrentProcess(),&start,&a,&b,&c)&&GetFileTime(h,nullptr,nullptr,&written)&&CompareFileTime(&written,&start)>=0){
                    // A bounded read once when constructing the menu. No log material enters reports.
                    std::string head(65536,'\0');DWORD used=0;
                    if(ReadFile(h,&head[0],static_cast<DWORD>(head.size()),&used,nullptr)){
                        head.resize(used);
                        confirmed=head.find("[vise-menu] Pause menu Quit Game row registered")!=std::string::npos;
                    }
                }
                CloseHandle(h);
            }
        }
    }
    return alreadyHasExit(other,tequila,disabled,confirmed);
}
}
