# BouncyBouncy — C++ / Linux

Native C++20 port of the supplied BouncyBouncy C# repository (commit `37c38c35dff95c595449021939c8cc7802833e25`). The original project uses GPL-3.0; the port is distributed under the same license. See `LICENSE.txt`.

The application integrates the original constant-acceleration physics model, XML configuration, trajectory storage, software rendering, optional interactive X11 playback and MP4/GIF encoding. No .NET, Python, plotting library, GPU, or display server is needed for headless export. FFmpeg is invoked as a child process with a raw RGB pipe; a shell and intermediate images are not used.

## Build on Ubuntu/Debian

```bash
sudo apt update
sudo apt install build-essential cmake libxml2-dev libx11-dev ffmpeg
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j"$(nproc)"
ctest --test-dir build --output-on-failure
```

For a server without X11 development headers, omit `libx11-dev` and configure with `-DBOUNCY_X11=OFF`. FFmpeg is needed only when exporting video. A build of FFmpeg with `libx264` is required for MP4 export.

## Run

```bash
# Original ten-column trajectory, no window
./build/BouncyBouncy

# Interactive playback (X11 or XWayland)
./build/BouncyBouncy --show
./build/BouncyBouncy --3d --show --loop
./build/BouncyBouncy --2d --show --speed 0.5

# Both videos and trajectory in one command (no display needed)
./build/BouncyBouncy --dashboard --save output/ball.mp4 --save output/ball.gif --data output/ball.dat

# MP4 plus an optional preview window
./build/BouncyBouncy --3d --show --save output/ball.mp4

# 1080p and a longer simulation
./build/BouncyBouncy --duration 30 --fps 60 --width 1920 --height 1080 --save output/long.mp4

# Physics only, finer step, custom output
./build/BouncyBouncy --headless --dt 0.0001 --data output/fine.dat

# Custom XML
./build/BouncyBouncy --config config/simulation.xml --show

./build/BouncyBouncy --help
```

Without `--config`, the program loads `simulation.xml` beside the executable (CMake copies it from `config/` during configuration). Edit `build/simulation.xml` directly, or pass your source XML explicitly. `--defaults` bypasses XML. If no XML is found, built-in defaults are used. Explicit CLI options override XML; the first `--save` replaces XML video outputs and subsequent `--save` options append. `--no-video` clears earlier output selections. Relative output paths resolve against the current working directory. Existing outputs are overwritten. Parent output directories are created automatically. The default run saves only `ball.dat`; use `--show` or `--save` to enable rendering.

### Interactive controls

| Key | Action |
|---|---|
| Space | Pause/resume |
| R | Restart |
| A / D | Seek backward/forward 0.5 simulated seconds |
| Arrow keys | Rotate 3D camera |
| Esc / Q | Close window |

The preview-only player uses a monotonic clock, so slow drawing skips frames instead of slowing simulated time. During video export the optional preview shows the actual exported frames, as fast as encoding permits; controls other than close are ignored to keep exports deterministic. Closing the preview does not cancel encoding.

## Architecture

```
config/simulation.xml
        |
  Configuration (libxml2)
        |
  Classical::run() -> Trajectory (vector<State>) -> ball.dat (optional)
                          |
                     Trajectory::at(t)
                          |
                      Renderer (RGB24)
                        /       \
             X11 preview         Encoder (FFmpeg pipe)
                                /                    \
                              MP4                    GIF
```

| Component | Responsibility |
|---|---|
| `physics.hpp/.cpp` | State, box, original collision logic, fixed-step integration, interpolation, data output |
| `config.hpp/.cpp` | XML loader, defaults and validation |
| `render.hpp/.cpp` | CPU framebuffer, shaded physically scaled sphere, 2D and 3D orthographic projections, trails and diagnostic text |
| `encoder.hpp/.cpp` | RAII POSIX process/pipe, RGB frames, H.264 or GIF, encoder exit status |
| `window.hpp/.cpp` | Optional X11 window and keyboard input |
| `main.cpp` | CLI, orchestration, wall-clock preview and frame-indexed exports |

The three renderer modes are `Dashboard` (default), `2D` (X/Y and Z/Y), and `3D` (rotatable orthographic projection). Y is vertical. A sphere is drawn with its physical radius at the projection's world-to-pixel scale. The dark dashboard shows a two-second trail by default, current position, speed, mechanical energy, and progress. The camera is orthographic rather than perspective; the rendering is CPU-based, not a hardware-accelerated 3D engine.

## Physics and data compatibility

The supplied `Classical.cs` is the reference, including its axis-by-axis update:

```
p = p + v*h + 0.5*a*h*h
v = v + a*h
```

The center is constrained to `[box_min + radius, box_max - radius]`. Outward velocity is reflected and multiplied by restitution. At an accelerating wall, sufficiently low inward (away-from-wall) speed is suppressed as in the C# code. The original fixed-step clamp intentionally remains: impact time is not solved within a time step, and motion during that remainder is lost. No friction, spin, drag, or ball-ball interaction is implemented. Acceleration remains configured even when a ball is at rest against a wall. Mass is a new XML setting used only for the diagnostic energy, not for changing prescribed acceleration or restitution. Potential energy uses the lower box corner as its zero reference.

The original defaults are maintained: 10 s, 1 ms step, radius 0.15 m, restitution 0.85, rest speed 0.05 m/s, initial position (0,0,0), velocity (6,3,11) m/s, acceleration (0,-9.81,0) m/s², and ±10 m bounds. A final shorter step is supported if duration is not divisible by the integration step. The ten-column file is space-separated, with 17 significant digits:

```
x y z vx vy vz ax ay az t
```

Animation samples the in-memory trajectory by linear interpolation at `t = initial_time + frame_index / fps`. This matches the original Python interpolator for positions; interpolated velocity/energy across an impact is approximate. Physics and animation rates are independent. A 10-second, 60 FPS run contains 601 frames including both endpoints (MP4 playback length 10.0167 s). GIF defaults to at most 25 FPS and width 960 pixels for compatibility and size; GIF timing is quantized by the format. Export is always 1x simulated speed; `--speed` affects preview only. Export streams frames and does not store intermediate PNGs. All integration samples are held in memory; the cap is ten million steps (roughly 800 MB of state storage).

## Validation

Run `ctest --test-dir build --output-on-failure` after building.

- `physics`: analytic first step, collision reflection on three axes, resting contact, interpolation, partial steps, invalid radius, and XML loading.
- `legacy_trajectory_regression`: compare the complete generated data file against `tests/reference_ball.dat` from the supplied repository. This is a strict byte-for-byte test; compiler floating-point differences may require numerical inspection.
- `simultaneous_video_export`: if `ffmpeg` and `ffprobe` are installed, generate both formats from one run and verify resolution, codec and frame counts.

Tested in a Linux container with GCC 14.2, libxml2 2.9.14, and system FFmpeg. The default trajectory is byte-for-byte identical to the 10,001-row original. The full demo export generated 601 1280×720 H.264 frames at 60 FPS and a 960×540 animated GIF at 25 FPS. Desktop interaction depends on the local X11/XWayland environment.
