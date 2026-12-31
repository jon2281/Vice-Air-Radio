#pragma once
#include <windows.h>
#include <algorithm>
#include <set>
#include <tuple>
#include <utility>
#include <string>
#include <vector>

namespace vicephone {
struct Favorite {
    bool youtube;
    std::string title,artist;
};

// Local bookmarks only. A title and artist are not account track IDs.
// The first line identifies the format. The remaining fields are UTF-8,
// with \t, \r, \n and \\ escapes. Newest first, one record per line.
struct Favorites {
private:
    static constexpr size_t maxBytes=4u*1024u*1024u, maxRows=10000, maxField=4096;
    static constexpr const char* header="source\ttitle\tartist\n";
    std::wstring file;
    std::string original;
    std::vector<Favorite> rows;

    struct Handle {
        HANDLE h=INVALID_HANDLE_VALUE;
        Handle()=default;
        Handle(const Handle&)=delete;
        ~Handle(){close();}
        void close(){if(h!=INVALID_HANDLE_VALUE){CloseHandle(h);h=INVALID_HANDLE_VALUE;}}
    };
    static bool equal(const Favorite& a,const Favorite& b){
        return a.youtube==b.youtube && a.title==b.title && a.artist==b.artist;
    }
    static bool valid(const std::string& s){
        if(s.empty())return true;
        if(s.size()>maxField || !MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,s.data(),int(s.size()),nullptr,0))return false;
        for(unsigned char c:s)if(c==127 || (c<32 && c!='\n' && c!='\r' && c!='\t'))return false;
        return true;
    }
    static bool valid(const Favorite& f){
        return valid(f.title) && valid(f.artist) && f.title.find_first_not_of(" \t\r\n")!=std::string::npos;
    }
    static std::string escape(const std::string& s){
        std::string out;
        for(char c:s){
            switch(c){
                case '\\':out+="\\\\";break;
                case '\t':out+="\\t";break;
                case '\r':out+="\\r";break;
                case '\n':out+="\\n";break;
                default:
                    if(out.empty() && (c=='=' || c=='+' || c=='-' || c=='@'))out+='\\';
                    out+=c;
            }
        }
        return out;
    }
    static bool decode(const std::string& s,std::string& out){
        for(size_t i=0;i<s.size();++i){
            const char c=s[i];
            if(c!='\\'){
                if(c=='\t' || c=='\r' || c=='\n')return false;
                out+=c;
            }else{
                if(++i==s.size())return false;
                switch(s[i]){
                    case '\\':out+='\\';break;
                    case 't':out+='\t';break;
                    case 'r':out+='\r';break;
                    case 'n':out+='\n';break;
                    case '=':case '+':case '-':case '@':
                        if(!out.empty())return false;
                        out+=s[i];break;
                    default:return false;
                }
            }
            if(out.size()>maxField)return false;
        }
        return true;
    }
    static bool read(const std::wstring& path,Handle& in,std::string& bytes){
        in.h=CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_DELETE,nullptr,
                         OPEN_EXISTING,FILE_FLAG_OPEN_REPARSE_POINT,nullptr);
        if(in.h==INVALID_HANDLE_VALUE)return GetLastError()==ERROR_FILE_NOT_FOUND;
        BY_HANDLE_FILE_INFORMATION info{};
        if(GetFileType(in.h)!=FILE_TYPE_DISK || !GetFileInformationByHandle(in.h,&info) ||
           (info.dwFileAttributes&(FILE_ATTRIBUTE_REPARSE_POINT|FILE_ATTRIBUTE_DIRECTORY)) ||
           info.nFileSizeHigh || !info.nFileSizeLow || info.nFileSizeLow>maxBytes)return false;
        bytes.resize(info.nFileSizeLow);
        DWORD got=0;
        return ReadFile(in.h,bytes.data(),DWORD(bytes.size()),&got,nullptr) && got==bytes.size();
    }
    static bool parse(const std::string& bytes,std::vector<Favorite>& into){
        if(bytes.empty())return true; // absent only, zero-length files fail read()
        if(bytes.compare(0,std::char_traits<char>::length(header),header)!=0)return false;
        size_t i=std::char_traits<char>::length(header);
        std::set<std::tuple<bool,std::string,std::string>> seen;
        while(i<bytes.size()){
            const auto end=bytes.find('\n',i);
            if(end==std::string::npos || end-i>maxField*4+32 || into.size()>=maxRows)return false;
            const auto line=bytes.substr(i,end-i);
            const auto p=line.find('\t');
            if(p==std::string::npos)return false;
            const auto q=line.find('\t',p+1);
            if(q==std::string::npos)return false;
            const auto name=line.substr(0,p);
            if(name!="Spotify" && name!="YouTube Music")return false;
            Favorite f{name=="YouTube Music",{},{}};
            if(!decode(line.substr(p+1,q-p-1),f.title) || !decode(line.substr(q+1),f.artist) ||
               !valid(f) || !seen.emplace(f.youtube,f.title,f.artist).second)return false;
            into.push_back(std::move(f));
            i=end+1;
        }
        return true;
    }
    bool save(const std::string& bytes){
        // Serialize competing instances and hold the old file against writes.
        // A stale instance refuses to overwrite any external edits.
        Handle lock,in,out;
        const auto lockPath=file+L".lock";
        lock.h=CreateFileW(lockPath.c_str(),GENERIC_WRITE|DELETE,0,nullptr,CREATE_NEW,
                           FILE_ATTRIBUTE_TEMPORARY|FILE_FLAG_DELETE_ON_CLOSE,nullptr);
        if(lock.h==INVALID_HANDLE_VALUE)return false;
        std::string current;
        if(!read(file,in,current) || current!=original)return false;
        const auto tmp=file+L"."+std::to_wstring(GetCurrentProcessId())+L"."+std::to_wstring(GetTickCount64())+L".tmp";
        out.h=CreateFileW(tmp.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
        if(out.h==INVALID_HANDLE_VALUE)return false;
        DWORD written=0;
        const bool ok=WriteFile(out.h,bytes.data(),DWORD(bytes.size()),&written,nullptr) &&
                      written==bytes.size() && FlushFileBuffers(out.h);
        out.close();
        in.close(); // MoveFileEx requires the old target closed, still protected by .lock
        if(ok && MoveFileExW(tmp.c_str(),file.c_str(),MOVEFILE_WRITE_THROUGH |
                              (current.empty()?0:MOVEFILE_REPLACE_EXISTING)))return true;
        DeleteFileW(tmp.c_str()); // only our exclusively created temporary
        return false;
    }
public:
    bool load(const std::wstring& folder,unsigned slot=0) noexcept try {
        if(slot>3 || folder.empty() || folder.find(L'\0')!=std::wstring::npos)return false;
        auto path=slot==0 ? folder+L"\\vice-air-favorites.tsv"
                          : folder+L"\\vice-air-mix-"+std::to_wstring(slot)+L".tsv";
        if(!file.empty())return path==file;
        std::vector<Favorite> parsed;
        Handle in;
        std::string bytes;
        if(!read(path,in,bytes) || !parse(bytes,parsed))return false;
        file.swap(path);original.swap(bytes);rows.swap(parsed);return true;
    } catch(...){return false;}
    const std::vector<Favorite>& list()const noexcept{return rows;}
    bool has(const Favorite& f)const {
        return std::any_of(rows.begin(),rows.end(),[&](const Favorite& r){return equal(r,f);});
    }
    bool toggle(const Favorite& f) noexcept try{
        if(file.empty() || !valid(f))return false;
        auto next=rows;
        auto it=std::find_if(next.begin(),next.end(),[&](const Favorite& r){return equal(r,f);});
        if(it==next.end()){
            if(next.size()>=maxRows)return false;
            next.insert(next.begin(),f);
        }else next.erase(it);
        std::string bytes=header;
        for(const auto& r:next){
            bytes+=r.youtube?"YouTube Music\t":"Spotify\t";
            bytes+=escape(r.title)+'\t'+escape(r.artist)+'\n';
            if(bytes.size()>maxBytes)return false;
        }
        if(!save(bytes))return false;
        rows.swap(next);original.swap(bytes);return true;
    }catch(...){return false;}
};
} // namespace vicephone
