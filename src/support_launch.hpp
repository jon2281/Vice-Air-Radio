// Only the paired, local executable can be opened, and only after a pause action.
#pragma once
#include "support_menu.hpp"
#include "support_hash.hpp"
#include <bcrypt.h>
#include <array>
namespace va_support {
inline std::wstring appFolder(){
    HMODULE self=nullptr;
    static int anchor;
    if(!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,reinterpret_cast<LPCWSTR>(&anchor),&self))return {};
    return folderOf(self);
}
inline bool paired(HANDLE h){
    LARGE_INTEGER size{};
    if(!GetFileSizeEx(h,&size)||size.QuadPart!=expectedSize||size.QuadPart<1024||size.QuadPart>1048576)return false;
    BCRYPT_ALG_HANDLE alg=nullptr;
    BCRYPT_HASH_HANDLE hash=nullptr;
    std::array<UCHAR,32> digest{};
    bool ok=BCryptOpenAlgorithmProvider(&alg,BCRYPT_SHA256_ALGORITHM,nullptr,0)>=0 &&
        BCryptCreateHash(alg,&hash,nullptr,0,nullptr,0,0)>=0;
    UCHAR buf[8192]{};LONGLONG read=0;
    while(ok && read<size.QuadPart){
        DWORD n=0;
        ok=ReadFile(h,buf,sizeof(buf),&n,nullptr)&&n>0&&BCryptHashData(hash,buf,n,0)>=0;
        read+=n;
    }
    ok=ok&&read==size.QuadPart&&BCryptFinishHash(hash,digest.data(),32,0)>=0&&digest==expectedDigest;
    if(hash)BCryptDestroyHash(hash);
    if(alg)BCryptCloseAlgorithmProvider(alg,0);
    return ok;
}
inline bool installed(){
    auto dir=appFolder();
    return !dir.empty() && file(dir+L"\\ViceReport.exe");
}
inline bool openReview(uint64_t mark) {
    if(!mark)return false;
    const auto dir=appFolder();
    if(dir.empty())return false;
    const auto exe=dir+L"\\ViceReport.exe";
    if(!file(exe))return false;
    auto cmd=L"\""+exe+L"\" --review "+std::to_wstring(GetCurrentProcessId())+L" "+std::to_wstring(mark);
    HANDLE h=CreateFileW(exe.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(h==INVALID_HANDLE_VALUE)return false;
    STARTUPINFOW si{};si.cb=sizeof(si);PROCESS_INFORMATION pi{};
    const bool ok=paired(h)&&CreateProcessW(exe.c_str(),&cmd[0],nullptr,nullptr,FALSE,0,nullptr,dir.c_str(),&si,&pi);
    CloseHandle(h);
    if(ok){CloseHandle(pi.hThread);CloseHandle(pi.hProcess);}
    return ok;
}
}
