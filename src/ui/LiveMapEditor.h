#pragma once
#include "ui/LiveMapWindow.h"
#include "ui/localization/LocalizationService.h"
#include <windowsx.h>

namespace noven::ui {
// 遮罩和地图使用同一客户区坐标，拖动只更新草稿。
// The backdrop and draft share client coordinates. Dragging only changes the draft.
class LiveMapEditor final {
    HWND hwnd_{},backdrop_{},owner_{};
    // 只给背景加透明度，地图和操作按钮保持不透明。
    // Clip the opaque editor to the map, above a separate translucent input shield.
    bool ClipFrame(){
        const auto region=CreateRectRgnIndirect(&frame_);
        if(!region)return false;
        if(SetWindowRgn(hwnd_,region,TRUE))return true;
        DeleteObject(region);return false;
    }
    RECT limit_{},frame_{},start_{};
    POINT anchor_{};
    bool resize_{};
    enum {Left=1,Right=2,Top=4,Bottom=8,Move=16,Confirm=32,Cancel=64};
    int drag_{};
    const MapPage* map_{};
    Microsoft::WRL::ComPtr<IDWriteTextFormat> font_;
    Microsoft::WRL::ComPtr<ID2D1HwndRenderTarget> target_;
    Microsoft::WRL::ComPtr<ID2D1SolidColorBrush> brush_;
    std::function<void(std::optional<data::AppSettings::MapFrame>)> done_;

    RECT Button(bool confirm) const{
        const LONG cx=(frame_.left+frame_.right)/2,cy=(frame_.top+frame_.bottom)/2;
        const LONG width=std::min(124L,(frame_.right-frame_.left-40)/2);
        const LONG left=confirm?cx-7-width:cx+7;
        return {left,cy-25,left+width,cy+25};
    }
    int Hit(POINT p) const{
        if(!PtInRect(&frame_,p))return 0;
        const auto ok=Button(true),cancel=Button(false);
        if(PtInRect(&ok,p))return Confirm;
        if(PtInRect(&cancel,p))return Cancel;
        if(!resize_)return Move;
        return (p.x<frame_.left+12?Left:p.x>=frame_.right-12?Right:0)
            |(p.y<frame_.top+12?Top:p.y>=frame_.bottom-12?Bottom:0);
    }
    void Drag(POINT p){
        const LONG dx=p.x-anchor_.x,dy=p.y-anchor_.y;
        frame_=start_;
        if(drag_==Move){
            OffsetRect(&frame_,std::clamp(dx,limit_.left-start_.left,limit_.right-start_.right),
                std::clamp(dy,limit_.top-start_.top,limit_.bottom-start_.bottom));
        }else{
            if(drag_&Left)frame_.left=std::clamp(start_.left+dx,limit_.left,start_.right-180);
            if(drag_&Right)frame_.right=std::clamp(start_.right+dx,start_.left+180,limit_.right);
            if(drag_&Top)frame_.top=std::clamp(start_.top+dy,limit_.top,start_.bottom-140);
            if(drag_&Bottom)frame_.bottom=std::clamp(start_.bottom+dy,start_.top+140,limit_.bottom);
        }
        if(!ClipFrame())PostMessageW(hwnd_,WM_CLOSE,0,0);
        InvalidateRect(hwnd_,nullptr,FALSE);
    }
    void Paint(){
        auto& t=*target_.Get();
        t.BeginDraw();t.Clear(D2D1::ColorF(0x000000));
        const float w=float(frame_.right-frame_.left),h=float(frame_.bottom-frame_.top);
        t.PushAxisAlignedClip({float(frame_.left),float(frame_.top),float(frame_.right),float(frame_.bottom)},D2D1_ANTIALIAS_MODE_ALIASED);
        t.SetTransform(D2D1::Matrix3x2F::Translation(float(frame_.left),float(frame_.top)));
        auto& f=*font_.Get();
        map_->DrawLiveMap(t,*brush_.Get(),f,{w,h});
        t.SetTransform(D2D1::Matrix3x2F::Identity());t.PopAxisAlignedClip();
        UiCanvas c{t,*brush_.Get(),f,f,f,f,f};
        const auto gold=D2D1::ColorF(0xDBB56F),dark=D2D1::ColorF(0x24211E);
        brush_->SetColor(gold);
        t.DrawRectangle({float(frame_.left+1),float(frame_.top+1),float(frame_.right-1),float(frame_.bottom-1)},brush_.Get(),2);
        if(resize_)for(auto x:{frame_.left+5,(frame_.left+frame_.right)/2,frame_.right-5})
            for(auto y:{frame_.top+5,(frame_.top+frame_.bottom)/2,frame_.bottom-5})
                if(x!= (frame_.left+frame_.right)/2||y!=(frame_.top+frame_.bottom)/2)
                    c.Fill({float(x-5),float(y-5),float(x+5),float(y+5)},gold);
        for(bool ok:{true,false}){
            const auto b=Button(ok);
            const D2D1_RECT_F r{float(b.left),float(b.top),float(b.right),float(b.bottom)};
            c.Round(r,10,dark);
            brush_->SetColor(gold);
            t.DrawRoundedRectangle(D2D1::RoundedRect(r,10,10),brush_.Get(),1.5F);
            c.CenteredText(Tr(ok?"map.confirm":"dialog.cancel"),f,r,gold);
        }
        if(FAILED(t.EndDraw()))PostMessageW(hwnd_,WM_CLOSE,0,0);
    }
    void Finish(bool save){
        auto done=std::move(done_);
        Close();
        if(done){
            std::optional<data::AppSettings::MapFrame> result;
            if(save)result.emplace(int(frame_.left-limit_.left),int(frame_.top-limit_.top),
                int(frame_.right-frame_.left),int(frame_.bottom-frame_.top));
            done(result);
        }
    }
    void Follow(){
        HWND game{};
        const auto screen=LiveMapWindow::Screen(owner_,game);
        if(!screen){
            if(GetCapture()==hwnd_)ReleaseCapture();
            ShowWindow(hwnd_,SW_HIDE);ShowWindow(backdrop_,SW_HIDE);
            return;
        }
        RECT current{};GetWindowRect(backdrop_,&current);
        if(EqualRect(&current,&*screen)&&IsWindowVisible(hwnd_))return;
        if(GetCapture()==hwnd_)ReleaseCapture();
        const auto w=screen->right-screen->left,h=screen->bottom-screen->top;
        if(w!=limit_.right||h!=limit_.bottom){
            limit_={0,0,w,h};
            const auto width=std::min(w,frame_.right-frame_.left),height=std::min(h,frame_.bottom-frame_.top);
            const auto left=std::min(frame_.left,w-width),top=std::min(frame_.top,h-height);
            frame_={left,top,left+width,top+height};
            if(FAILED(target_->Resize(D2D1::SizeU(w,h)))||!ClipFrame()){Finish(false);return;}
        }
        for(auto window:{backdrop_,hwnd_})
            SetWindowPos(window,HWND_TOPMOST,screen->left,screen->top,w,h,SWP_NOACTIVATE|SWP_SHOWWINDOW);
        InvalidateRect(hwnd_,nullptr,FALSE);
    }
    static LRESULT CALLBACK Proc(HWND hwnd,UINT msg,WPARAM key,LPARAM lp){
        auto* self=reinterpret_cast<LiveMapEditor*>(GetWindowLongPtrW(hwnd,GWLP_USERDATA));
        if(!self)return DefWindowProcW(hwnd,msg,key,lp);
        auto& e=*self;
        POINT p{GET_X_LPARAM(lp),GET_Y_LPARAM(lp)};
        switch(msg){
        case WM_TIMER:e.Follow();return 0;
        case WM_PAINT:{PAINTSTRUCT ps{};BeginPaint(hwnd,&ps);e.Paint();EndPaint(hwnd,&ps);return 0;}
        case WM_SETCURSOR:{
            GetCursorPos(&p);ScreenToClient(hwnd,&p);
            const auto hit=e.drag_?e.drag_:e.Hit(p);
            auto cursor=IDC_ARROW;
            if(hit==Move)cursor=IDC_SIZEALL;
            else if(hit==Confirm||hit==Cancel)cursor=IDC_HAND;
            else if(hit==Left||hit==Right)cursor=IDC_SIZEWE;
            else if(hit==Top||hit==Bottom)cursor=IDC_SIZENS;
            else if(hit)cursor=hit==(Left|Top)||hit==(Right|Bottom)?IDC_SIZENWSE:IDC_SIZENESW;
            SetCursor(LoadCursorW(nullptr,cursor));return TRUE;
        }
        case WM_LBUTTONDOWN:
            e.drag_=e.Hit(p);e.start_=e.frame_;e.anchor_=p;
            if(e.drag_)SetCapture(hwnd);
            return 0;
        case WM_MOUSEMOVE:
            if(e.drag_&&e.drag_<Confirm)e.Drag(p);
            return 0;
        case WM_CAPTURECHANGED:e.drag_=0;return 0;
        case WM_LBUTTONUP:{
            const int action=e.drag_;
            if(action&&action<Confirm)e.Drag(p);
            if(GetCapture()==hwnd)ReleaseCapture();
            if(action>=Confirm&&action==e.Hit(p))e.Finish(action==Confirm);
            return 0;
        }
        case WM_KEYDOWN:if(key==VK_ESCAPE)e.Finish(false);return 0;
        case WM_DISPLAYCHANGE:case WM_CLOSE:e.Finish(false);return 0;
        }
        return DefWindowProcW(hwnd,msg,key,lp);
    }
public:
    ~LiveMapEditor(){Close();}
    bool Active() const{return hwnd_!=nullptr;}
    void Close(){
        if(hwnd_){
            SetWindowLongPtrW(hwnd_,GWLP_USERDATA,0);
            DestroyWindow(hwnd_);hwnd_=nullptr;
        }
        if(backdrop_){DestroyWindow(backdrop_);backdrop_=nullptr;}
        brush_.Reset();target_.Reset();font_.Reset();drag_=0;
    }
    bool Open(HWND owner,bool resize,ID2D1Factory& factory,IDWriteTextFormat& font,const MapPage& map,
              const data::AppSettings& settings,decltype(done_) done){
        if(Active())return false;
        HWND game{};
        owner_=owner;
        const auto screen=LiveMapWindow::Screen(owner,game);
        if(!screen)return false;
        const auto x=screen->left,y=screen->top,w=screen->right-x,h=screen->bottom-y;
        limit_={0,0,w,h};
        frame_=LiveMapWindow::Bounds(limit_,settings);
        if(frame_.right-frame_.left<180||frame_.bottom-frame_.top<140)return false;
        WNDCLASSW cls{};cls.lpfnWndProc=Proc;cls.hInstance=GetModuleHandleW(nullptr);
        cls.lpszClassName=L"NovenLiveMapEditor";
        if(!RegisterClassW(&cls)&&GetLastError()!=ERROR_CLASS_ALREADY_EXISTS)return false;
        WNDCLASSW shade{};
        shade.hInstance=cls.hInstance;shade.lpfnWndProc=DefWindowProcW;
        shade.hbrBackground=static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH));
        shade.hCursor=LoadCursorW(nullptr,IDC_ARROW);
        shade.lpszClassName=L"NovenLiveMapBackdrop";
        if(!RegisterClassW(&shade)&&GetLastError()!=ERROR_CLASS_ALREADY_EXISTS)return false;
        backdrop_=CreateWindowExW(WS_EX_TOPMOST|WS_EX_TOOLWINDOW|WS_EX_LAYERED|WS_EX_NOACTIVATE,
            shade.lpszClassName,L"",WS_POPUP,x,y,w,h,owner,nullptr,cls.hInstance,nullptr);
        if(!backdrop_||!SetLayeredWindowAttributes(backdrop_,0,128,LWA_ALPHA)){Close();return false;}
        hwnd_=CreateWindowExW(WS_EX_TOPMOST|WS_EX_TOOLWINDOW,cls.lpszClassName,L"Noven Map Editor",
            WS_POPUP,x,y,w,h,backdrop_,nullptr,cls.hInstance,nullptr);
        if(!hwnd_||!ClipFrame()){Close();return false;}
        auto props=D2D1::RenderTargetProperties();props.dpiX=props.dpiY=96;
        if(FAILED(factory.CreateHwndRenderTarget(props,D2D1::HwndRenderTargetProperties(hwnd_,D2D1::SizeU(w,h)),&target_))
            ||FAILED(target_->CreateSolidColorBrush(D2D1::ColorF(0),&brush_))){Close();return false;}
        resize_=resize;map_=&map;font_=&font;done_=std::move(done);
        SetWindowLongPtrW(hwnd_,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(this));
        SetTimer(hwnd_,1,100,nullptr);
        ShowWindow(backdrop_,SW_SHOWNOACTIVATE);UpdateWindow(backdrop_);
        ShowWindow(hwnd_,SW_SHOW);SetFocus(hwnd_);UpdateWindow(hwnd_);
        return true;
    }
};
}
