#include "bouncy/encoder.hpp"
#include <algorithm>
#include <cerrno>
#include <cctype>
#include <cstring>
#include <fcntl.h>
#include <spawn.h>
#include <stdexcept>
#include <sys/wait.h>
#include <unistd.h>
extern char** environ;
namespace bouncy {
Encoder::Encoder(const std::filesystem::path& path,const RenderConfig& c):w_(c.width),h_(c.height),path_(path){
    auto ext=path.extension().string();std::transform(ext.begin(),ext.end(),ext.begin(),[](unsigned char x){return std::tolower(x);});
    if(ext!=".mp4"&&ext!=".gif")throw std::runtime_error("Output extension must be .mp4 or .gif: "+path.string());
    std::vector<std::string> args={"ffmpeg","-hide_banner","-loglevel","error","-nostdin","-y","-filter_complex_threads","1","-f","rawvideo","-pixel_format","rgb24","-video_size",std::to_string(w_)+"x"+std::to_string(h_),"-framerate",std::to_string(c.fps),"-i","pipe:0","-an"};
    if(ext==".mp4")args.insert(args.end(),{"-c:v","libx264","-preset","fast","-crf","18","-pix_fmt","yuv420p","-movflags","+faststart"});
    else args.insert(args.end(),{"-filter_complex","fps="+std::to_string(std::min(c.fps,25))+",scale='min(960,iw)':-2:flags=lanczos,split[a][b];[a]palettegen=stats_mode=single[p];[b][p]paletteuse=new=1:dither=sierra2_4a","-loop","0"});
    args.push_back(std::filesystem::absolute(path).string());std::vector<char*> av;for(auto& a:args)av.push_back(a.data());av.push_back(nullptr);
    int fds[2];if(pipe2(fds,O_CLOEXEC)<0)throw std::runtime_error("Cannot create FFmpeg pipe: "+std::string(std::strerror(errno)));
    // Keep both ends above standard descriptors, even if the caller closed stdin.
    for(int& fd:fds)if(fd<=STDERR_FILENO){int d=fcntl(fd,F_DUPFD_CLOEXEC,3);if(d<0){close(fds[0]);close(fds[1]);throw std::runtime_error("Cannot duplicate pipe descriptor");}close(fd);fd=d;}
    posix_spawn_file_actions_t actions;int err=posix_spawn_file_actions_init(&actions);
    if(err){close(fds[0]);close(fds[1]);throw std::runtime_error("Cannot initialize FFmpeg process");}
    if(!(err=posix_spawn_file_actions_adddup2(&actions,fds[0],STDIN_FILENO)))
        if(!(err=posix_spawn_file_actions_addclose(&actions,fds[0])))err=posix_spawn_file_actions_addclose(&actions,fds[1]);
    if(!err)err=posix_spawnp(&pid_,"ffmpeg",&actions,nullptr,av.data(),environ);
    posix_spawn_file_actions_destroy(&actions);close(fds[0]);
    if(err){close(fds[1]);pid_=-1;throw std::runtime_error("Cannot launch FFmpeg (install ffmpeg): "+std::string(std::strerror(err)));}
    fd_=fds[1];
}
Encoder::~Encoder(){if(fd_>=0)close(fd_);if(pid_>0){int status;while(waitpid(pid_,&status,0)<0&&errno==EINTR){}}}
void Encoder::write(const Frame& f){if(fd_<0||f.width!=w_||f.height!=h_||f.rgb.size()!=static_cast<std::size_t>(w_)*h_*3)throw std::runtime_error("Invalid frame or closed encoder");const auto* p=f.rgb.data();std::size_t n=f.rgb.size();while(n){auto k=::write(fd_,p,n);if(k<0&&errno==EINTR)continue;if(k<=0)throw std::runtime_error("FFmpeg write failed for "+path_.string()+": "+std::strerror(errno));p+=k;n-=k;}}
void Encoder::finish(){if(fd_>=0){close(fd_);fd_=-1;}if(pid_<0)return;int status=0;pid_t result;do{result=waitpid(pid_,&status,0);}while(result<0&&errno==EINTR);pid_=-1;if(result<0||!WIFEXITED(status)||WEXITSTATUS(status)!=0)throw std::runtime_error("FFmpeg failed: "+path_.string());}
}
