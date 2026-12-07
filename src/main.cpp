#include "bouncy/config.hpp"
#include "bouncy/encoder.hpp"
#include "bouncy/window.hpp"
#include <algorithm>
#include <chrono>
#include <cctype>
#include <cmath>
#include <csignal>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <memory>
#include <set>
#include <stdexcept>
#include <thread>
namespace fs=std::filesystem;using namespace bouncy;using Clock=std::chrono::steady_clock;
namespace {
void help(){std::cout<<R"(BouncyBouncy - native Linux physics simulator and animation exporter
Usage: BouncyBouncy [options] [ball.dat]
  --config FILE        XML settings (default: simulation.xml beside executable)
  --defaults           Ignore XML; use built-in defaults
  --2d | --3d | --dashboard   Select rendering layout
  --show | --headless  Open interactive X11 window / no window
  --save FILE          Export .mp4 or .gif; repeat to export both
  --no-video           Ignore videos specified in XML
  --data FILE          Write ten-column legacy trajectory
  --no-data            Do not write trajectory
  --duration SEC       Override simulation duration
  --dt SEC             Override physics integration step
  --fps N              Export / preview sampling rate (1-120)
  --width N --height N  Render size (even dimensions)
  --speed X            Interactive playback multiplier only
  --trail SEC          Trail length in simulated seconds (0 disables)
  --yaw DEG --pitch DEG  Initial 3D camera orientation
  --loop               Loop interactive playback
  --help               Print this message

Example: ./BouncyBouncy --3d --save ball.mp4 --save ball.gif
Controls: Space pause, R restart, A/D seek, arrows rotate, Esc quit.
While exporting, the optional preview follows the encoded frames; closing
it does not cancel export. Interactive controls apply to preview-only runs.
)";}
double number(const std::string& s){std::size_t end=0;double v=std::stod(s,&end);if(end!=s.size()||!std::isfinite(v))throw std::runtime_error("Invalid number: "+s);return v;}
int integer(const std::string& s){double v=number(s);if(v<1||v>16384||v!=std::floor(v))throw std::runtime_error("Invalid integer: "+s);return static_cast<int>(v);}
void prepare(const fs::path& p){if(p.empty())throw std::runtime_error("Empty output filename");if(!p.parent_path().empty())fs::create_directories(p.parent_path());if(fs::is_directory(p))throw std::runtime_error("Output is a directory: "+p.string());}
}
int main(int argc,char** argv){try{
    std::signal(SIGPIPE,SIG_IGN);fs::path config;bool use_defaults=false,explicit_config=false;for(int i=1;i<argc;++i){std::string a=argv[i];if(a=="--help"||a=="-h"){help();return 0;}if(a=="--config"){if(i+1>=argc)throw std::runtime_error("--config requires a filename");config=argv[++i];explicit_config=true;}else if(a=="--defaults")use_defaults=true;}
    if(use_defaults&&explicit_config)throw std::runtime_error("--defaults and --config cannot be combined");
    if(!explicit_config&&!use_defaults){std::error_code ec;auto exe=fs::read_symlink("/proc/self/exe",ec);config=(ec?fs::absolute(argv[0]):exe).parent_path()/"simulation.xml";}
    Config c;if(!use_defaults&&(explicit_config||fs::exists(config))){c=load_config(config);std::cout<<"Config: "<<config<<'\n';}else std::cout<<"Using built-in configuration\n";
    bool positional=false,cli_video=false;for(int i=1;i<argc;++i){std::string a=argv[i];auto next=[&](){if(i+1>=argc)throw std::runtime_error("Missing argument for "+a);return std::string(argv[++i]);};
        if(a=="--config"){next();}else if(a=="--defaults"){}else if(a=="--2d")c.render.view=View::dual;else if(a=="--3d")c.render.view=View::spatial;else if(a=="--dashboard")c.render.view=View::dashboard;else if(a=="--show"){c.show=true;}else if(a=="--headless"){c.show=false;}else if(a=="--save"){if(!cli_video){c.outputs.clear();cli_video=true;}c.outputs.emplace_back(next());}else if(a=="--no-video"){c.outputs.clear();cli_video=true;}else if(a=="--data"){c.data=next();c.save_data=true;}else if(a=="--no-data")c.save_data=false;else if(a=="--duration")c.physics.duration=number(next());else if(a=="--dt")c.physics.dt=number(next());else if(a=="--fps")c.render.fps=integer(next());else if(a=="--width")c.render.width=integer(next());else if(a=="--height")c.render.height=integer(next());else if(a=="--speed")c.render.speed=number(next());else if(a=="--trail")c.render.trail_seconds=number(next());else if(a=="--yaw")c.render.yaw=number(next());else if(a=="--pitch")c.render.pitch=number(next());else if(a=="--loop")c.render.loop=true;else if(!a.empty()&&a[0]!='-'&&!positional){c.data=a;c.save_data=true;positional=true;}else throw std::runtime_error("Unknown argument: "+a);
    }
    validate(c.physics);validate(c.render);
    std::set<fs::path> destinations;auto check=[&](const fs::path& p){if(p.empty())throw std::runtime_error("Empty output path");auto normalized=fs::weakly_canonical(p);if(!config.empty()&&normalized==fs::weakly_canonical(config))throw std::runtime_error("Refusing to overwrite configuration file");if(!destinations.insert(normalized).second)throw std::runtime_error("Duplicate output path: "+p.string());};
    if(c.save_data)check(c.data);
    for(const auto& p:c.outputs){check(p);auto ext=p.extension().string();std::transform(ext.begin(),ext.end(),ext.begin(),[](unsigned char ch){return std::tolower(ch);});if(ext!=".mp4"&&ext!=".gif")throw std::runtime_error("Video must have .mp4 or .gif extension");}
    auto begin=Clock::now();auto trajectory=Classical(c.physics).run();double wall=std::chrono::duration<double>(Clock::now()-begin).count();std::cout<<"Physics: "<<trajectory.samples().size()<<" samples in "<<wall<<" s\n";
    if(c.save_data){prepare(c.data);trajectory.save(c.data);std::cout<<"Trajectory: "<<fs::absolute(c.data)<<'\n';}
    if(!c.show&&c.outputs.empty())return 0;
    Renderer renderer(c.physics,c.render);std::unique_ptr<Window> window;if(c.show)window=std::make_unique<Window>(c.render.width,c.render.height);
    if(!c.outputs.empty()){
        // Like the original animator, include t=0 and every whole frame through the endpoint.
        double raw=c.physics.duration*c.render.fps;if(raw>1e7)throw std::runtime_error("Too many animation frames");auto n=static_cast<std::size_t>(std::floor(raw+1e-8))+1;
        std::vector<std::unique_ptr<Encoder>> encoders;for(const auto& p:c.outputs){prepare(p);encoders.push_back(std::make_unique<Encoder>(p,c.render));}
        begin=Clock::now();for(std::size_t i=0;i<n;++i){const auto& f=renderer.draw(trajectory,static_cast<double>(i)/c.render.fps);for(auto& e:encoders)e->write(f);if(window){if(window->poll().close)window.reset();else window->present(f);}if((i+1)%static_cast<std::size_t>(c.render.fps)==0||i+1==n)std::cout<<"\rRendering "<<i+1<<" / "<<n<<std::flush;}
        for(auto& e:encoders)e->finish();
        std::cout<<"\nEncoded "<<n<<" frames in "<<std::chrono::duration<double>(Clock::now()-begin).count()<<" s\n";for(auto& p:c.outputs)std::cout<<"Video: "<<fs::absolute(p)<<'\n';return 0;
    }
    bool paused=false;double elapsed=0;auto previous=Clock::now();auto period=std::chrono::duration<double>(1./c.render.fps);
    while(window){auto start=Clock::now();if(!paused)elapsed+=std::chrono::duration<double>(start-previous).count()*c.render.speed;previous=start;auto in=window->poll();if(in.close)break;if(in.pause)paused=!paused;if(in.restart)elapsed=0;elapsed+=in.seek;renderer.rotate(in.yaw,in.pitch);if(c.render.loop&&elapsed>c.physics.duration)elapsed=std::fmod(elapsed,c.physics.duration);elapsed=std::clamp(elapsed,0.,c.physics.duration);window->present(renderer.draw(trajectory,elapsed));std::this_thread::sleep_until(start+std::chrono::duration_cast<Clock::duration>(period));}
    return 0;
}catch(const std::exception& e){std::cerr<<"Error: "<<e.what()<<'\n';return 1;}}
