#pragma once
// Optional private link to the desktop Studio build. No paths from the
// game tree, no shell, no web requests and no access to the user's scripts.
// Only Playback and the Nina page read status. Launch requires an explicit action.
#include "menu_ui.hpp"
#include "nina_desk_build.hpp"
#include <windows.h>
#include <shlobj.h>
#include <tlhelp32.h>
#include <bcrypt.h>
#include <algorithm>
#include <filesystem>
#include <string>
#include <utility>

namespace vice_air_desk {
using Path=std::filesystem::path;
using fm::menu::NinaOptions;
using fm::menu::NinaSetting;
using fm::menu::StudioState;

struct Handle {
    HANDLE h=INVALID_HANDLE_VALUE;
    explicit Handle(HANDLE file):h(file){}
    Handle(const Handle&)=delete;
    Handle& operator=(const Handle&)=delete;
    ~Handle(){if(valid())CloseHandle(h);}
    bool valid()const{return h && h!=INVALID_HANDLE_VALUE;}
};
inline bool local(const Path& p){
    const auto& s=p.native();
    if(s.size()<4 || s.size()>=MAX_PATH || s[1]!=L':' || s[2]!=L'\\' ||
       s.find(L':',2)!=s.npos || s.find_first_of(L"/*?\"<>|\t\r\n")!=s.npos ||
       s.find(L'\0')!=s.npos || s.find(L"\\\\")!=s.npos ||
       !((s[0]>=L'A'&&s[0]<=L'Z')||(s[0]>=L'a'&&s[0]<=L'z')))return false;
    if(GetDriveTypeW(s.substr(0,3).c_str())!=DRIVE_FIXED)return false;
    for(const auto& part:p.relative_path()){
        const auto& name=part.native();
        if(name.empty()||name.back()==L'.'||name.back()==L' ')return false;
    }
    return true;
}
inline bool directory(const Path& p){
    if(!local(p))return false;
    auto at=p.root_path();
    for(const auto& part:p.relative_path()){
        at/=part;
        const DWORD a=GetFileAttributesW(at.c_str());
        if(a==INVALID_FILE_ATTRIBUTES || !(a&FILE_ATTRIBUTE_DIRECTORY) ||
           (a&(FILE_ATTRIBUTE_REPARSE_POINT|FILE_ATTRIBUTE_OFFLINE)))return false;
    }
    return true;
}
inline bool readHandle(HANDLE h,std::string& bytes,DWORD limit){
    BY_HANDLE_FILE_INFORMATION i{};
    if(!GetFileInformationByHandle(h,&i) || i.nNumberOfLinks!=1 ||
       (i.dwFileAttributes&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT|FILE_ATTRIBUTE_OFFLINE)) ||
       i.nFileSizeHigh || i.nFileSizeLow>limit)return false;
    bytes.resize(i.nFileSizeLow);
    DWORD n=0;
    return ReadFile(h,bytes.data(),i.nFileSizeLow,&n,nullptr)&&n==i.nFileSizeLow;
}
inline bool readFile(const Path& path,std::string& out,DWORD limit){
    Handle file(CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL|FILE_FLAG_OPEN_REPARSE_POINT,nullptr));
    return file.valid()&&readHandle(file.h,out,limit);
}
inline bool matches(HANDLE h){
    std::string bytes;
    if(!readHandle(h,bytes,2u*1024*1024)||bytes.empty())return false;
    BCRYPT_ALG_HANDLE alg{};
    if(BCryptOpenAlgorithmProvider(&alg,BCRYPT_SHA256_ALGORITHM,nullptr,0)<0)return false;
    UCHAR digest[32]{};
    const auto result=BCryptHash(alg,nullptr,0,reinterpret_cast<PUCHAR>(bytes.data()),ULONG(bytes.size()),digest,32);
    BCryptCloseAlgorithmProvider(alg,0);
    return result>=0 && std::equal(digest,digest+32,studioHash);
}
inline Path registration(){
    wchar_t root[MAX_PATH]{};
    if(FAILED(SHGetFolderPathW(nullptr,CSIDL_LOCAL_APPDATA|CSIDL_FLAG_DONT_VERIFY,nullptr,SHGFP_TYPE_CURRENT,root)))return {};
    return Path(root)/L"ViceAirStudio"/L"R55"/L"desk.path";
}
inline bool resolve(const Path& link,Path& studio){
    std::string data;
    if(!directory(link.parent_path()) || !readFile(link,data,4*MAX_PATH) || data.empty())return false;
    std::wstring root(MAX_PATH,L'\0');
    const int n=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,data.data(),int(data.size()),root.data(),int(root.size()));
    if(n<=0)return false;
    root.resize(n);
    studio=Path(root);
    return studio.filename()==L"Studio" && directory(studio/L"drafts") &&
           (studio/L"drafts"/L"after-play.txt.0000000000.tmp").native().size()<MAX_PATH;
}
inline std::wstring filename(NinaSetting setting){
    switch(setting){
    case NinaSetting::local:return L"enabled.txt";
    case NinaSetting::large:return L"large.txt";
    case NinaSetting::after:return L"after-play.txt";
    default:return {};
    }
}
inline bool flag(const Path& path,bool& result){
    std::string b;
    if(!readFile(path,b,15)){
        if(GetFileAttributesW(path.c_str())==INVALID_FILE_ATTRIBUTES && GetLastError()==ERROR_FILE_NOT_FOUND){result=false;return true;}
        return false;
    }
    while(!b.empty()&&(b.back()=='\r'||b.back()=='\n'||b.back()==' '))b.pop_back();
    if(b!="on"&&b!="off")return false;
    result=b=="on";
    return true;
}
inline NinaOptions load(const Path& dir){
    NinaOptions o{};
    if(!flag(dir/L"enabled.txt",o.local) || !flag(dir/L"after-play.txt",o.after) || !flag(dir/L"large.txt",o.large))return {};
    o.linked=true;
    return o;
}
inline bool setFlag(const Path& dir,NinaSetting name,bool current,bool want){
    const auto file=filename(name);
    if(file.empty())return false;
    const auto target=dir/file;
    bool existing=false;
    if(!flag(target,existing)||existing!=current)return false;
    if(existing==want)return true;
    const auto temp=dir/(file+L"."+std::to_wstring(GetCurrentProcessId())+L".tmp");
    bool ok=false;
    {
        Handle w(CreateFileW(temp.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr));
        if(!w.valid())return false;
        DWORD sent=0;
        const DWORD len=want?2:3;
        ok=WriteFile(w.h,want?"on":"off",len,&sent,nullptr)&&sent==len&&FlushFileBuffers(w.h);
    }
    ok=ok&&flag(target,existing)&&existing==current&&
       MoveFileExW(temp.c_str(),target.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH);
    if(!ok)DeleteFileW(temp.c_str());
    return ok;
}
// Only the linked copy can use these flags. A similarly named app elsewhere
// cannot light the indicator. Query the image path only, never process memory.
inline StudioState studioState(const Path& studio){
    Handle snapshot(CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS,0));
    PROCESSENTRY32W e{sizeof(e)};
    if(!snapshot.valid() || !Process32FirstW(snapshot.h,&e))return StudioState::unknown;
    const auto wanted=studio/L"ViceAirStudio.exe";
    auto state=StudioState::closed;
    do{
        if(_wcsicmp(e.szExeFile,L"ViceAirStudio.exe"))continue;
        Handle app(OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,e.th32ProcessID));
        wchar_t path[MAX_PATH]{};
        DWORD size=MAX_PATH;
        if(!app.valid() || !QueryFullProcessImageNameW(app.h,0,path,&size)){
            state=StudioState::unknown;
            continue;
        }
        if(!_wcsicmp(wanted.c_str(),path))return StudioState::open;
    }while(Process32NextW(snapshot.h,&e));
    return GetLastError()==ERROR_NO_MORE_FILES?state:StudioState::unknown;
}
inline std::string openDesk(const Path& studio){
    const auto state=studioState(studio);
    if(state==StudioState::open)return "Studio is already open. Use Alt + Tab to review your Inbox.";
    if(state==StudioState::unknown)return "Could not check Studio. Check the desktop before opening another copy.";
    const auto exe=studio/L"ViceAirStudio.exe";
    std::wstring args=L"\""+exe.wstring()+L"\" --desk";
    STARTUPINFOW info{};info.cb=sizeof(info);
    PROCESS_INFORMATION pi{};
    if(!CreateProcessW(exe.c_str(),args.data(),nullptr,nullptr,FALSE,0,nullptr,studio.c_str(),&info,&pi))
        return "Open ViceAirStudio.exe from the extracted ZIP.";
    CloseHandle(pi.hThread);CloseHandle(pi.hProcess);
    return "Starting AI Desk. Leave Studio open for after-play writing.";
}

struct Bridge {
    Path link;
    NinaOptions read()const noexcept{
        try{
            Path root;
            if(!resolve(link,root))return {};
            Handle h(CreateFileW((root/L"ViceAirStudio.exe").c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,
                         OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL|FILE_FLAG_OPEN_REPARSE_POINT,nullptr));
            if(!h.valid()||!matches(h.h))return {};
            auto prefs=load(root/L"drafts");
            if(prefs.linked)prefs.studio=studioState(root);
            return prefs;
        }catch(...){return {};}
    }
    std::string change(NinaSetting key,bool want,NinaOptions expected)const noexcept{
        constexpr auto missing="Studio is not linked to this build. Use the desktop shortcut.";
        constexpr auto failed="Could not update the setting. Check AI Desk and try again.";
        try{
            Path root;
            if(!resolve(link,root))return missing;
            // Keep this verified image locked against modification through launch.
            Handle h(CreateFileW((root/L"ViceAirStudio.exe").c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,
                         OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL|FILE_FLAG_OPEN_REPARSE_POINT,nullptr));
            if(!h.valid()||!matches(h.h))return missing;
            const Path dir=root/L"drafts";
            const auto now=load(dir);
            // Opening or closing Studio never changes the saved settings.
            expected.studio=now.studio;
            if(!now.linked||now!=expected)return "AI Desk changed. Check the updated switches and try again.";
            if(key==NinaSetting::open)return want?openDesk(root):"Open AI Desk on your desktop.";
            if(key!=NinaSetting::local&&!now.local)return "Turn on Local AI first.";
            const bool current=key==NinaSetting::local?now.local:key==NinaSetting::after?now.after:now.large;
            // Turning off Local AI also stops future drafts. Re-enabling it
            // cannot silently switch after-play capture back on.
            const bool clear=key==NinaSetting::local && now.after && (!want || !now.local);
            if(clear&&!setFlag(dir,NinaSetting::after,true,false))return failed;
            if(!setFlag(dir,key,current,want)){
                if(clear&&now.local)setFlag(dir,NinaSetting::after,false,true);
                return failed;
            }
            if(key==NinaSetting::local)return want?"Local AI enabled. Draft after play is optional.":"Local AI off. Nina's recordings are unchanged.";
            if(key==NinaSetting::large)return want?"27B selected for the next writing session.":"4B selected for the next writing session.";
            return want?"Leave Studio open through game exit. Then check Inbox.":"After-play writing is off. Your Inbox stays available.";
        }catch(...){return failed;}
    }
};
} // namespace vice_air_desk
