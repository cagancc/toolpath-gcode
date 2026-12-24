#include <cassert>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#define main toolpath_app_main
#include "main.cpp"
#undef main

std::string readFile(const std::string& filename) {
    std::ifstream in(filename);
    std::stringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

bool near(double a, double b, double eps = 1e-4) {
    return std::fabs(a - b) < eps;
}

int main() {
    int passed = 0;

    auto z_passes = computeZPasses(2.5, 1.0);
    assert(z_passes.size() == 3);
    assert(near(z_passes[0], -1.0));
    assert(near(z_passes[1], -2.0));
    assert(near(z_passes[2], -2.5));
    ++passed;

    auto zigzag = generateZigzag(100.0, 60.0, 6.0, 2.5, 2.0, 1.0);
    assert(zigzag.size() == 92);
    for (const auto& p : zigzag) {
        assert(p.x >= 3.0 - 1e-6 && p.x <= 97.0 + 1e-6);
        assert(p.y >= 3.0 - 1e-6 && p.y <= 57.0 + 1e-6);
        assert(p.z >= -2.0 - 1e-6 && p.z <= 0.0 + 1e-6);
    }
    ++passed;

    auto offset = generateInwardOffset(100.0, 60.0, 6.0, 2.5, 2.0, 1.0);
    assert(offset.size() == 110);
    for (const auto& p : offset) {
        assert(p.x >= 3.0 - 1e-6 && p.x <= 97.0 + 1e-6);
        assert(p.y >= 3.0 - 1e-6 && p.y <= 57.0 + 1e-6);
        assert(p.z >= -2.0 - 1e-6 && p.z <= 0.0 + 1e-6);
    }
    ++passed;

    auto holes = generateDrillPattern(100.0, 60.0, 6.0, 2.0);
    assert(holes.size() == 4);
    for (const auto& h : holes) {
        assert(h.x >= 6.0 - 1e-6 && h.x <= 94.0 + 1e-6);
        assert(h.y >= 6.0 - 1e-6 && h.y <= 54.0 + 1e-6);
        assert(near(h.z, -2.0));
    }
    ++passed;

    const std::string tmp_zz = "tmp_test_zigzag.nc";
    assert(writeGCode(zigzag, 600.0, 5.0, tmp_zz, true));
    std::string g_zz = readFile(tmp_zz);
    assert(g_zz.find("G21") != std::string::npos);
    assert(g_zz.find("G90") != std::string::npos);
    assert(g_zz.find("M3") != std::string::npos);
    assert(g_zz.find("G0") != std::string::npos);
    assert(g_zz.find("G1") != std::string::npos);
    assert(g_zz.find("F600.000") != std::string::npos);
    assert(g_zz.find("M5") != std::string::npos);
    assert(g_zz.find("M30") != std::string::npos);
    std::remove(tmp_zz.c_str());
    ++passed;

    const std::string tmp_dr = "tmp_test_drill.nc";
    assert(writeDrillGCode(holes, 600.0, 5.0, tmp_dr));
    std::string g_dr = readFile(tmp_dr);
    assert(g_dr.find("G81") != std::string::npos);
    assert(g_dr.find("G80") != std::string::npos);
    assert(g_dr.find("M30") != std::string::npos);
    std::remove(tmp_dr.c_str());
    ++passed;

    assert(g_zz.find("G1 X18.000 Y3.000 Z-1.000 F600.000") != std::string::npos);
    ++passed;

    std::vector<Point> straight{{0.0, 0.0, -1.0}, {100.0, 0.0, -1.0}};
    auto est = estimateMachiningTime(straight, 600.0, 5.0, 3000.0);
    assert(near(est.feed_distance_mm, 106.0));
    assert(near(est.rapid_distance_mm, 6.0));
    assert(est.estimated_seconds > 10.0);
    ++passed;

    auto circle = generateCirclePoints(100.0, 60.0, 6.0, 2.0, 1.0, 36);
    assert(!circle.empty());
    for (const auto& p : circle) {
        const double dist = std::hypot(p.x - 50.0, p.y - 30.0);
        assert(near(dist, 27.0));
    }
    ++passed;

    const std::string tmp_arc = "tmp_test_arc.nc";
    assert(writeCircularArcGCode(100.0, 60.0, 6.0, 2.5, 2.0, 1.0, 600.0, 5.0, tmp_arc));
    std::string g_arc = readFile(tmp_arc);
    assert(g_arc.find("G3") != std::string::npos);
    assert(g_arc.find("G2") != std::string::npos);
    assert(g_arc.find("I-27.000") != std::string::npos);
    assert(g_arc.find("J0.000") != std::string::npos);
    assert(g_arc.find("M30") != std::string::npos);
    std::remove(tmp_arc.c_str());
    ++passed;

    std::cout << "All tests passed! (" << passed << "/10)\n";
    return 0;
}