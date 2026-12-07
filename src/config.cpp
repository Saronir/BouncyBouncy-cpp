#include "bouncy/config.hpp"
#include <libxml/parser.h>
#include <libxml/tree.h>
#include <cmath>
#include <memory>
#include <stdexcept>
#include <string_view>
namespace bouncy {
namespace {
using Node=xmlNode*;
std::string name(Node n){return reinterpret_cast<const char*>(n->name);}
std::string attr(Node n,const char* key,const std::string& fallback=""){
    auto* p=xmlGetProp(n,BAD_CAST key);if(!p)return fallback; std::string s(reinterpret_cast<char*>(p));xmlFree(p);return s;
}
std::string content(Node n){auto* p=xmlNodeGetContent(n);std::string s=p?reinterpret_cast<char*>(p):"";if(p)xmlFree(p);return s;}
double num(std::string s){std::size_t end=0;double v;try{v=std::stod(s,&end);}catch(...){throw std::runtime_error("Invalid number: "+s);}if(s.find_first_not_of(" \t\r\n",end)!=std::string::npos||!std::isfinite(v))throw std::runtime_error("Invalid number: "+s);return v;}
int integer(const std::string& s){double v=num(s);if(v!=std::floor(v)||v<1||v>16384)throw std::runtime_error("Invalid positive integer: "+s);return static_cast<int>(v);}
bool boolean(std::string s){auto a=s.find_first_not_of(" \t\r\n");auto b=s.find_last_not_of(" \t\r\n");s=a==std::string::npos?"":s.substr(a,b-a+1);if(s=="true"||s=="1")return true;if(s=="false"||s=="0")return false;throw std::runtime_error("Invalid boolean: "+s);}
void vector(Node n,Vec3& v){const char* keys[]={"x","y","z"};for(int i=0;i<3;++i){auto x=attr(n,keys[i]);if(!x.empty())v[i]=num(x);}}
template<class F> void children(Node n,F f){for(auto* x=n->children;x;x=x->next)if(x->type==XML_ELEMENT_NODE)f(x,name(x));}
[[noreturn]] void unknown(Node n){throw std::runtime_error("Unknown XML element: "+name(n));}
}
View parse_view(const std::string& s){if(s=="2D"||s=="2d")return View::dual;if(s=="3D"||s=="3d")return View::spatial;if(s=="Dashboard"||s=="dashboard")return View::dashboard;throw std::runtime_error("Unknown rendering mode: "+s);}
void validate(const RenderConfig& c){if(c.width<480||c.height<320||c.width>3840||c.height>2160||c.width%2||c.height%2||c.fps<1||c.fps>120||!std::isfinite(c.speed)||c.speed<=0||!std::isfinite(c.trail_seconds)||c.trail_seconds<0||c.trail_seconds>60||!std::isfinite(c.yaw)||!std::isfinite(c.pitch)||std::abs(c.pitch)>89)throw std::runtime_error("Invalid render configuration (even 480x320 through 3840x2160, FPS 1-120, trail 0-60s, pitch +/-89)");}
Config load_config(const std::filesystem::path& path){
    std::unique_ptr<xmlDoc,decltype(&xmlFreeDoc)> doc(xmlReadFile(path.c_str(),nullptr,XML_PARSE_NONET|XML_PARSE_NOBLANKS),xmlFreeDoc);
    if(!doc)throw std::runtime_error("Cannot read XML: "+path.string());
    if(doc->intSubset||doc->extSubset)throw std::runtime_error("DTD declarations are not supported");
    Node root=xmlDocGetRootElement(doc.get());if(!root||name(root)!="Simulation")throw std::runtime_error("Expected <Simulation> root");
    Config c; auto& p=c.physics;auto& r=c.render;
    children(root,[&](Node n,const std::string& k){
        if(k=="Physics")children(n,[&](Node x,const std::string& a){if(a=="TimeStep")p.dt=num(content(x));else if(a=="Duration")p.duration=num(content(x));else if(a=="Gravity"||a=="Acceleration")vector(x,p.initial.a);else if(a=="InitialTime")p.initial.t=num(content(x));else unknown(x);});
        else if(k=="Ball")children(n,[&](Node x,const std::string& a){if(a=="Mass")p.mass=num(content(x));else if(a=="Radius")p.radius=num(content(x));else if(a=="Restitution")p.restitution=num(content(x));else if(a=="RestSpeed")p.rest_speed=num(content(x));else if(a=="Position")vector(x,p.initial.p);else if(a=="Velocity")vector(x,p.initial.v);else unknown(x);});
        else if(k=="Boundaries")children(n,[&](Node x,const std::string& a){int i=a=="X"?0:a=="Y"?1:a=="Z"?2:-1;if(i<0)unknown(x);auto lo=attr(x,"min"),hi=attr(x,"max");if(!lo.empty())p.box.lo[i]=num(lo);if(!hi.empty())p.box.hi[i]=num(hi);});
        else if(k=="Rendering")children(n,[&](Node x,const std::string& a){if(a=="Width")r.width=integer(content(x));else if(a=="Height")r.height=integer(content(x));else if(a=="FPS")r.fps=integer(content(x));else if(a=="Mode")r.view=parse_view(content(x));else if(a=="Speed")r.speed=num(content(x));else if(a=="TrailSeconds")r.trail_seconds=num(content(x));else if(a=="Yaw")r.yaw=num(content(x));else if(a=="Pitch")r.pitch=num(content(x));else if(a=="Loop")r.loop=boolean(content(x));else if(a=="Show")c.show=boolean(content(x));else unknown(x);});
        else if(k=="Output")children(n,[&](Node x,const std::string& a){if(a=="SaveTrajectory")c.save_data=boolean(content(x));else if(a=="TrajectoryFile")c.data=content(x);else if(a=="Video")c.outputs.emplace_back(content(x));else unknown(x);});else unknown(n);
    });validate(p);validate(r);return c;
}
}
