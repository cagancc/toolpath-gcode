toolpath-gcode

A lightweight C++17 2D CAM tool that generates toolpaths and standard ISO G-code for rectangular pocket geometries, exports coordinates to CSV, and visualizes the paths in MATLAB.

What It Does

Zigzag Pocket Clearing (zigzag): Offsets inward by the tool radius (tool_dia / 2) and generates alternating horizontal raster passes.

Inward Contour Offset (offset): Produces concentric rectangular loops stepping inward from the pocket boundary.

Drilling Pattern (drill): Generates a 4-hole corner drilling pattern using G81 / G80 canned cycles.

Multi-Pass Z Step-Down: Steps down incrementally by stepdown until reaching the target depth.

G-code & CSV Export: Outputs a .nc file with standard commands (G21, G90, M3, G0, G1, F, M5, M30) and a matching x,y,z .csv file for plotting in MATLAB.

How to Build and Run

g++ -std=c++17 -Wall -Wextra main.cpp -o toolpath.exe


Argument order: width height tool_dia stepover depth feed_rate output stepdown mode

.\toolpath.exe 100 60 6 2.5 2 600 zigzag.nc 1 zigzag
.\toolpath.exe 100 60 6 2.5 2 600 offset.nc 1 offset
.\toolpath.exe 100 60 6 2.5 2 600 drill.nc 1 drill


Unit Tests

g++ -std=c++17 -Wall -Wextra test_toolpath.cpp -o test_toolpath.exe
.\test_toolpath.exe


The tests verify Z pass counts, confirm that all generated points stay within the tool-radius-offset boundaries, and validate key G-code commands (G21, G90, M3, G0, G1, F, M5, M30, G81, G80).

Sample G-code Output (zigzag.nc)

G21
G90
M3 S12000
G0 Z5.000
G0 X3.000 Y3.000
G1 Z-1.000 F600.000
G1 X97.000 Y3.000 Z-1.000
G1 X97.000 Y5.500 Z-1.000
G1 X3.000 Y5.500 Z-1.000


Current Limitations

Supports only axis-aligned rectangular pockets (no circular arcs G2/G3 or arbitrary polygons yet).

Tool radius compensation is computed directly in software rather than emitting controller-side G41/G42.

Does not include collision checking, helical/ramp entry, or cutting-force modeling.

What I Learned

Building a C++17 CLI application with struct, std::vector, and file I/O (std::ofstream).

Translating toolpath geometry concepts (tool-radius offset, zigzag/spiral clearing, multi-pass step-down, and G81/G80 drilling) into clean G-code.

Writing lightweight unit tests to verify boundaries, pass counts, and output formatting.

Visualizing generated toolpath CSVs in MATLAB and tracking development step by step with Git and GitHub.
