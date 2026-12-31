// A user-selected RadioWeb song may be loaded before Chrome publishes a
// media session. This single, narrow action runs on the media worker only.
// No global media buttons, URL reads, navigation or song picks.
#include "web_launch.hpp"
#include <array>
#include <bcrypt.h>
#include <oleauto.h>
#include <UIAutomation.h>
#include <wrl/client.h>
namespace fm::radio_web {
namespace {
using Microsoft::WRL::ComPtr;
using Element=ComPtr<IUIAutomationElement>;
using Condition=ComPtr<IUIAutomationCondition>;
bool matchWindow(HWND w,DWORD expected) noexcept {
    DWORD pid=0;
    wchar_t cls[80]{},title[1024]{};
    return GetWindowThreadProcessId(w,&pid) && pid==expected &&
        !GetWindow(w,GW_OWNER) && IsWindowVisible(w) &&
        GetClassNameW(w,cls,80)>0 && !wcscmp(cls,L"Chrome_WidgetWin_1") &&
        GetWindowTextW(w,title,1024)>0 && vice_transport::playerWindow(title);
}
struct Matches { DWORD pid; HWND handle{}; int count=0; };
BOOL CALLBACK collect(HWND w,LPARAM param){
    auto& m=*reinterpret_cast<Matches*>(param);
    if(matchWindow(w,m.pid)){m.handle=w;++m.count;}
    return m.count<=1;
}
Condition by(IUIAutomation* ui,PROPERTYID prop,const wchar_t* value){
    Condition result;
    VARIANT v{};v.vt=VT_BSTR;v.bstrVal=SysAllocString(value);
    if(v.bstrVal)ui->CreatePropertyCondition(prop,v,&result);
    VariantClear(&v);return result;
}
Condition role(IUIAutomation* ui,int value){
    Condition result;
    VARIANT v{};v.vt=VT_I4;v.lVal=value;
    ui->CreatePropertyCondition(UIA_ControlTypePropertyId,v,&result);return result;
}
Element one(const Element& root,const Condition& condition,bool& multiple){
    if(!root || !condition)return {};
    ComPtr<IUIAutomationElementArray> items;
    int n=0;
    if(FAILED(root->FindAll(TreeScope_Descendants,condition.Get(),&items)) || !items ||
       FAILED(items->get_Length(&n)))return {};
    if(n>1)multiple=true;
    Element child;
    if(n==1)items->GetElement(0,&child);
    return child;
}
bool label(const Element& e,bool (*test)(std::wstring_view)){
    if(!e)return false;
    BSTR s=nullptr;
    const bool ok=SUCCEEDED(e->get_CurrentName(&s)) && s && test(std::wstring_view(s,SysStringLen(s)));
    SysFreeString(s);return ok;
}
bool hasSong(IUIAutomation* ui,const Element& bar){
    const auto c=role(ui,UIA_TextControlTypeId);
    ComPtr<IUIAutomationElementArray> a;
    int n=0;
    if(!bar || !c || FAILED(bar->FindAll(TreeScope_Descendants,c.Get(),&a)) || !a ||
       FAILED(a->get_Length(&n)) || n>100)return false;
    for(int i=0;i<n;++i){
        Element item;
        if(SUCCEEDED(a->GetElement(i,&item)) && label(item,vice_transport::durationLabel))return true;
    }
    return false;
}
}
Click startLoadedPlayer(Binding b,const std::function<bool()>& stillAllowed) noexcept {
    try{
        if(!valid(b) || !stillAllowed())return Click::changed;
        Matches m{b.pid};
        EnumWindows(collect,reinterpret_cast<LPARAM>(&m));
        if(m.count!=1)return m.count ? Click::ambiguous : Click::unavailable;
        ComPtr<IUIAutomation> u;
        if(FAILED(CoCreateInstance(__uuidof(CUIAutomation8),nullptr,CLSCTX_INPROC_SERVER,
                                  IID_PPV_ARGS(&u))) || !u)return Click::unavailable;
        ComPtr<IUIAutomation2> bounded;
        if(SUCCEEDED(u.As(&bounded))){
            bounded->put_ConnectionTimeout(1200);
            bounded->put_TransactionTimeout(1800);
        }
        Element root;
        if(FAILED(u->ElementFromHandle(m.handle,&root)) || !root)return Click::unavailable;
        auto roleBar=role(u.Get(),UIA_ToolBarControlTypeId);
        auto player=by(u.Get(),UIA_NamePropertyId,L"Player bar");
        Condition both;
        if(!roleBar || !player || FAILED(u->CreateAndCondition(roleBar.Get(),player.Get(),&both)))
            return Click::unavailable;
        bool multiple=false;
        const auto bar=one(root,both,multiple);
        auto group=one(bar,by(u.Get(),UIA_AutomationIdPropertyId,L"play-pause-button"),multiple);
        auto button=one(group,role(u.Get(),UIA_ButtonControlTypeId),multiple);
        if(multiple)return Click::ambiguous;
        if(!label(group,vice_transport::playLabel) || !label(button,vice_transport::playLabel) ||
           !hasSong(u.Get(),bar))return Click::unavailable;
        ComPtr<IUIAutomationInvokePattern> action;
        BOOL enabled=FALSE;
        if(FAILED(button->GetCurrentPatternAs(UIA_InvokePatternId,IID_PPV_ARGS(&action))) || !action ||
           FAILED(button->get_CurrentIsEnabled(&enabled)) || !enabled)return Click::unavailable;
        Matches check{b.pid};
        EnumWindows(collect,reinterpret_cast<LPARAM>(&check));
        if(check.count!=1 || check.handle!=m.handle || !same_binding(b,from_shortcut()) ||
           !stillAllowed() || !label(group,vice_transport::playLabel) ||
           !label(button,vice_transport::playLabel) || !matchWindow(m.handle,b.pid))
            return Click::changed;
        // An unacknowledged invoke may still have reached Chrome. Do not retry it.
        return SUCCEEDED(action->Invoke())?Click::sent:Click::declined;
    }catch(...){return Click::unavailable;}
}
// Only the installed copy of the RadioWeb helper shipped with this preview.
// Never resolve a shortcut, a browser association, a command in PATH or a URL
// from a playlist. Hold the file against replacement until CreateProcess.
template<class Spawn>
static Open openChecked(const std::function<bool()>& stillAllowed,Spawn spawn) noexcept {
    try{
        if(!stillAllowed())return Open::changed;
        if(from_shortcut().pid)return Open::alreadyOpen;
        wchar_t base[MAX_PATH]{};
        const DWORD len=GetEnvironmentVariableW(L"LOCALAPPDATA",base,MAX_PATH);
        if(len<3 || len>=MAX_PATH || base[1]!=L':' || base[2]!=L'\\')return Open::unavailable;
        std::wstring folder=std::wstring(base)+L"\\RadioWeb";
        std::wstring exe=folder+L"\\RadioWeb.exe";
        // Keep a present legacy helper authoritative. A broken or changed
        // installation must fail its validation, never silently switch copies.
        if(GetFileAttributesW(exe.c_str())==INVALID_FILE_ATTRIBUTES){
            const DWORD error=GetLastError();
            if(error!=ERROR_FILE_NOT_FOUND && error!=ERROR_PATH_NOT_FOUND)return Open::unavailable;
            folder=radioHelperFolder();
            if(folder.empty())return Open::unavailable;
            exe=folder+L"\\RadioWeb.exe";
        }
        if(exe.size()>=MAX_PATH)return Open::unavailable;
        struct ReadLock {
            HANDLE value;
            ~ReadLock(){if(value!=INVALID_HANDLE_VALUE)CloseHandle(value);}
        } file{CreateFileW(exe.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,
                           FILE_FLAG_OPEN_REPARSE_POINT,nullptr)};
        LARGE_INTEGER size{};
        std::array<UCHAR,4608> contents{};
        DWORD read=0;
        BY_HANDLE_FILE_INFORMATION attr{};
        if(file.value==INVALID_HANDLE_VALUE || GetFileType(file.value)!=FILE_TYPE_DISK ||
           !GetFileInformationByHandle(file.value,&attr) ||
           (attr.dwFileAttributes&(FILE_ATTRIBUTE_REPARSE_POINT|FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_OFFLINE)) ||
           !GetFileSizeEx(file.value,&size) || size.QuadPart!=contents.size() ||
           !ReadFile(file.value,contents.data(),DWORD(contents.size()),&read,nullptr) ||
           read!=contents.size())return Open::unavailable;
        constexpr std::array<UCHAR,32> known{
            0x80,0x21,0x6c,0xb9,0x5b,0x2e,0x5e,0x16,0xdb,0x4d,0xd1,0xe7,0xa2,0x78,0xdf,0x90,
            0x01,0x47,0x39,0x17,0xfb,0x94,0x71,0x86,0x4d,0xed,0x57,0xf3,0x82,0x38,0x16,0x7e};
        std::array<UCHAR,32> hash{};
        if(BCryptHash(BCRYPT_SHA256_ALG_HANDLE,nullptr,0,contents.data(),read,hash.data(),ULONG(hash.size()))<0 ||
           hash!=known)return Open::unavailable;
        if(from_shortcut().pid)return Open::alreadyOpen;
        if(!stillAllowed())return Open::changed;
        return spawn(exe,folder)?Open::started:Open::unavailable;
    }catch(...){return Open::unavailable;}
}
Open openInstalledPlayer(const std::function<bool()>& stillAllowed) noexcept {
    return openChecked(stillAllowed,[](const std::wstring& exe,const std::wstring& folder){
        STARTUPINFOW si{};si.cb=sizeof si;si.dwFlags=STARTF_USESHOWWINDOW;si.wShowWindow=SW_SHOWNOACTIVATE;
        PROCESS_INFORMATION proc{};
        std::wstring cmd=L"\""+exe+L"\"";
        if(!CreateProcessW(exe.c_str(),cmd.data(),nullptr,nullptr,FALSE,CREATE_DEFAULT_ERROR_MODE,
                           nullptr,folder.c_str(),&si,&proc))return false;
        CloseHandle(proc.hThread);CloseHandle(proc.hProcess);
        return true;
    });
}
} // namespace fm::radio_web
