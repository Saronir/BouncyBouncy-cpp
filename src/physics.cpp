#include "bouncy/physics.hpp"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <limits>
#include <locale>
#include <stdexcept>
#include <utility>
namespace bouncy {
void validate(const PhysicsConfig& c) {
    auto finite=[](double v){return std::isfinite(v);};
    if (!finite(c.dt)||c.dt<=0||!finite(c.duration)||c.duration<=0 || c.duration/c.dt>1e7 ||
        !finite(c.radius)||c.radius<0||!finite(c.restitution)||c.restitution<0||c.restitution>1||
        !finite(c.rest_speed)||c.rest_speed<0||!finite(c.mass)||c.mass<=0||!finite(c.initial.t)||
        !finite(c.initial.t+c.duration)||c.initial.t+c.dt<=c.initial.t)
        throw std::invalid_argument("Invalid physics configuration (maximum 10 million integration steps)");
    for (int i=0;i<3;++i) {
        if (!finite(c.initial.p[i])||!finite(c.initial.v[i])||!finite(c.initial.a[i])||
            !finite(c.box.lo[i])||!finite(c.box.hi[i])||!finite(c.box.hi[i]-c.box.lo[i])||
            !(c.box.lo[i]+c.radius<c.box.hi[i]-c.radius))
            throw std::invalid_argument("Invalid initial state or box: ball must fit on every axis");
    }
}
Classical::Classical(PhysicsConfig c):c_(std::move(c)){validate(c_);}
void Classical::resolve(State& s) const {
    for (int i=0;i<3;++i) {
        double lower=c_.box.lo[i]+c_.radius, upper=c_.box.hi[i]-c_.radius;
        auto& p=s.p[i]; auto& v=s.v[i]; const auto a=s.a[i];
        if (p<=lower) { p=lower; if(v<0) v*=-c_.restitution; if(a<0&&v>=0&&v<=c_.rest_speed) v=0; }
        else if(p>=upper) { p=upper; if(v>0) v*=-c_.restitution; if(a>0&&v<=0&&-v<=c_.rest_speed) v=0; }
    }
}
void Classical::step(State& s,double h) const {
    if(!std::isfinite(h)||h<=0) throw std::invalid_argument("Invalid integration step");
    for(int i=0;i<3;++i){s.p[i]+=s.v[i]*h+0.5*s.a[i]*h*h; s.v[i]+=s.a[i]*h;
        if(!std::isfinite(s.p[i])||!std::isfinite(s.v[i])) throw std::runtime_error("Nonfinite integration result");}
    const double next=s.t+h;
    if(!std::isfinite(next)||next<=s.t) throw std::runtime_error("Time step cannot advance timestamp");
    s.t=next; resolve(s);
}
Trajectory Classical::run() const {
    const double ratio=c_.duration/c_.dt;
    const double nearest=std::round(ratio);
    const bool integral=nearest>=1 && std::abs(ratio-nearest)<=1e-10;
    const auto full=static_cast<std::size_t>(integral?nearest:std::floor(ratio));
    std::vector<State> data; data.reserve(full+2);
    State s=c_.initial; resolve(s); data.push_back(s);
    for(std::size_t i=0;i<full;++i){step(s,c_.dt); data.push_back(s);}
    if(!integral){const double tail=c_.duration-full*c_.dt; if(tail>0){step(s,tail);data.push_back(s);}}
    return Trajectory(std::move(data));
}
Trajectory::Trajectory(std::vector<State> s):samples_(std::move(s)) {
    if(samples_.empty()) throw std::invalid_argument("Empty trajectory");
    for(std::size_t i=0;i<samples_.size();++i) {
        if(!std::isfinite(samples_[i].t)||(i&&samples_[i].t<=samples_[i-1].t)) throw std::invalid_argument("Invalid trajectory times");
        for(int j=0;j<3;++j) if(!std::isfinite(samples_[i].p[j])||!std::isfinite(samples_[i].v[j])||!std::isfinite(samples_[i].a[j])) throw std::invalid_argument("Nonfinite trajectory");
    }
}
State Trajectory::at(double t) const {
    if(!std::isfinite(t)) throw std::invalid_argument("Invalid sample time");
    if(t<=samples_.front().t)return samples_.front();
    if(t>=samples_.back().t)return samples_.back();
    auto b=std::lower_bound(samples_.begin(),samples_.end(),t,[](const State& s,double time){return s.t<time;});
    if(b->t==t)return *b;
    auto a=b-1; const double q=(t-a->t)/(b->t-a->t); State s=*a; s.t=t;
    for(int i=0;i<3;++i){s.p[i]=std::lerp(a->p[i],b->p[i],q); s.v[i]=std::lerp(a->v[i],b->v[i],q); s.a[i]=std::lerp(a->a[i],b->a[i],q);}
    return s;
}
void Trajectory::save(const std::filesystem::path& path) const {
    std::ofstream f(path); f.imbue(std::locale::classic()); f<<std::setprecision(17);
    if(!f) throw std::runtime_error("Cannot open trajectory: "+path.string());
    for(const auto& s:samples_){for(double x:s.p)f<<x<<' ';for(double x:s.v)f<<x<<' ';for(double x:s.a)f<<x<<' ';f<<s.t<<'\n';}
    f.close(); if(!f)throw std::runtime_error("Trajectory write failed: "+path.string());
}
double speed(const State& s){return std::hypot(s.v[0],s.v[1],s.v[2]);}
double energy(const State& s,const PhysicsConfig& c){double v=speed(s),potential=0;for(int i=0;i<3;++i)potential-=c.mass*s.a[i]*(s.p[i]-c.box.lo[i]);return .5*c.mass*v*v+potential;}
}
