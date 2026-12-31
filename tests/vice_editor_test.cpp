// Use only the hidden test dialog and an isolated, artificial station list.
#include "../src/vice_sources.cpp"
#include <cassert>
#include <cstdio>

static void render(HWND w,const fs::path& output){
    RECT r{};
    GetClientRect(w,&r);
    const int width=r.right, height=r.bottom;
    assert(width>0 && height>0 && width<5000 && height<5000);
    BITMAPINFO bi{};
    auto& h=bi.bmiHeader;
    h.biSize=sizeof h;h.biWidth=width;h.biHeight=height;
    h.biPlanes=1;h.biBitCount=32;h.biCompression=BI_RGB;
    h.biSizeImage=width*height*4;
    void* pixels=nullptr;
    HDC dc=CreateCompatibleDC(nullptr);
    auto bmp=CreateDIBSection(dc,&bi,DIB_RGB_COLORS,&pixels,nullptr,0);
    assert(bmp && pixels);
    auto orig=SelectObject(dc,bmp);
    SendMessageW(w,WM_ERASEBKGND,WPARAM(dc),0);
    for(HWND child=GetWindow(w,GW_CHILD);child;child=GetWindow(child,GW_HWNDNEXT)){
        RECT b{};GetWindowRect(child,&b);MapWindowPoints(nullptr,w,reinterpret_cast<POINT*>(&b),2);
        assert(b.top>=0 && b.left>=0 && b.bottom<=height && b.right<=width);
        auto save=SaveDC(dc);
        SetViewportOrgEx(dc,b.left,b.top,nullptr);
        IntersectClipRect(dc,0,0,b.right-b.left,b.bottom-b.top);
        SendMessageW(child,WM_PRINT,WPARAM(dc),PRF_ERASEBKGND|PRF_CLIENT|PRF_NONCLIENT);
        RestoreDC(dc,save);
    }
    GdiFlush();
    BITMAPFILEHEADER fh{};fh.bfType=0x4d42;
    fh.bfOffBits=sizeof fh+sizeof h;fh.bfSize=fh.bfOffBits+h.biSizeImage;
    std::ofstream out(output,std::ios::binary);
    out.write(reinterpret_cast<const char*>(&fh),sizeof fh);
    out.write(reinterpret_cast<const char*>(&h),sizeof h);
    out.write(static_cast<const char*>(pixels),h.biSizeImage);
    assert(out.good());
    SelectObject(dc,orig);DeleteObject(bmp);DeleteDC(dc);
}

int wmain(int argc,wchar_t** argv){
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    const auto dir=fs::temp_directory_path()/(L"ViceAir-Dialog-"+std::to_wstring(GetCurrentProcessId())+L"-"+std::to_wstring(GetTickCount64()));
    assert(fs::create_directory(dir));
    App app;app.path=dir/L"streams.txt";app.profile=L"Vice Air sample";
    const std::string original="BBC 1Xtra=https://one.example.test/live\nKISSTORY=https://two.example.test/live\n";
    {std::ofstream f(app.path,std::ios::binary);f<<original;}
    HWND w=CreateDialogParamW(GetModuleHandleW(nullptr),MAKEINTRESOURCEW(101),nullptr,window,reinterpret_cast<LPARAM>(&app));
    assert(w && !IsWindowVisible(w) && !app.error && utf(w,202)=="Vice Air sample");
    auto count=[&]{return SendDlgItemMessageW(w,204,LB_GETCOUNT,0,0);};
    auto press=[&](int id){SendMessageW(w,WM_COMMAND,MAKEWPARAM(id,BN_CLICKED),0);};
    assert(count()==2);
    press(212);assert(app.error && count()==2);
    SetDlgItemTextW(w,208,L"Océan FM");
    SetDlgItemTextW(w,210,L"file:///tmp/file");press(IDOK);
    assert(app.error && count()==2);
    press(205);assert(!app.error && count()==2 && utf(w,208)=="Océan FM");
    SetDlgItemTextW(w,210,L"https://radio.example.test/live");
    if(argc==2)render(w,argv[1]);
    press(212);
    assert(!app.error && count()==3 && utf(w,208).empty() && utf(w,210).empty());
    assert(SendDlgItemMessageW(w,204,LB_GETCURSEL,0,0)==2);
    SetDlgItemTextW(w,208,L"Duplicate");
    SetDlgItemTextW(w,210,L"https://radio.example.test/live");press(IDOK);
    assert(app.error && count()==3);
    SetDlgItemTextW(w,210,L"https://other.example.test/stream");
    DestroyWindow(w);
    std::string old,now;
    assert(fm::menu::read_file(app.path,now) && now==original+"Océan FM=https://radio.example.test/live\n");
    assert(fm::menu::read_file(dir/L"streams.txt.before-menu",old) && old==original);
    fs::remove_all(dir);
    std::puts("PASS hidden editor, labels, fields, refresh, invalid, Unicode, duplicate, backup, close without saving");
}
