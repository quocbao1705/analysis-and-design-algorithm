#include <filesystem>
#include <fstream>
#include <iostream>
#include <random>
#include <string>
#include <vector>

namespace fs = std::filesystem;

// Tu dong tim thu muc goc cua project (noi chua ca "src" va "data")
fs::path getProjectRoot() {
    fs::path cur = fs::current_path();
    if (fs::exists(cur / "src") && fs::exists(cur / "data")) return cur;
    if (fs::exists(cur.parent_path() / "src") && fs::exists(cur.parent_path() / "data")) {
        return cur.parent_path();
    }
    return cur;
}

void writeMatrixPair(const fs::path& filepath, int n, std::mt19937& rng) {
    std::ofstream out(filepath);
    if (!out.is_open()) {
        std::cerr << "Loi: Khong the mo file " << filepath << "\n";
        return;
    }

    std::uniform_int_distribution<int> dist(-100, 100);

    out << n << "\n";
    for (int mat = 0; mat < 2; ++mat) {
        for (int i = 0; i < n; ++i) {
            for (int j = 0; j < n; ++j) {
                out << dist(rng) << (j + 1 < n ? " " : "");
            }
            out << "\n";
        }
    }
}

int main() {
    const fs::path outDir = getProjectRoot() / "data" / "matrix";
    fs::create_directories(outDir);

    std::mt19937 rng(42);
    const std::vector<int> sizes = {4, 8, 16, 32, 64, 128, 192, 256};

    for (int n : sizes) {
        fs::path file = outDir / ("matrix_n" + std::to_string(n) + ".txt");
        writeMatrixPair(file, n, rng);
        std::cout << "Da tao: " << file.filename().string() << "\n";
    }

    return 0;
}