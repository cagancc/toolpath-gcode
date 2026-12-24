#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

const double kPi = 3.14159265358979323846;

struct Point {
    double x;
    double y;
    double z;
};

struct TimeEstimate {
    double feed_distance_mm;
    double rapid_distance_mm;
    double estimated_seconds;
};

double distance3D(const Point& a, const Point& b) {
    const double dx = b.x - a.x;
    const double dy = b.y - a.y;
    const double dz = b.z - a.z;
    return std::sqrt(dx * dx + dy * dy + dz * dz);
}

std::vector<double> computeZPasses(double depth, double stepdown) {
    std::vector<double> z_passes;
    if (depth <= 0.0 || stepdown <= 0.0) {
        return z_passes;
    }
    for (double d = stepdown; d < depth - 1e-6; d += stepdown) {
        z_passes.push_back(-d);
    }
    z_passes.push_back(-depth);
    return z_passes;
}

std::vector<Point> generateZigzag(double width,
                                  double height,
                                  double tool_dia,
                                  double stepover,
                                  double depth,
                                  double stepdown) {
    std::vector<Point> path;
    const double r = tool_dia / 2.0;
    const double x_min = r;
    const double x_max = width - r;
    const double y_min = r;
    const double y_max = height - r;

    if (x_max <= x_min || y_max <= y_min || stepover <= 0.0) {
        return path;
    }

    const auto z_passes = computeZPasses(depth, stepdown);
    for (double z : z_passes) {
        bool left_to_right = true;
        for (double y = y_min; y <= y_max + 1e-6; y += stepover) {
            const double cy = (y > y_max) ? y_max : y;
            if (left_to_right) {
                path.push_back({x_min, cy, z});
                path.push_back({x_max, cy, z});
            } else {
                path.push_back({x_max, cy, z});
                path.push_back({x_min, cy, z});
            }
            left_to_right = !left_to_right;
        }
        if (path.back().y < y_max - 1e-6) {
            if (left_to_right) {
                path.push_back({x_min, y_max, z});
                path.push_back({x_max, y_max, z});
            } else {
                path.push_back({x_max, y_max, z});
                path.push_back({x_min, y_max, z});
            }
        }
    }

    return path;
}

std::vector<Point> generateInwardOffset(double width,
                                        double height,
                                        double tool_dia,
                                        double stepover,
                                        double depth,
                                        double stepdown) {
    std::vector<Point> path;
    const double r = tool_dia / 2.0;
    if (stepover <= 0.0 || width <= 2.0 * r || height <= 2.0 * r) {
        return path;
    }

    const auto z_passes = computeZPasses(depth, stepdown);
    for (double z : z_passes) {
        double offset = r;
        while (true) {
            const double x_min = offset;
            const double x_max = width - offset;
            const double y_min = offset;
            const double y_max = height - offset;
            if (x_max <= x_min + 1e-6 || y_max <= y_min + 1e-6) {
                break;
            }
            path.push_back({x_min, y_min, z});
            path.push_back({x_max, y_min, z});
            path.push_back({x_max, y_max, z});
            path.push_back({x_min, y_max, z});
            path.push_back({x_min, y_min, z});
            offset += stepover;
        }
    }

    return path;
}

std::vector<Point> generateDrillPattern(double width,
                                        double height,
                                        double margin,
                                        double depth) {
    std::vector<Point> holes;
    if (width <= 2.0 * margin || height <= 2.0 * margin || depth <= 0.0) {
        return holes;
    }
    const double z = -depth;
    holes.push_back({margin, margin, z});
    holes.push_back({width - margin, margin, z});
    holes.push_back({width - margin, height - margin, z});
    holes.push_back({margin, height - margin, z});
    return holes;
}

std::vector<Point> generateCirclePoints(double width,
                                        double height,
                                        double tool_dia,
                                        double depth,
                                        double stepdown,
                                        int segments = 64) {
    std::vector<Point> path;
    const double cx = width / 2.0;
    const double cy = height / 2.0;
    const double eff_r = std::min(width, height) / 2.0 - tool_dia / 2.0;
    if (eff_r <= 0.0 || segments < 8) {
        return path;
    }

    const auto z_passes = computeZPasses(depth, stepdown);
    for (double z : z_passes) {
        for (int i = 0; i <= segments; ++i) {
            const double angle = (2.0 * kPi * i) / static_cast<double>(segments);
            path.push_back({cx + eff_r * std::cos(angle),
                            cy + eff_r * std::sin(angle),
                            z});
        }
    }
    return path;
}

TimeEstimate estimateMachiningTime(const std::vector<Point>& path,
                                   double feed_rate,
                                   double safe_z,
                                   double rapid_rate = 3000.0) {
    TimeEstimate est{0.0, 0.0, 0.0};
    if (path.empty() || feed_rate <= 0.0 || rapid_rate <= 0.0) {
        return est;
    }

    Point cursor{0.0, 0.0, safe_z};
    Point start_xy{path[0].x, path[0].y, safe_z};
    est.rapid_distance_mm += distance3D(cursor, start_xy);
    cursor = start_xy;

    Point plunge{path[0].x, path[0].y, path[0].z};
    est.feed_distance_mm += distance3D(cursor, plunge);
    cursor = plunge;

    for (std::size_t i = 1; i < path.size(); ++i) {
        if (std::abs(path[i].z - path[i - 1].z) > 1e-6) {
            Point up{cursor.x, cursor.y, safe_z};
            Point next_xy{path[i].x, path[i].y, safe_z};
            est.rapid_distance_mm += distance3D(cursor, up);
            est.rapid_distance_mm += distance3D(up, next_xy);
            est.feed_distance_mm += distance3D(next_xy, path[i]);
            cursor = path[i];
        } else {
            est.feed_distance_mm += distance3D(cursor, path[i]);
            cursor = path[i];
        }
    }

    Point finish_up{cursor.x, cursor.y, safe_z};
    est.rapid_distance_mm += distance3D(cursor, finish_up);

    const double feed_sec = (est.feed_distance_mm / feed_rate) * 60.0;
    const double rapid_sec = (est.rapid_distance_mm / rapid_rate) * 60.0;
    est.estimated_seconds = feed_sec + rapid_sec;
    return est;
}

std::string replaceExtensionToCsv(const std::string& filename) {
    const std::size_t dot = filename.find_last_of('.');
    if (dot == std::string::npos) {
        return filename + ".csv";
    }
    return filename.substr(0, dot) + ".csv";
}

bool writeCSV(const std::vector<Point>& path, const std::string& filename) {
    std::ofstream out(filename);
    if (!out.is_open() || path.empty()) {
        return false;
    }
    out << std::fixed << std::setprecision(3);
    out << "x,y,z\n";
    for (const auto& p : path) {
        out << p.x << "," << p.y << "," << p.z << "\n";
    }
    return true;
}

bool writeRampEntry(std::ofstream& out,
                    const Point& start,
                    const Point& next,
                    double entry_z,
                    double feed_rate,
                    double max_ramp_len = 15.0) {
    const double dx = next.x - start.x;
    const double dy = next.y - start.y;
    const double seg_len = std::sqrt(dx * dx + dy * dy);
    if (seg_len < 1e-6) {
        out << "G1 Z" << start.z << " F" << feed_rate << "\n";
        return false;
    }
    const double ramp_len = std::min(max_ramp_len, seg_len);
    const double ratio = ramp_len / seg_len;
    const double rx = start.x + dx * ratio;
    const double ry = start.y + dy * ratio;

    out << "G0 Z" << entry_z << "\n";
    out << "G1 X" << rx << " Y" << ry << " Z" << start.z << " F" << feed_rate << "\n";
    out << "G1 X" << start.x << " Y" << start.y << " Z" << start.z << "\n";
    return true;
}

bool writeGCode(const std::vector<Point>& path,
                double feed_rate,
                double safe_z,
                const std::string& filename,
                bool use_ramp = true) {
    std::ofstream out(filename);
    if (!out.is_open() || path.empty()) {
        return false;
    }

    out << std::fixed << std::setprecision(3);
    out << "G21\n";
    out << "G90\n";
    out << "M3 S12000\n";
    out << "G0 Z" << safe_z << "\n";

    out << "G0 X" << path[0].x << " Y" << path[0].y << "\n";
    double prev_z = 0.0;
    if (use_ramp && path.size() > 1 && std::abs(path[1].z - path[0].z) < 1e-6) {
        writeRampEntry(out, path[0], path[1], prev_z, feed_rate);
    } else {
        out << "G1 Z" << path[0].z << " F" << feed_rate << "\n";
    }
    prev_z = path[0].z;

    for (std::size_t i = 1; i < path.size(); ++i) {
        if (std::abs(path[i].z - path[i - 1].z) > 1e-6) {
            out << "G0 Z" << safe_z << "\n";
            out << "G0 X" << path[i].x << " Y" << path[i].y << "\n";
            if (use_ramp && i + 1 < path.size() && std::abs(path[i + 1].z - path[i].z) < 1e-6) {
                writeRampEntry(out, path[i], path[i + 1], prev_z, feed_rate);
            } else {
                out << "G1 Z" << path[i].z << " F" << feed_rate << "\n";
            }
            prev_z = path[i].z;
        } else {
            out << "G1 X" << path[i].x
                << " Y" << path[i].y
                << " Z" << path[i].z << "\n";
        }
    }

    out << "G0 Z" << safe_z << "\n";
    out << "M5\n";
    out << "M30\n";
    return true;
}

bool writeDrillGCode(const std::vector<Point>& holes,
                     double feed_rate,
                     double safe_z,
                     const std::string& filename) {
    std::ofstream out(filename);
    if (!out.is_open() || holes.empty()) {
        return false;
    }

    out << std::fixed << std::setprecision(3);
    out << "G21\n";
    out << "G90\n";
    out << "M3 S12000\n";
    out << "G0 Z" << safe_z << "\n";

    out << "G81 X" << holes[0].x << " Y" << holes[0].y
        << " Z" << holes[0].z << " R" << safe_z
        << " F" << feed_rate << "\n";
    for (std::size_t i = 1; i < holes.size(); ++i) {
        out << "X" << holes[i].x << " Y" << holes[i].y
            << " Z" << holes[i].z << "\n";
    }
    out << "G80\n";

    out << "G0 Z" << safe_z << "\n";
    out << "M5\n";
    out << "M30\n";
    return true;
}

bool writeCircularArcGCode(double width,
                           double height,
                           double tool_dia,
                           double stepover,
                           double depth,
                           double stepdown,
                           double feed_rate,
                           double safe_z,
                           const std::string& filename) {
    const double cx = width / 2.0;
    const double cy = height / 2.0;
    const double outer_r = std::min(width, height) / 2.0 - tool_dia / 2.0;
    const auto z_passes = computeZPasses(depth, stepdown);
    if (outer_r <= 0.0 || z_passes.empty() || stepover <= 0.0) {
        return false;
    }

    std::ofstream out(filename);
    if (!out.is_open()) {
        return false;
    }

    out << std::fixed << std::setprecision(3);
    out << "G21\n";
    out << "G90\n";
    out << "G17\n";
    out << "M3 S12000\n";
    out << "G0 Z" << safe_z << "\n";

    for (double z : z_passes) {
        bool ccw = true;
        for (double r = outer_r; r > 1e-6; r -= stepover) {
            out << "G0 X" << (cx + r) << " Y" << cy << "\n";
            out << "G1 Z" << z << " F" << feed_rate << "\n";
            out << (ccw ? "G3" : "G2")
                << " X" << (cx + r)
                << " Y" << cy
                << " I" << (-r)
                << " J0.000"
                << " Z" << z << "\n";
            ccw = !ccw;
        }
        out << "G0 Z" << safe_z << "\n";
    }

    out << "M5\n";
    out << "M30\n";
    return true;
}

int main(int argc, char* argv[]) {
    double width = 100.0;
    double height = 60.0;
    double tool_dia = 6.0;
    double stepover = 2.5;
    double depth = 2.0;
    double stepdown = 1.0;
    double feed_rate = 600.0;
    std::string output = "zigzag.nc";
    std::string mode = "zigzag";

    if (argc >= 7) {
        width = std::atof(argv[1]);
        height = std::atof(argv[2]);
        tool_dia = std::atof(argv[3]);
        stepover = std::atof(argv[4]);
        depth = std::atof(argv[5]);
        feed_rate = std::atof(argv[6]);
        if (argc >= 8) {
            output = argv[7];
        }
        if (argc >= 9) {
            stepdown = std::atof(argv[8]);
        }
        if (argc >= 10) {
            mode = argv[9];
        }
    }

    std::vector<Point> path;
    bool ok = false;

    if (mode == "zigzag") {
        path = generateZigzag(width, height, tool_dia, stepover, depth, stepdown);
        ok = writeGCode(path, feed_rate, 5.0, output, true);
    } else if (mode == "offset") {
        path = generateInwardOffset(width, height, tool_dia, stepover, depth, stepdown);
        ok = writeGCode(path, feed_rate, 5.0, output, true);
    } else if (mode == "drill") {
        const double margin = tool_dia;
        path = generateDrillPattern(width, height, margin, depth);
        ok = writeDrillGCode(path, feed_rate, 5.0, output);
    } else if (mode == "arc") {
        path = generateCirclePoints(width, height, tool_dia, depth, stepdown);
        ok = writeCircularArcGCode(width, height, tool_dia, stepover, depth, stepdown, feed_rate, 5.0, output);
    } else {
        std::cerr << "Error: Invalid mode. Use 'zigzag', 'offset', 'drill', or 'arc'.\n";
        return 1;
    }

    if (path.empty() || !ok) {
        std::cerr << "Error: Failed to generate toolpath.\n";
        return 1;
    }

    const std::string csv_output = replaceExtensionToCsv(output);
    if (!writeCSV(path, csv_output)) {
        std::cerr << "Error: Failed to write CSV file.\n";
        return 1;
    }

    const auto est = estimateMachiningTime(path, feed_rate, 5.0);
    std::cout << std::fixed << std::setprecision(2);
    std::cout << "Done! " << path.size() << " points -> " << output
              << " and " << csv_output << "\n";
    std::cout << "Feed distance: " << est.feed_distance_mm
              << " mm | Rapid distance: " << est.rapid_distance_mm
              << " mm | Estimated time: " << est.estimated_seconds << " s\n";
    return 0;
}