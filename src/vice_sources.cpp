// Standalone local editor. No account or network access.
#include "vice_stations.hpp"
#include <shellapi.h>
#include <vector>
#include <fstream>
#include <memory>
#pragma comment(linker,"\"/manifestdependency:type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")
namespace {
namespace fs=std::filesystem;
using namespace viceair::stations;
const COLORREF ink=RGB(23,30,55),accent=RGB(254,93,144),muted=RGB(69,81,105);
std::wstring wide(const std::string& s){
    int n=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,s.c_str(),-1,nullptr,0);
    if(!n)return {};
    std::wstring out(n,0);MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,s.c_str(),-1,out.data(),n);out.pop_back();return out;
}
std::string utf(HWND w,int id){
    wchar_t value[2202]{};GetDlgItemTextW(w,id,value,2202);
    int n=WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,value,-1,nullptr,0,nullptr,nullptr);
    if(!n)return {};
    std::string result(n,0);
    WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,value,-1,result.data(),n,nullptr,nullptr);
    result.pop_back();return strip(result);
}
struct App {
    fs::path path;
    std::wstring profile;
    HFONT h1=nullptr,small=nullptr;
    HBRUSH top=CreateSolidBrush(ink),pink=CreateSolidBrush(accent),edge=CreateSolidBrush(RGB(161,171,188));
    bool error=false;
    ~App(){DeleteObject(h1);DeleteObject(small);DeleteObject(top);DeleteObject(pink);DeleteObject(edge);}
    void note(HWND w,const std::wstring& msg,bool warn=false){
        error=warn;SetDlgItemTextW(w,213,msg.c_str());
    }
    bool refresh(HWND w){
        std::string file;
        if(!fm::menu::read_file(path,file) || file.size()>1024*1024){
            note(w,L"Could not read this profile’s station list.",true);return false;
        }
        HWND list=GetDlgItem(w,204);
        SendMessageW(list,LB_RESETCONTENT,0,0);
        for(const auto& r:existing(file)){
            auto label=wide(r.name);
            SendMessageW(list,LB_ADDSTRING,0,reinterpret_cast<LPARAM>(label.c_str()));
        }
        note(w,L"In game, open Custom Radio Settings  ›  Music sources  ›  Your sources  ›  Refresh new stations.");
        return true;
    }
    void add(HWND w){
        const auto name=utf(w,208),url=utf(w,210);
        if(name.empty()){note(w,L"Enter a short station name.",true);if(IsWindowVisible(w))SetFocus(GetDlgItem(w,208));return;}
        Item entry;
        std::string why=candidate(name+"="+url,entry);
        if(why.empty() && (entry.name!=name || name.find('=')!=name.npos))why="Use a name without an equals sign.";
        if(why.empty())why=append(path,entry);
        if(!why.empty()){note(w,wide(why),true);return;}
        SetDlgItemTextW(w,208,L"");SetDlgItemTextW(w,210,L"");
        if(refresh(w)){
            HWND list=GetDlgItem(w,204);
            SendMessageW(list,LB_SETCURSEL,SendMessageW(list,LB_GETCOUNT,0,0)-1,0);
            note(w,L"Saved. In Your sources, choose Refresh new stations. Older builds load new stations on restart.");
        }
        if(IsWindowVisible(w))SetFocus(GetDlgItem(w,208));
    }
};
INT_PTR CALLBACK window(HWND w,UINT m,WPARAM a,LPARAM b){
    if(m==WM_INITDIALOG)SetWindowLongPtrW(w,DWLP_USER,b);
    auto* app=reinterpret_cast<App*>(GetWindowLongPtrW(w,DWLP_USER));
    if(!app)return FALSE;
    if(m==WM_INITDIALOG){
        SetDlgItemTextW(w,202,app->profile.c_str());
        LOGFONTW f{};
        GetObjectW(reinterpret_cast<HFONT>(SendMessageW(w,WM_GETFONT,0,0)),sizeof(f),&f);
        f.lfWeight=FW_SEMIBOLD;
        app->small=CreateFontIndirectW(&f);f.lfHeight=MulDiv(f.lfHeight,14,10);app->h1=CreateFontIndirectW(&f);
        for(auto i:{201,202,203,206,207,209})
            SendDlgItemMessageW(w,i,WM_SETFONT,reinterpret_cast<WPARAM>((i==203 || i==206)?app->h1:app->small),TRUE);
        SendDlgItemMessageW(w,204,LB_SETITEMHEIGHT,0,UINT(-f.lfHeight+8));
        SendDlgItemMessageW(w,208,EM_SETLIMITTEXT,128,0);
        SendDlgItemMessageW(w,210,EM_SETLIMITTEXT,2180,0);
        app->refresh(w);
        PostMessageW(w,WM_NEXTDLGCTL,reinterpret_cast<WPARAM>(GetDlgItem(w,208)),TRUE);
        return TRUE;
    }
    if(m==WM_ERASEBKGND){
        HDC dc=reinterpret_cast<HDC>(a);
        RECT r{},head{0,0,452,29};GetClientRect(w,&r);MapDialogRect(w,&head);
        FillRect(dc,&r,static_cast<HBRUSH>(GetStockObject(WHITE_BRUSH)));
        head.right=r.right;FillRect(dc,&head,app->top);
        RECT line{0,head.bottom,r.right,head.bottom+3};FillRect(dc,&line,app->pink);
        for(const int field:{208,210}){
            RECT border{};GetWindowRect(GetDlgItem(w,field),&border);
            MapWindowPoints(nullptr,w,reinterpret_cast<POINT*>(&border),2);
            InflateRect(&border,1,1);
            FrameRect(dc,&border,app->edge);
        }
        return TRUE;
    }
    if(m==WM_CTLCOLORSTATIC || m==WM_CTLCOLORDLG){
        HDC dc=reinterpret_cast<HDC>(a);
        const int id=GetDlgCtrlID(reinterpret_cast<HWND>(b));
        const bool bar=id==201 || id==202;
        SetTextColor(dc,bar?(id==201?RGB(255,155,187):RGB(245,247,255)):
            (id==213 && app->error)?RGB(177,28,65):id>=211?muted:ink);
        SetBkColor(dc,bar?ink:RGB(255,255,255));
        return reinterpret_cast<INT_PTR>(bar?app->top:GetStockObject(WHITE_BRUSH));
    }
    if(m==WM_CLOSE || (m==WM_COMMAND && LOWORD(a)==IDCANCEL)){EndDialog(w,0);return TRUE;}
    if(m==WM_COMMAND && HIWORD(a)==BN_CLICKED){
        if(LOWORD(a)==205){app->refresh(w);return TRUE;}
        if(LOWORD(a)==212 || LOWORD(a)==IDOK){app->add(w);return TRUE;}
    }
    return FALSE;
}
}
int WINAPI wWinMain(HINSTANCE h,HINSTANCE,LPWSTR,int){
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    int count=0;auto argv=CommandLineToArgvW(GetCommandLineW(),&count);
    if(!argv || count<1)return 1;
    App app;
    const auto folder=count==2?fs::path(argv[1]):fs::path(argv[0]).parent_path().parent_path();
    LocalFree(argv);
    std::error_code ec;
    if(!folder.is_absolute() || folder.wstring().starts_with(L"\\\\") ||
       !fs::is_regular_file(folder/L"radio.ini",ec) || !fs::is_regular_file(folder/L"streams.txt",ec)){
        MessageBoxW(nullptr,L"Start the game with Vice Air once, then open Vice Air Sources from the installed radio tools folder.",L"Vice Air Sources",MB_ICONWARNING);return 2;
    }
    app.path=folder/L"streams.txt";app.profile=folder.parent_path().parent_path().filename().wstring();
    return int(DialogBoxParamW(h,MAKEINTRESOURCEW(101),nullptr,window,reinterpret_cast<LPARAM>(&app)));
}
