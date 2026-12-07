#pragma once
#include "bouncy/render.hpp"
#include <memory>
namespace bouncy {
struct WindowInput {bool close=false,pause=false,restart=false;double yaw=0,pitch=0,seek=0;};
class Window {
public:
    Window(int w,int h); ~Window();
    Window(const Window&)=delete;Window& operator=(const Window&)=delete;
    WindowInput poll(); void present(const Frame& frame);
private:
    struct Impl; std::unique_ptr<Impl> impl_;
};
}
