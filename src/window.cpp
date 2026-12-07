#include "bouncy/window.hpp"
#include <stdexcept>
#ifdef BOUNCY_X11
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>
#include <bit>
#include <cstdlib>
#include <cstring>
namespace bouncy {
struct Window::Impl {Display* d=nullptr;::Window win=0;GC gc=nullptr;XImage* image=nullptr;Atom close{};int w=0,h=0;
~Impl(){if(image)XDestroyImage(image);if(gc)XFreeGC(d,gc);if(win)XDestroyWindow(d,win);if(d)XCloseDisplay(d);}};
Window::Window(int w,int h):impl_(std::make_unique<Impl>()){
    auto& a=*impl_;a.w=w;a.h=h;a.d=XOpenDisplay(nullptr);if(!a.d)throw std::runtime_error("Cannot open X11 display; use --headless for export");int screen=DefaultScreen(a.d);auto visual=DefaultVisual(a.d,screen);
    if(visual->c_class!=TrueColor)throw std::runtime_error("An X11 TrueColor visual is required");
    a.win=XCreateSimpleWindow(a.d,RootWindow(a.d,screen),0,0,w,h,0,0,0);XStoreName(a.d,a.win,"BouncyBouncy | Space pause, R restart, arrows camera, A/D seek, Esc quit");
    XSizeHints hints{};hints.flags=PMinSize|PMaxSize;hints.min_width=hints.max_width=w;hints.min_height=hints.max_height=h;XSetWMNormalHints(a.d,a.win,&hints);
    a.close=XInternAtom(a.d,"WM_DELETE_WINDOW",False);XSetWMProtocols(a.d,a.win,&a.close,1);XSelectInput(a.d,a.win,ExposureMask|KeyPressMask|StructureNotifyMask);a.gc=XCreateGC(a.d,a.win,0,nullptr);
    a.image=XCreateImage(a.d,visual,DefaultDepth(a.d,screen),ZPixmap,0,nullptr,w,h,32,0);if(!a.image)throw std::runtime_error("Cannot create X11 image");a.image->data=static_cast<char*>(std::calloc(a.image->bytes_per_line,h));if(!a.image->data)throw std::bad_alloc();XMapWindow(a.d,a.win);XFlush(a.d);
}
Window::~Window()=default;
WindowInput Window::poll(){auto& a=*impl_;WindowInput result;while(XPending(a.d)){XEvent e;XNextEvent(a.d,&e);if(e.type==ClientMessage&&static_cast<Atom>(e.xclient.data.l[0])==a.close)result.close=true;else if(e.type==DestroyNotify){result.close=true;a.win=0;}else if(e.type==KeyPress){switch(XLookupKeysym(&e.xkey,0)){case XK_Escape:case XK_q:result.close=true;break;case XK_space:result.pause=!result.pause;break;case XK_r:result.restart=true;break;case XK_Left:result.yaw-=5;break;case XK_Right:result.yaw+=5;break;case XK_Up:result.pitch+=5;break;case XK_Down:result.pitch-=5;break;case XK_a:result.seek-=.5;break;case XK_d:result.seek+=.5;break;default:break;}}}return result;}
void Window::present(const Frame& f){auto& a=*impl_;if(!a.win)return;if(f.width!=a.w||f.height!=a.h)throw std::runtime_error("Window frame dimensions changed");auto* im=a.image;auto scale=[](unsigned char c,unsigned long mask){if(!mask)return 0UL;int shift=std::countr_zero(mask);return ((static_cast<unsigned long>(c)*(mask>>shift)/255)<<shift)&mask;};
    const bool fast=im->bits_per_pixel==32&&im->byte_order==LSBFirst&&im->red_mask==0xff0000&&im->green_mask==0xff00&&im->blue_mask==0xff;
    for(int y=0;y<a.h;++y){const auto* p=f.rgb.data()+static_cast<std::size_t>(y)*a.w*3;auto* dest=reinterpret_cast<unsigned char*>(im->data+y*im->bytes_per_line);for(int x=0;x<a.w;++x,p+=3){if(fast){dest[4*x]=p[2];dest[4*x+1]=p[1];dest[4*x+2]=p[0];dest[4*x+3]=0;}else XPutPixel(im,x,y,scale(p[0],im->red_mask)|scale(p[1],im->green_mask)|scale(p[2],im->blue_mask));}}
    XPutImage(a.d,a.win,a.gc,im,0,0,0,0,a.w,a.h);XFlush(a.d);
}
}
#else
namespace bouncy {struct Window::Impl{};Window::Window(int,int){throw std::runtime_error("Built without X11 support; use --headless or rebuild with libx11-dev");}Window::~Window()=default;WindowInput Window::poll(){return {};}void Window::present(const Frame&){} }
#endif
