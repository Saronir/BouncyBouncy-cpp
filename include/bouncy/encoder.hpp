#pragma once
#include "bouncy/render.hpp"
#include <filesystem>
#include <sys/types.h>
namespace bouncy {
class Encoder {
public:
    Encoder(const std::filesystem::path& path,const RenderConfig& config);
    ~Encoder();
    Encoder(const Encoder&)=delete; Encoder& operator=(const Encoder&)=delete;
    void write(const Frame& frame);
    void finish();
private:
    int fd_=-1; pid_t pid_=-1; int w_,h_; std::filesystem::path path_;
};
}
