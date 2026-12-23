#include <cmath>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

struct Point {
    double x;
    double y;
    double z;
};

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

bool writeGCode(const std::vector<Point>& path,
                double feed_rate,
                double safe_z,
                const std::string& filename) {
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
    out << "G1 Z" << path[0].z << " F" << feed_rate << "\n";

    for (std::size_t i = 1; i < path.size(); ++i) {
        if (std::abs(path[i].z - path[i - 1].z) > 1e-6) {
            out << "G0 Z" << safe_z << "\n";
            out << "G0 X" << path[i].x << " Y" << path[i].y << "\n";
            out << "G1 Z" << path[i].z << " F" << feed_rate << "\n";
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
        ok = writeGCode(path, feed_rate, 5.0, output);
    } else if (mode == "offset") {
        path = generateInwardOffset(width, height, tool_dia, stepover, depth, stepdown);
        ok = writeGCode(path, feed_rate, 5.0, output);
    } else if (mode == "drill") {
        const double margin = tool_dia;
        path = generateDrillPattern(width, height, margin, depth);
        ok = writeDrillGCode(path, feed_rate, 5.0, output);
    } else {
        std::cerr << "Hata: Gecersiz mod. 'zigzag', 'offset' veya 'drill' kullanin.\n";
        return 1;
    }

    if (path.empty() || !ok) {
        std::cerr << "Hata: Gecerli bir takim yolu uretilemedi.\n";
        return 1;
    }

    const std::string csv_output = replaceExtensionToCsv(output);
    if (!writeCSV(path, csv_output)) {
        std::cerr << "Hata: CSV dosyasi yazilamadi.\n";
        return 1;
    }

    std::cout << "Tamamlandi! " << path.size() << " nokta -> " << output << " ve " << csv_output << "\n";
    return 0;
}