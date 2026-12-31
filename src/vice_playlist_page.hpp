#pragma once
#include "vice_favorites.hpp"
#include <array>
#include <cstring>
#include <string_view>

namespace vicephone {
namespace playlist_page {
inline constexpr size_t limit=16u*1024u*1024u;
inline constexpr char begin[]="<!doctype html>\n<!-- Vice Air local playlist export v1 -->\n";
inline constexpr char end[]="</main></body></html>\n<!-- End Vice Air local playlist export v1 -->\n";

inline std::string html(std::string_view s){
    std::string out;
    for(const char c:s){
        switch(c){
        case '&':out+="&amp;";break;
        case '<':out+="&lt;";break;
        case '>':out+="&gt;";break;
        case '"':out+="&quot;";break;
        case '\'':out+="&#39;";break;
        default:out+=c;
        }
    }
    return out;
}
inline std::string encode(std::string_view s){
    constexpr char digits[]="0123456789ABCDEF";
    std::string out;
    for(const unsigned char c:s){
        if((c>='A' && c<='Z') || (c>='a' && c<='z') || (c>='0' && c<='9') ||
           c=='-' || c=='_' || c=='.' || c=='~')out+=char(c);
        else{out+='%';out+=digits[c>>4];out+=digits[c&15];}
    }
    return out;
}
struct File {
    HANDLE h=INVALID_HANDLE_VALUE;
    File()=default;File(const File&)=delete;
    ~File(){close();}
    void close(){if(h!=INVALID_HANDLE_VALUE){CloseHandle(h);h=INVALID_HANDLE_VALUE;}}
};
inline bool store(const std::wstring& path,const std::string& data){
    if(data.empty() || data.size()>limit)return false;
    const auto lockName=path+L".lock";
    File lock,old,out;
    lock.h=CreateFileW(lockName.c_str(),GENERIC_WRITE|DELETE,0,nullptr,CREATE_NEW,
                       FILE_ATTRIBUTE_TEMPORARY|FILE_FLAG_DELETE_ON_CLOSE,nullptr);
    if(lock.h==INVALID_HANDLE_VALUE)return false;
    old.h=CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,
                      FILE_FLAG_OPEN_REPARSE_POINT,nullptr);
    const bool replacing=old.h!=INVALID_HANDLE_VALUE;
    if(!replacing && GetLastError()!=ERROR_FILE_NOT_FOUND)return false;
    if(replacing){
        BY_HANDLE_FILE_INFORMATION stat{};
        if(GetFileType(old.h)!=FILE_TYPE_DISK || !GetFileInformationByHandle(old.h,&stat) ||
           stat.dwFileAttributes&(FILE_ATTRIBUTE_REPARSE_POINT|FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_READONLY) ||
           stat.nNumberOfLinks!=1 || stat.nFileSizeHigh || stat.nFileSizeLow>limit ||
           stat.nFileSizeLow<sizeof(begin)+sizeof(end)-2)return false;
        char first[sizeof(begin)-1],last[sizeof(end)-1];
        DWORD n=0;
        if(!ReadFile(old.h,first,sizeof first,&n,nullptr) || n!=sizeof first || memcmp(first,begin,sizeof first) ||
           SetFilePointer(old.h,-LONG(sizeof last),nullptr,FILE_END)==INVALID_SET_FILE_POINTER ||
           !ReadFile(old.h,last,sizeof last,&n,nullptr) || n!=sizeof last || memcmp(last,end,sizeof last))return false;
    }
    const auto tmp=path+L"."+std::to_wstring(GetCurrentProcessId())+L"."+std::to_wstring(GetTickCount64())+L".tmp";
    out.h=CreateFileW(tmp.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(out.h==INVALID_HANDLE_VALUE)return false;
    DWORD n=0;
    const bool ok=WriteFile(out.h,data.data(),DWORD(data.size()),&n,nullptr) &&
                  n==data.size() && FlushFileBuffers(out.h);
    out.close();old.close();
    if(ok && MoveFileExW(tmp.c_str(),path.c_str(),MOVEFILE_WRITE_THROUGH |
                         (replacing?MOVEFILE_REPLACE_EXISTING:0)))return true;
    DeleteFileW(tmp.c_str());
    return false;
}
} // namespace playlist_page

inline bool export_page(const std::wstring& folder,const std::array<Favorites,4>& lists) noexcept try{
    if(folder.empty() || folder.find(L'\0')!=std::wstring::npos)return false;
    std::string out=playlist_page::begin;
    out+=R"VA(<html lang="en">
<head>
<meta charset="utf-8">
<meta http-equiv="Content-Security-Policy" content="default-src 'none'; style-src 'unsafe-inline'; script-src 'none'; connect-src 'none'; base-uri 'none'; form-action 'none'; object-src 'none'">
<meta name="referrer" content="no-referrer">
<meta http-equiv="x-dns-prefetch-control" content="off">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Vice Air · Playlists</title>
<style>
*{box-sizing:border-box}body{margin:0;color:#f3f7ff;background:radial-gradient(ellipse at 86% 0,#3a295a,transparent 38rem),#091127;font:1rem/1.5 "Segoe UI",system-ui,sans-serif}
main{max-width:58rem;margin:auto;padding:clamp(1rem,5vw,3rem)}header{position:relative;isolation:isolate;overflow:hidden;padding:clamp(1.4rem,5vw,3rem);border:1px solid #58416f;background:linear-gradient(120deg,#12213a 25%,#35234b 80%,#752e63);border-radius:1.7rem}
header:before{content:"";position:absolute;right:-1rem;bottom:-5rem;width:16rem;height:16rem;z-index:-1;border-radius:50%;background:repeating-linear-gradient(transparent 0 12px,#392355 12px 17px),linear-gradient(#ffbb66,#ff548e 55%,#7535b6)}
header:after{content:"";z-index:-1;position:absolute;inset:0;background:linear-gradient(90deg,#12213a 10%,#172036ed 48%,transparent)}
small{color:#52f5de;text-transform:uppercase;font-weight:750;letter-spacing:.19em}h1{font-size:clamp(2.4rem,7vw,4.6rem);line-height:1.05;letter-spacing:-.05em;margin:.55rem 0 1.2rem}
p{margin:0;color:#c6d4eb}header p{max-width:62%}section{margin:2.3rem 0}h2{font-size:1.35rem;display:flex;align-items:baseline;gap:.7rem;margin:0 0 .8rem}h2 span{font-size:.9rem;font-weight:500;color:#ffba8a}
ol{margin:0;padding:0;list-style:none;background:#101d36;border-radius:1.1rem;border:1px solid #273556}
li{display:flex;align-items:center;justify-content:space-between;padding:1.1rem 1.3rem;gap:1rem}li+li{border-top:1px solid #263858}li div{min-width:0;overflow-wrap:anywhere}strong,bdi{display:block}li div>bdi{color:#b8cce3;font-size:.94rem}
a{flex:none;text-decoration:none;font-size:.9rem;font-weight:650;padding:.55rem .85rem;border-radius:2rem;color:#6fffe5;background:#14383e}a.y{color:#ffa2cb;background:#412344}a:hover,a:focus-visible{outline:2px solid currentColor;outline-offset:3px}
section p{padding:1rem 1.25rem;border-radius:1rem;border:1px dashed #405077}footer{color:#9db2ce;font-size:.9rem}
@media(max-width:38rem){header p{max-width:none}header:after{background:#12213abf}li{align-items:flex-start;flex-direction:column;gap:.7rem}a{min-height:44px;padding:.7rem 1rem}}
</style>
</head><body><main>
<header><small>Vice Air · On this PC</small><h1>Playlists</h1>
<p>Pick a song to search for its title and artist. Choose the recording you want in the music player, then press Play.</p></header>
)VA";
    constexpr const char* labels[]={"Saved on PC","Mix 1","Mix 2","Mix 3"};
    for(size_t i=0;i<lists.size();++i){
        const auto& songs=lists[i].list();
        out+="<section><h2>";out+=labels[i];out+="<span>"+std::to_string(songs.size());
        out+=songs.size()==1?" track</span></h2>":" tracks</span></h2>";
        if(songs.empty())out+=i?"<p>Add a song to this mix in Vice Air to get started.</p>":"<p>Save a track in Vice Air to see it here.</p>";
        else{
            out+="<ol>\n";
            for(const auto& song:songs){
                out+="<li><div><strong><bdi>"+playlist_page::html(song.title)+"</bdi></strong>";
                if(!song.artist.empty())out+="<bdi>"+playlist_page::html(song.artist)+"</bdi>";
                out+="</div><a target=\"_blank\" rel=\"noopener noreferrer\" ";
                out+=song.youtube?"class=\"y\" href=\"https://music.youtube.com/search?q=":"href=\"https://open.spotify.com/search/";
                out+=playlist_page::encode(song.title);
                if(!song.artist.empty())out+="%20"+playlist_page::encode(song.artist);
                out+=song.youtube?"\">Search YouTube Music ↗</a></li>\n":"\">Search Spotify ↗</a></li>\n";
                if(out.size()>playlist_page::limit)return false;
            }
            out+="</ol>";
        }
        out+="</section>\n";
    }
    out+="<footer>Saved locally · Newest first. Only opening a search link sends the song title and artist to that service.</footer>\n";
    out+=playlist_page::end;
    return playlist_page::store(folder+L"\\Vice Air Playlists.html",out);
}catch(...){return false;}
} // namespace vicephone
