# VerceEngine

A small C++23 / OpenGL 4.6 engine built to compare three real-time reflection techniques under identical conditions: the same scene, the same camera positions, the same lighting and the same measurement.

| Technique | How it works | Strength | Limitation |
| --- | --- | --- | --- |
| **Planar** | Renders the scene a second time from a camera mirrored about the floor, with an oblique near plane | Exact mirror image | One flat plane only |
| **Cube map** | A probe at the reflector's centre renders the scene into 6 cube faces (static or every frame) | Works on curved objects | Direction-only lookup; wrong for large surfaces far from the probe |
| **Screen-space (SSR)** | Marches each reflective pixel's ray through the depth buffer | Any surface, no extra scene draws | Can only reflect what is on screen |

Each technique is its own executable. All three share the same frame: a G-buffer pass, the technique's pass, and one composite that blends the reflection in, tone maps and gamma-corrects.

## Requirements

- Windows (currently the only tested platform)
- A GPU and driver with OpenGL 4.6
- CMake 3.30 or newer and Ninja
- A C++23 compiler: GCC 14+ (e.g. MSYS2 MinGW-w64)

Third-party libraries are fetched by CMake (assimp, GLFW, GLM, Dear ImGui) or included in `tplibs/` (glad, stb).

## Building

... I will add it later ...

## Running

... I will add it later ...

## Benchmark

The benchmark flies the camera along a closed spline through the scene's poses, with VSync off and the animation driven by the benchmark clock, so every technique renders exactly the same frames. After a 2 s warm-up it records:

- average, peak, low and 1% low FPS
- GPU time per pass, from timer queries (pre-pass, G-buffer, screen-space, composite)
- peak VRAM (Windows GPU performance counters, plus `GL_NVX_gpu_memory_info` on NVIDIA)
- the size of every render target and of the scene's textures and geometry

Reports are stored locally.

## Project structure

```
src/
  base/      std::only utilities
  gl/        OpenGL wrappers: shader, texture, mesh, render target, framebuffer
  platform/  window, ImGui integration
  scene/     camera, materials, model loading, scene container and builders
  render/    G-buffer, composite, planar / cube-probe / SSR passes
  apps/      shared app framework, benchmark, the three executables
shaders/     GLSL shaders
tplibs/      third-party library setup
```

## Asset credits

- Crytek Sponza: Frank Meinl, Crytek; version from Morgan McGuire's Computer Graphics Archive.
- Sibenik Cathedral: see `assets/sibenik/copyright.txt`.
- Floor texture `floor_tiles_06`: Poly Haven (CC0).
- Erato statue, Stanford dragon, cathedral model: see their original sources.
