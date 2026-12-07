#include "bouncy/render.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <numbers>
#include <string>
#include <string_view>
namespace bouncy {
namespace {
struct Color{int r,g,b;};
constexpr Color bg{13,19,30}, panel{20,29,43}, border{67,88,109}, grid{43,60,77}, muted{148,170,190}, white{229,239,248}, cyan{78,219,225}, amber{247,183,95};
struct P{double x,y;}; struct Rect{int x,y,w,h;};
Color mix(Color a,Color b,double q){q=std::clamp(q,0.,1.);return {int(a.r+(b.r-a.r)*q),int(a.g+(b.g-a.g)*q),int(a.b+(b.b-a.b)*q)};}
struct Canvas {
    Frame& f;
    void pixel(int x,int y,Color c,double alpha=1){if(x<0||y<0||x>=f.width||y>=f.height)return;auto i=(static_cast<std::size_t>(y)*f.width+x)*3; if(alpha>=1){f.rgb[i]=c.r;f.rgb[i+1]=c.g;f.rgb[i+2]=c.b;}else if(alpha>0){f.rgb[i]=std::uint8_t(f.rgb[i]+(c.r-f.rgb[i])*alpha);f.rgb[i+1]=std::uint8_t(f.rgb[i+1]+(c.g-f.rgb[i+1])*alpha);f.rgb[i+2]=std::uint8_t(f.rgb[i+2]+(c.b-f.rgb[i+2])*alpha);}}
    void fill(Rect r,Color c){int x0=std::max(0,r.x),x1=std::min(f.width,r.x+r.w);if(x1<=x0)return;for(int y=std::max(0,r.y);y<std::min(f.height,r.y+r.h);++y){auto i=(static_cast<std::size_t>(y)*f.width+x0)*3;for(int x=x0;x<x1;++x){f.rgb[i++]=c.r;f.rgb[i++]=c.g;f.rgb[i++]=c.b;}}}
    void line(P a,P b,Color c,double width=1){double dx=b.x-a.x,dy=b.y-a.y;int n=std::max(1,int(std::ceil(std::max(std::abs(dx),std::abs(dy)))));for(int i=0;i<=n;++i){double x=a.x+dx*i/n,y=a.y+dy*i/n;int ix=int(std::floor(x)),iy=int(std::floor(y));double fx=x-ix,fy=y-iy;if(width>1){pixel(ix,iy,c);pixel(ix+1,iy,c,.65);pixel(ix,iy+1,c,.65);}else{pixel(ix,iy,c,(1-fx)*(1-fy));pixel(ix+1,iy,c,fx*(1-fy));pixel(ix,iy+1,c,(1-fx)*fy);pixel(ix+1,iy+1,c,fx*fy);}}}
    void outline(Rect r,Color c){line({double(r.x),double(r.y)},{double(r.x+r.w-1),double(r.y)},c);line({double(r.x),double(r.y+r.h-1)},{double(r.x+r.w-1),double(r.y+r.h-1)},c);line({double(r.x),double(r.y)},{double(r.x),double(r.y+r.h-1)},c);line({double(r.x+r.w-1),double(r.y)},{double(r.x+r.w-1),double(r.y+r.h-1)},c);}
    void sphere(P p,double radius){if(radius<=0){pixel(int(std::round(p.x)),int(std::round(p.y)),cyan);return;}for(int y=int(std::floor(p.y-radius-1));y<=int(std::ceil(p.y+radius+1));++y)for(int x=int(std::floor(p.x-radius-1));x<=int(std::ceil(p.x+radius+1));++x){double xx=(x+.5-p.x)/radius,yy=(y+.5-p.y)/radius,rr=xx*xx+yy*yy;double a=std::clamp(radius+.5-std::hypot(x+.5-p.x,y+.5-p.y),0.,1.);if(a<=0)continue;double z=std::sqrt(std::max(0.,1-rr));double lit=std::clamp(-.45*xx-.5*yy+.74*z,0.,1.);pixel(x,y,mix({24,111,141},{211,255,250},lit),a);}}
};
// Compact 5x7 uppercase bitmap font. Each character is seven 5-bit rows.
using Glyph=std::array<unsigned char,7>;
Glyph glyph(char c){switch(c){
#define G(ch,a,b,c,d,e,f,g) case ch:return {a,b,c,d,e,f,g};
G('A',14,17,17,31,17,17,17) G('B',30,17,17,30,17,17,30) G('C',14,17,16,16,16,17,14) G('D',30,17,17,17,17,17,30) G('E',31,16,16,30,16,16,31) G('F',31,16,16,30,16,16,16) G('G',14,17,16,23,17,17,15) G('H',17,17,17,31,17,17,17) G('I',14,4,4,4,4,4,14) G('J',7,2,2,2,18,18,12) G('K',17,18,20,24,20,18,17) G('L',16,16,16,16,16,16,31) G('M',17,27,21,21,17,17,17) G('N',17,25,21,19,17,17,17) G('O',14,17,17,17,17,17,14) G('P',30,17,17,30,16,16,16) G('Q',14,17,17,17,21,18,13) G('R',30,17,17,30,20,18,17) G('S',15,16,16,14,1,1,30) G('T',31,4,4,4,4,4,4) G('U',17,17,17,17,17,17,14) G('V',17,17,17,17,17,10,4) G('W',17,17,17,21,21,21,10) G('X',17,17,10,4,10,17,17) G('Y',17,17,10,4,4,4,4) G('Z',31,1,2,4,8,16,31)
G('0',14,17,19,21,25,17,14) G('1',4,12,4,4,4,4,14) G('2',14,17,1,2,4,8,31) G('3',30,1,1,14,1,1,30) G('4',2,6,10,18,31,2,2) G('5',31,16,16,30,1,1,30) G('6',14,16,16,30,17,17,14) G('7',31,1,2,4,8,8,8) G('8',14,17,17,14,17,17,14) G('9',14,17,17,15,1,1,14) G('.',0,0,0,0,0,12,12) G('-',0,0,0,31,0,0,0) G('+',0,4,4,31,4,4,0) G(':',0,12,12,0,12,12,0) G('/',1,2,2,4,8,8,16) G('(',2,4,8,8,8,4,2) G(')',8,4,2,2,2,4,8) G(',',0,0,0,0,0,12,8) G('=',0,0,31,0,31,0,0)
#undef G
 default:return {};}}
void text(Canvas& c,int x,int y,std::string_view s,Color color=white,int scale=1){for(char ch:s){if(ch>='a'&&ch<='z')ch-=32;auto g=glyph(ch);for(int j=0;j<7;++j)for(int i=0;i<5;++i)if(g[j]&(1<<(4-i)))c.fill({x+i*scale,y+j*scale,scale,scale},color);x+=6*scale;}}
std::string fmt(const char* pattern,double a){char b[96];std::snprintf(b,sizeof(b),pattern,a);return b;}
struct Projection {
    const Box& b; Rect r; int axis; double yaw,pitch,scale,ox,oy;
    P raw(const Vec3& v) const {double x=v[0]-(b.lo[0]+b.hi[0])/2,y=v[1]-(b.lo[1]+b.hi[1])/2,z=v[2]-(b.lo[2]+b.hi[2])/2;if(axis>=0)return {axis==0?x:z,-y};double u=std::cos(yaw)*x-std::sin(yaw)*z;double depth=std::sin(yaw)*x+std::cos(yaw)*z;return {u,-std::cos(pitch)*y+std::sin(pitch)*depth};}
    Projection(const Box& b_,Rect r_,int a,double y,double p):b(b_),r(r_),axis(a),yaw(y*std::numbers::pi/180),pitch(p*std::numbers::pi/180){double mx=0,my=0;for(int i=0;i<8;++i){Vec3 v;for(int j=0;j<3;++j)v[j]=(i&(1<<j))?b.hi[j]:b.lo[j];auto t=raw(v);mx=std::max(mx,std::abs(t.x));my=std::max(my,std::abs(t.y));}scale=std::min((r.w-44.)/(2*mx),(r.h-47.)/(2*my));ox=r.x+r.w*.5;oy=r.y+r.h*.5+9;}
    P project(const Vec3& v)const{auto p=raw(v);return {ox+scale*p.x,oy+scale*p.y};}
};
void draw_view(Canvas& c,Rect r,int axis,const PhysicsConfig& phys,const RenderConfig& rc,const Trajectory& traj,const State& s,double elapsed){
    c.fill(r,panel);c.outline(r,border);text(c,r.x+12,r.y+12,axis==0?"X / Y PROJECTION":axis==2?"Z / Y PROJECTION":"3D / ORTHOGRAPHIC",white,r.w>=300&&r.h>=240?2:1);
    const auto& b=phys.box;Projection proj(b,r,axis,rc.yaw,rc.pitch);
    auto line=[&](Vec3 a,Vec3 d,Color col,double w=1){c.line(proj.project(a),proj.project(d),col,w);};
    if(axis<0){
        for(int i=0;i<=10;++i){double q=i/10.;double x=std::lerp(b.lo[0],b.hi[0],q),z=std::lerp(b.lo[2],b.hi[2],q);line({x,b.lo[1],b.lo[2]},{x,b.lo[1],b.hi[2]},grid);line({b.lo[0],b.lo[1],z},{b.hi[0],b.lo[1],z},grid);}
        for(int i=0;i<8;++i){Vec3 a;for(int j=0;j<3;++j)a[j]=(i&(1<<j))?b.hi[j]:b.lo[j];for(int j=0;j<3;++j)if(!(i&(1<<j))){auto d=a;d[j]=b.hi[j];line(a,d,border,1.1);}}
        auto shadow=s.p;shadow[1]=b.lo[1];line(shadow,s.p,mix(grid,muted,.25));
        for(int j=0;j<3;++j){Vec3 a=b.lo;a[j]=b.hi[j];auto at=proj.project(a);text(c,int(at.x)+3,int(at.y)-8,j==0?"X":j==1?"Y":"Z",muted);}
    }else{
        Vec3 a=b.lo,d=b.lo;for(int i=0;i<=10;++i){double q=i/10.;a[axis]=d[axis]=std::lerp(b.lo[axis],b.hi[axis],q);a[1]=b.lo[1];d[1]=b.hi[1];line(a,d,i==0||i==10?border:grid);a[1]=d[1]=std::lerp(b.lo[1],b.hi[1],q);a[axis]=b.lo[axis];d[axis]=b.hi[axis];line(a,d,i==0||i==10?border:grid);}
        a=b.lo;auto pos=proj.project(a);text(c,int(pos.x),int(pos.y)+5,fmt("%.1f",b.lo[axis]),muted);a[axis]=b.hi[axis];pos=proj.project(a);auto val=fmt("%.1f",b.hi[axis]);text(c,int(pos.x)-int(val.size()*6),int(pos.y)+5,val,muted);a=b.lo;a[1]=b.hi[1];pos=proj.project(a);text(c,int(pos.x)+4,int(pos.y)+4,fmt("%.1f",b.hi[1]),muted);a[1]=b.lo[1];pos=proj.project(a);text(c,int(pos.x)+4,int(pos.y)-11,fmt("%.1f",b.lo[1]),muted);
    }
    if(rc.trail_seconds>0&&elapsed>0){double start=std::max(0.,elapsed-rc.trail_seconds);int n=std::max(1,std::min(300,int(std::ceil((elapsed-start)*120))));auto last=traj.at(traj.samples().front().t+start).p;for(int i=1;i<=n;++i){double q=double(i)/n;auto next=traj.at(traj.samples().front().t+std::lerp(start,elapsed,q)).p;line(last,next,mix(panel,cyan,.15+.65*q),1.25);last=next;}}
    c.sphere(proj.project(s.p),phys.radius*proj.scale);
}
}
Renderer::Renderer(PhysicsConfig p,RenderConfig r):p_(p),r_(r),frame_(r.width,r.height){validate(p_);validate(r_);}
void Renderer::rotate(double y,double p){r_.yaw=std::remainder(r_.yaw+y,360.);r_.pitch=std::clamp(r_.pitch+p,-89.,89.);}
const Frame& Renderer::draw(const Trajectory& tr,double elapsed){Canvas c{frame_};auto t0=tr.samples().front().t;auto s=tr.at(t0+elapsed);int w=frame_.width,h=frame_.height;const int scale=w>=900?2:1;
    c.fill({0,0,w,h},bg);text(c,16,12,"BOUNCYBOUNCY",white,scale);text(c,w-16-6*scale*int(fmt("T %.3f S",elapsed).size()),12,fmt("T %.3f S",elapsed),cyan,scale);
    int top=scale==2?49:35,foot=h-(scale==2?76:45),gap=10;int usable=foot-top;
    if(r_.view==View::dashboard){int left=int((w-42)*.66);draw_view(c,{16,top,left,usable},-1,p_,r_,tr,s,elapsed);int x=16+left+gap,rw=w-x-16,hh=(usable-gap)/2;draw_view(c,{x,top,rw,hh},0,p_,r_,tr,s,elapsed);draw_view(c,{x,top+hh+gap,rw,usable-hh-gap},2,p_,r_,tr,s,elapsed);}
    else if(r_.view==View::spatial)draw_view(c,{16,top,w-32,usable},-1,p_,r_,tr,s,elapsed);
    else{int half=(w-32-gap)/2;draw_view(c,{16,top,half,usable},0,p_,r_,tr,s,elapsed);draw_view(c,{16+half+gap,top,w-32-gap-half,usable},2,p_,r_,tr,s,elapsed);}
    int yy=foot+10;char b[180];std::snprintf(b,sizeof(b),"POS (M)  X %+.2f  Y %+.2f  Z %+.2f",s.p[0],s.p[1],s.p[2]);text(c,16,yy,b,muted,scale);
    std::snprintf(b,sizeof(b),"SPEED %.2f M/S    ENERGY %.2f J",speed(s),energy(s,p_));text(c,16,yy+(scale==2?19:13),b,white,scale);
    if(scale==2){std::snprintf(b,sizeof(b),"DT %.4f S    FPS %d    R %.2f M    E %.2f",p_.dt,r_.fps,p_.radius,p_.restitution);text(c,16,yy+38,b,muted,scale);}
    double fraction=std::clamp(elapsed/(tr.samples().back().t-t0),0.,1.);c.fill({16,h-9,w-32,3},border);c.fill({16,h-9,int((w-32)*fraction),3},cyan);return frame_;
}
}
