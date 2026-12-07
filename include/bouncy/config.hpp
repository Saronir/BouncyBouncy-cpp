#pragma once
#include "bouncy/physics.hpp"
#include <string>
namespace bouncy {
enum class View { dual, spatial, dashboard };
struct RenderConfig { int width=1280,height=720,fps=60; double speed=1, trail_seconds=2.0, yaw=35,pitch=25; View view=View::dashboard; bool loop=false; };
struct Config { PhysicsConfig physics; RenderConfig render; bool show=false, save_data=true; std::filesystem::path data="ball.dat"; std::vector<std::filesystem::path> outputs; };
Config load_config(const std::filesystem::path& path);
void validate(const RenderConfig& c);
View parse_view(const std::string& name);
}
