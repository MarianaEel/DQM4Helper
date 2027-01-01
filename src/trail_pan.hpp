#pragma once

namespace hud {
// A top-down DIB lets GDI+ draw once and GDI copy a clipped rectangle while
// the mouse moves. Its size depends on the viewport, never on the tree depth.
struct TrailSurface {
    HDC dc=nullptr;
    HBITMAP bitmap=nullptr;
    HGDIOBJ previous=nullptr;
    void* pixels=nullptr;
    int w=0,h=0;
    TrailSurface()=default;
    TrailSurface(const TrailSurface&)=delete;
    TrailSurface& operator=(const TrailSurface&)=delete;
    ~TrailSurface(){clear();}
    void clear(){
        if(previous)SelectObject(dc,previous);
        if(bitmap)DeleteObject(bitmap);
        if(dc)DeleteDC(dc);
        previous=nullptr;bitmap=nullptr;dc=nullptr;pixels=nullptr;w=h=0;
    }
    bool size(int width,int height){
        if(width<=0 || height<=0 || int64_t(width)*height>16000000)return false;
        if(w==width && h==height)return true;
        clear();
        dc=CreateCompatibleDC(nullptr);
        if(!dc)return false;
        BITMAPINFO info{};
        auto& b=info.bmiHeader;
        b.biSize=sizeof(b);b.biWidth=width;b.biHeight=-height;b.biPlanes=1;b.biBitCount=32;
        bitmap=CreateDIBSection(dc,&info,DIB_RGB_COLORS,&pixels,nullptr,0);
        if(!bitmap || !pixels || !(previous=SelectObject(dc,bitmap))){clear();return false;}
        w=width;h=height;return true;
    }
    template<class Draw> bool render(float dpi,Draw draw){
        GdiFlush();
        Bitmap image(w,h,w*4,PixelFormat32bppPARGB,static_cast<BYTE*>(pixels));
        if(image.GetLastStatus()!=Ok)return false;
        Graphics g(&image);
        if(g.ScaleTransform(dpi,dpi)!=Ok)return false;
        draw(g);
        return true;
    }
};
}
