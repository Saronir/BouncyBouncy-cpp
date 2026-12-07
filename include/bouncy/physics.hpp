#pragma once
#include <array>
#include <filesystem>
#include <vector>
namespace bouncy {
using Vec3 = std::array<double,3>;
struct State { Vec3 p{0,0,0}, v{6,3,11}, a{0,-9.81,0}; double t=0; };
struct Box { Vec3 lo{-10,-10,-10}, hi{10,10,10}; };
struct PhysicsConfig {
    State initial;
    Box box;
    double radius=.15, restitution=.85, rest_speed=.05, mass=.5;
    double dt=.001, duration=10;
};
class Trajectory {
public:
    explicit Trajectory(std::vector<State> samples);
    [[nodiscard]] const std::vector<State>& samples() const { return samples_; }
    [[nodiscard]] State at(double time) const;
    void save(const std::filesystem::path& path) const;
private:
    std::vector<State> samples_;
};
void validate(const PhysicsConfig& config);
class Classical {
public:
    explicit Classical(PhysicsConfig config);
    [[nodiscard]] Trajectory run() const;
    void resolve(State& s) const;
    void step(State& s, double h) const;
private:
    PhysicsConfig c_;
};
[[nodiscard]] double speed(const State& s);
[[nodiscard]] double energy(const State& s, const PhysicsConfig& c);
}
