# toolpath-gcode

[[![C++ Build and Test](https://github.com/cagancc/toolpath-gcode/actions/workflows/ci.yml/badge.svg)](https://github.com/cagancc/toolpath-gcode/actions/workflows/ci.yml)](https://github.com/cagancc/toolpath-gcode/actions/workflows/ci.yml)

A lightweight C++17 2D CAM tool that generates toolpaths and standard ISO G-code (`.nc`) for rectangular pocket and circular geometries, estimates machining time, exports coordinates to CSV for MATLAB visualization, and includes a Fusion 360 Python API sketch exporter script.

![Toolpath Visualization](toolpath_plot.png)

## What It Does

- **Zigzag Pocket Clearing (`zigzag`):** Offsets inward by the tool radius (`tool_dia / 2`) and generates alternating horizontal raster passes with multi-pass Z step-down and linear ramp entry.
- **Inward Contour Offset (`offset`):** Produces concentric rectangular loops stepping inward from the pocket boundary with multi-pass Z step-down and ramp entry.
- **Drilling Pattern (`drill`):** Generates a 4-hole corner drilling pattern using `G81` / `G80` canned cycles.
- **Circular Arcs (`arc`):** Generates concentric CW (`G2`) and CCW (`G3`) circular passes with `I`/`J` incremental center offsets and multi-pass Z step-down, plus sampled CSV points for plotting.
- **Machining-Time Estimate:** Calculates total `G0` rapid and `G1` feed 3D distances and prints an estimated machining time in seconds.
- **G-code & CSV Export:** Outputs a `.nc` file (`G21`, `G90`, `G17`, `M3`, `G0`, `G1`, `G2`/`G3`, `F`, `G81`/`G80`, `M5`, `M30`) and a matching `x,y,z` `.csv` file for plotting in MATLAB.
- **Fusion 360 Python API Script (`fusion360export_sketch_to_toolpath/`):** Reads line endpoints from the active Fusion 360 sketch, converts units from `cm` to `mm`, exports `sketch_points.csv`, and prints a ready-to-run `toolpath.exe` CLI command (tested inside Fusion 360).

## How to Build and Run

```powershell
g++ -std=c++17 -Wall -Wextra main.cpp -o toolpath.exe
```

Argument order: `width height tool_dia stepover depth feed_rate output stepdown mode`

```powershell
.\toolpath.exe 100 60 6 2.5 2 600 zigzag.nc 1 zigzag
.\toolpath.exe 100 60 6 2.5 2 600 offset.nc 1 offset
.\toolpath.exe 100 60 6 2.5 2 600 drill.nc 1 drill
.\toolpath.exe 100 60 6 2.5 2 600 arc.nc 1 arc
```

## Unit Tests & CI

```powershell
g++ -std=c++17 -Wall -Wextra test_toolpath.cpp -o test_toolpath.exe
.\test_toolpath.exe
```

The test suite contains 10 unit tests, all passing and run automatically by GitHub Actions CI (`.github/workflows/ci.yml`) on every push and pull request:

1. Multi-pass Z step-down counts and exact final depth
2. Zigzag pocket tool-radius boundary limits (92 points)
3. Inward contour offset boundary limits (110 points)
4. 4-hole drilling pattern positions and depths
5. Standard G-code format (`G21`, `G90`, `M3`, `G0`, `G1`, `F`, `M5`, `M30`)
6. Drilling canned cycle output (`G81`, `G80`, `M30`)
7. Linear ramp entry move on Z pass entry
8. Machining-time distance and duration estimate
9. Sampled circular arc radius accuracy
10. Circular interpolation G-code format (`G2`, `G3`, `I`, `J`, `M30`)

## Sample G-code Output (`zigzag.nc`)

```gcode
G21
G90
M3 S12000
G0 Z5.000
G0 X3.000 Y3.000
G0 Z0.000
G1 X18.000 Y3.000 Z-1.000 F600.000
G1 X3.000 Y3.000 Z-1.000
G1 X97.000 Y3.000 Z-1.000
G1 X97.000 Y5.500 Z-1.000
```

## Current Limitations

- Supports rectangular pockets and centered circular arcs only (no arbitrary polygons).
- Tool radius compensation is computed in software rather than emitting controller-side `G41`/`G42`.
- Does not include collision checking or cutting-force modelling.

## What I Learned

- Building a C++17 CLI application with `struct`, `std::vector`, and file I/O (`std::ofstream`).
- Translating CAM geometry concepts (tool-radius offset, zigzag/offset clearing, linear ramp entry, `G81`/`G80` drilling, and `G2`/`G3` circular interpolation) into valid ISO G-code.
- Estimating machining time from 3D `G0`/`G1` toolpath distances.
- Automating builds and 10 unit tests with GitHub Actions CI.
- Connecting CAD to a custom CLI tool using the Autodesk Fusion 360 Python API and visualizing CSV outputs in MATLAB.
