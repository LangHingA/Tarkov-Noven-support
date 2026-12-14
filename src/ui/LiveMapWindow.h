#pragma once
#include "ui/MapPage.h"
#include "data/AppSettings.h"

namespace noven::ui {
// 无所有者的独立窗口，主窗口最小化时仍可显示，不激活也不接收点击。
// An unowned window stays visible when the shell minimizes, without activation or mouse input.
class LiveMapWindow final {
    HWND window_{};
    Microsoft::WRL::ComPtr<ID2D1HwndRenderTarget> target_;
    Microsoft::WRL::ComPtr<ID2D1SolidColorBrush> brush_;
public:
    ~LiveMapWindow(){Close();}
    void Close(){
        brush_.Reset();target_.Reset();
        if(window_)DestroyWindow(window_);
        window_=nullptr;
    }
    static RECT Bounds(RECT screen,int corner,int size){
        const auto x=corner%2?screen.right-size-16:screen.left+16;
        const auto y=corner>=2?screen.bottom-size-16:screen.top+16;
        return {x,y,x+size,y+size};
    }
    // 游戏存在但已最小化时保持隐藏，只有游戏不存在才预览到 Noven 所在屏幕。
    // A minimized game hides the overlay. Only a missing game uses the shell monitor.
    static std::optional<RECT> Screen(HWND owner,HWND& game){
        game=FindWindowW(L"UnityWndClass",L"EscapeFromTarkov");
        if(!game)game=FindWindowW(L"UnityWndClass",L"Escape from Tarkov");
        if(!game){
            MONITORINFO info{sizeof(info)};
            if(!GetMonitorInfoW(MonitorFromWindow(owner,MONITOR_DEFAULTTONEAREST),&info))return {};
            return info.rcMonitor;
        }
        RECT client{};
        POINT origin{};
        if(!IsWindowVisible(game)||IsIconic(game)||!GetClientRect(game,&client)
            ||client.right<180||client.bottom<140||!ClientToScreen(game,&origin))return {};
        OffsetRect(&client,origin.x,origin.y);
        return client;
    }
    static RECT Bounds(RECT screen,const data::AppSettings& settings){
        const LONG w=screen.right-screen.left,h=screen.bottom-screen.top;
        if(!settings.mapFrame){
            const auto size=std::max(1,std::min({settings.mapSize,int(w)-32,int(h)-32}));
            return Bounds(screen,settings.mapCorner,size);
        }
        const auto frame=*settings.mapFrame;
        const auto width=std::min(w,LONG(frame.width)),height=std::min(h,LONG(frame.height));
        const auto left=screen.left+std::min(LONG(frame.x),w-width);
        const auto top=screen.top+std::min(LONG(frame.y),h-height);
        return {left,top,left+width,top+height};
    }
    bool Update(HWND owner,ID2D1Factory& factory,IDWriteTextFormat& font,const MapPage& map,const data::AppSettings& settings){
        HWND game{};
        const auto screen=Screen(owner,game);
        if(!screen){
            if(window_&&IsWindowVisible(window_))ShowWindow(window_,SW_HIDE);
            return true;
        }
        if(!window_){
            WNDCLASSW cls{};
            cls.lpfnWndProc=DefWindowProcW;
            cls.hInstance=GetModuleHandleW(nullptr);
            cls.lpszClassName=L"NovenLiveMap";
            if(!RegisterClassW(&cls)&&GetLastError()!=ERROR_CLASS_ALREADY_EXISTS)return false;
            window_=CreateWindowExW(WS_EX_TOPMOST|WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE|WS_EX_LAYERED|WS_EX_TRANSPARENT,
                cls.lpszClassName,L"Noven Live Map",WS_POPUP,0,0,1,1,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);
            if(!window_||!SetLayeredWindowAttributes(window_,0,240,LWA_ALPHA))return false;
        }
        const auto bounds=Bounds(*screen,settings);
        const auto width=bounds.right-bounds.left,height=bounds.bottom-bounds.top;
        RECT current{};GetWindowRect(window_,&current);
        if(!EqualRect(&current,&bounds)||!IsWindowVisible(window_)||GetForegroundWindow()==game)
            SetWindowPos(window_,HWND_TOPMOST,bounds.left,bounds.top,width,height,SWP_NOACTIVATE|SWP_SHOWWINDOW);
        const auto pixels=D2D1::SizeU(width,height);
        if(target_&&(target_->GetPixelSize().width!=pixels.width||target_->GetPixelSize().height!=pixels.height)&&FAILED(target_->Resize(pixels)))return false;
        if(!target_){
            auto properties=D2D1::RenderTargetProperties(D2D1_RENDER_TARGET_TYPE_SOFTWARE);
            properties.dpiX=properties.dpiY=96;
            if(FAILED(factory.CreateHwndRenderTarget(properties,D2D1::HwndRenderTargetProperties(window_,pixels),&target_))
                ||FAILED(target_->CreateSolidColorBrush(D2D1::ColorF(0xFFFFFF),&brush_)))return false;
        }
        target_->BeginDraw();
        map.DrawLiveMap(*target_.Get(),*brush_.Get(),font);
        if(FAILED(target_->EndDraw())){brush_.Reset();target_.Reset();}
        return true;
    }
};
}
