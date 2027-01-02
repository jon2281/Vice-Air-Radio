#pragma once
#include <windows.h>
#include <bcrypt.h>
#include <array>
#include <memory>
#include <new>
#pragma comment(lib, "bcrypt.lib")

namespace fm::pause_row {
// The tested VISE releases pass a top-level selection returning zero on
// to the game's Settings action. Some older builds also report ABI 1.10
// but swallow that press. Only opt in for an exact release and ABI pair.
// Read the installed core once at startup, never on the audio thread.
inline bool matches_ordered_host(const wchar_t* path, unsigned abi_minor) noexcept {
    constexpr std::array<UCHAR,32> release110{
        0xf4,0xa7,0xce,0xf1,0x2f,0xe1,0xa8,0x0e,0x9c,0xb8,0x91,0xea,0x06,0x06,0x01,0xc2,
        0xd2,0xc4,0xe4,0x10,0x7c,0x10,0x55,0x7b,0x32,0x22,0xb7,0xdc,0x42,0xfc,0xf3,0xbc};
    constexpr std::array<UCHAR,32> release120{
        0xbb,0xb8,0xb3,0x06,0xed,0x88,0x6c,0xd3,0x09,0x22,0xf2,0xfb,0xd8,0x3b,0xc2,0x85,
        0xbd,0xf7,0x99,0x7b,0x7f,0x33,0xa9,0x5a,0x94,0x73,0x45,0xb5,0x41,0xe2,0xb1,0x8e};
    constexpr std::array<UCHAR,32> release121{
        0xef,0x20,0x56,0x65,0x9f,0xea,0xb5,0x99,0x6b,0xb1,0xc9,0x84,0x1c,0xc8,0x47,0x73,
        0x5b,0xaa,0x44,0x22,0xe0,0xe7,0x1f,0x9a,0x4d,0x4e,0x04,0x1b,0x7d,0x3d,0xf8,0x18};
    constexpr std::array<UCHAR,32> release122{
        0xa6,0x65,0x15,0x56,0xd2,0x8a,0x47,0xe8,0x85,0xc6,0x46,0xd3,0x9a,0x01,0x26,0xf8,
        0x0b,0xf2,0x6d,0xf4,0x68,0x03,0x0c,0xbd,0x03,0x4b,0x14,0xec,0x56,0xa4,0x55,0xa9};
    constexpr std::array<UCHAR,32> release125{
        0xeb,0xc2,0x90,0xb3,0x69,0x71,0xd0,0x10,0x66,0x39,0x91,0x1d,0x39,0x04,0x4f,0x9e,
        0x47,0x8d,0xde,0xe5,0xd0,0x5d,0x3f,0xf5,0xa4,0x24,0x35,0x3c,0x08,0x4d,0xd8,0x45};
    if (abi_minor!=10 && abi_minor!=11) return false;
    HANDLE file=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_DELETE,nullptr,
                            OPEN_EXISTING,FILE_FLAG_SEQUENTIAL_SCAN,nullptr);
    if(file==INVALID_HANDLE_VALUE)return false;
    LARGE_INTEGER size{};
    const bool sized=GetFileSizeEx(file,&size)!=0;
    // VISE 1.2.0 through 1.2.2 and 1.2.5 share ABI 1.11. Use the exact signed release
    // and ABI pair. Any other core retains the normal fallback path.
    const std::array<UCHAR,32>* expected=nullptr;
    if (sized && abi_minor==10 && size.QuadPart==4295168) expected=&release110;
    if (sized && abi_minor==11) {
        if (size.QuadPart==4414464) expected=&release120;
        if (size.QuadPart==4449792) expected=&release121;
        if (size.QuadPart==4469248) expected=&release122;
        if (size.QuadPart==4574208) expected=&release125;
    }
    if(!expected){ CloseHandle(file); return false; }
    const DWORD length=static_cast<DWORD>(size.QuadPart);
    std::unique_ptr<UCHAR[]> data(new(std::nothrow) UCHAR[length]);
    DWORD count=0;
    const bool loaded=data && ReadFile(file,data.get(),length,&count,nullptr) && count==length;
    CloseHandle(file);
    if(!loaded)return false;
    BCRYPT_ALG_HANDLE sha{};
    if(BCryptOpenAlgorithmProvider(&sha,BCRYPT_SHA256_ALGORITHM,nullptr,0)<0)return false;
    std::array<UCHAR,32> digest{};
    const auto status=BCryptHash(sha,nullptr,0,data.get(),length,digest.data(),32);
    BCryptCloseAlgorithmProvider(sha,0);
    return status>=0 && digest==*expected;
}
inline bool ordered_host(unsigned abi_minor) noexcept {
    HMODULE module=GetModuleHandleW(L"vise_core.dll");
    if(!module)return false;
    wchar_t path[1024]{};
    const auto count=GetModuleFileNameW(module,path,1024);
    return count && count<1024 && matches_ordered_host(path,abi_minor);
}
}
