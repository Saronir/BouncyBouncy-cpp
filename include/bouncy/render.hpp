#pragma once
#include "bouncy/config.hpp"
#include <cstdint>
#include <span>
namespace bouncy {
struct Frame { int width,height; std::vector<std::uint8_t> rgb; explicit Frame(int w,int h):width(w),height(h),rgb(static_cast<std::size_t>(w)*h*3){} };
class Renderer {
public:
    Renderer(PhysicsConfig physics, RenderConfig config);
    const Frame& draw(const Trajectory& trajectory, double elapsed);
    void rotate(double yaw, double pitch);
private:
    PhysicsConfig p_; RenderConfig r_; Frame frame_;
};
}
