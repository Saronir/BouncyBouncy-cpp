#include "bouncy/config.hpp"
#include "bouncy/physics.hpp"
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
using namespace bouncy;
void require(bool cond,const char* msg){if(!cond)throw std::runtime_error(msg);}
void near(double a,double b,double e=1e-12){require(std::abs(a-b)<=e,"Numerical mismatch");}
int main(){try{
    PhysicsConfig c;Classical m(c);auto tr=m.run();require(tr.samples().size()==10001,"Wrong number of samples");auto s=tr.samples()[1];near(s.p[0],.006);near(s.p[1],.002995095);near(s.v[1],2.99019);near(s.t,.001);near(tr.samples().back().p[0],9.6358249999999838,1e-10);near(tr.samples().back().p[1],-8.150949589329935,1e-10);near(tr.samples().back().p[2],-.6569479312502038,1e-10);
    for(const auto& state:tr.samples())for(int j=0;j<3;++j)require(state.p[j]>=c.box.lo[j]+c.radius-1e-12&&state.p[j]<=c.box.hi[j]-c.radius+1e-12,"Escaped box");
    State impact;impact.p={-11,11,11};impact.v={-4,4,4};m.resolve(impact);near(impact.p[0],-9.85);near(impact.v[0],3.4);near(impact.v[1],-3.4);near(impact.v[2],-3.4);
    State rest;rest.p[1]=-9.85;rest.v[1]=0;m.step(rest,.001);near(rest.p[1],-9.85);near(rest.v[1],0);
    auto interp=tr.at(.0005);near(interp.p[0],.003);near(interp.t,.0005);near(tr.at(-1).t,0);near(tr.at(20).t,tr.samples().back().t);
    c.duration=.0025;auto partial=Classical(c).run();require(partial.samples().size()==4,"Partial step missing");near(partial.samples().back().t,.0025);
    c.duration=.00001;require(Classical(c).run().samples().size()==2,"Sub-step duration missing");
    c.radius=20;bool rejected=false;try{Classical invalid(c);}catch(const std::invalid_argument&){rejected=true;}require(rejected,"Invalid radius accepted");
    auto config=load_config("simulation.xml");near(config.physics.restitution,.85);near(config.physics.initial.v[2],11);require(config.render.fps==60,"Wrong XML FPS");
    std::cout<<"Physics and configuration tests passed\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
