// benchmark_integer.cpp — Đo thời gian và số phép toán của 2 giải thuật nhân số nguyên.
//
// Cách dùng:
//   ./benchmark_integer scale     <thư_mục_data> <file_csv_ra>
//        chạy trên các tệp test n<size>_<loại>_<k>.txt, ghi n, loại dữ liệu, giải thuật, thời gian, số phép nhân limb
//   ./benchmark_integer cutoff    <file_csv_ra>
//        đo Karatsuba với nhiều ngưỡng cutoff khác nhau (số chữ số cố định)
//   ./benchmark_integer crossover <file_csv_ra>
//        so sánh cổ điển / Karatsuba thuần túy / Karatsuba lai ở các n nhỏ để tìm điểm giao nhau
//
// "Phép toán cơ bản" = số phép nhân hai limb (limb là 4 chữ số thập phân), lấy từ g_basic_ops.
#include <algorithm>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <random>
#include <string>
#include <vector>

#include "big_integer.h"

namespace fs = std::filesystem;
using namespace big_integer;
using Clock = std::chrono::steady_clock;

static volatile long long g_sink = 0;  // chặn trình biên dịch loại bỏ phép tính

// Thời gian trung bình (ms) của f(). Lặp đến khi tổng >= 200 ms (tối thiểu 3 lần);
// nếu một lần đã > 500 ms thì chỉ chạy 1 lần.
template <class F>
static double measure_ms(F f) {
    double total = 0, first = 0;
    int runs = 0;
    while (true) {
        auto t0 = Clock::now();
        Num r = f();
        double t = std::chrono::duration<double, std::milli>(Clock::now() - t0).count();
        g_sink = g_sink + r.back();
        total += t;
        if (++runs == 1) first = t;
        int min_runs = first > 500 ? 1 : 3;
        if ((runs >= min_runs && total >= 200) || runs >= 20000) break;
    }
    return total / runs;
}

template <class F>
static long long count_ops(F f) {
    g_basic_ops = 0;
    Num r = f();
    g_sink = g_sink + r.back();
    return g_basic_ops;
}

static Num random_num(std::mt19937_64& rng, size_t digits) {
    std::string s(digits, '0');
    std::uniform_int_distribution<int> d(0, 9);
    s[0] = static_cast<char>('1' + d(rng) % 9);
    for (size_t i = 1; i < digits; ++i) s[i] = static_cast<char>('0' + d(rng));
    return from_string(s);
}

// Tên tệp n<size>_<loại>_<k>.txt -> (size, loại, k)
static bool parse_name(const std::string& stem, size_t& n, std::string& type, std::string& k) {
    size_t p1 = stem.find('_');
    size_t p2 = stem.find('_', p1 + 1);
    if (stem.empty() || stem[0] != 'n' || p1 == std::string::npos || p2 == std::string::npos)
        return false;
    n = std::stoul(stem.substr(1, p1 - 1));
    type = stem.substr(p1 + 1, p2 - p1 - 1);
    k = stem.substr(p2 + 1);
    return true;
}

static int run_scale(const fs::path& dir, const fs::path& out_path) {
    std::vector<fs::path> files;
    for (const auto& e : fs::directory_iterator(dir))
        if (e.path().extension() == ".txt") files.push_back(e.path());
    std::sort(files.begin(), files.end());

    std::ofstream out(out_path);
    out << "n,case_type,case_id,algorithm,time_ms,basic_ops\n";
    for (const fs::path& f : files) {
        size_t n = 0;
        std::string type, k;
        if (!parse_name(f.stem().string(), n, type, k)) continue;  // bỏ qua known_small.txt
        std::ifstream in(f);
        int T;
        std::string a, b, expected;
        in >> T >> a >> b >> expected;
        Num A = from_string(a), B = from_string(b);

        auto classic = [&] { return classical_multiply(A, B); };
        auto kara = [&] { return karatsuba_multiply(A, B); };
        out << n << ',' << type << ',' << k << ",classical," << measure_ms(classic) << ','
            << count_ops(classic) << '\n';
        out << n << ',' << type << ',' << k << ",karatsuba," << measure_ms(kara) << ','
            << count_ops(kara) << '\n';
        std::cout << "đã đo " << f.filename().string() << "\n" << std::flush;
    }
    return 0;
}

static int run_cutoff(const fs::path& out_path) {
    std::mt19937_64 rng(20261204ULL);  // seed cố định
    std::ofstream out(out_path);
    out << "n,algorithm,cutoff_limbs,time_ms,basic_ops\n";
    for (size_t n : {10000u, 100000u}) {
        Num A = random_num(rng, n), B = random_num(rng, n);
        auto classic = [&] { return classical_multiply(A, B); };
        out << n << ",classical,," << measure_ms(classic) << ',' << count_ops(classic) << '\n';
        for (size_t c : {2, 3, 4, 6, 8, 12, 16, 24, 32, 48, 64, 96, 128, 256, 512}) {
            auto kara = [&] { return karatsuba_multiply(A, B, c); };
            out << n << ",karatsuba," << c << ',' << measure_ms(kara) << ',' << count_ops(kara)
                << '\n';
        }
        std::cout << "đã đo cutoff với n = " << n << "\n" << std::flush;
    }
    return 0;
}

static int run_crossover(const fs::path& out_path) {
    std::mt19937_64 rng(20261204ULL);
    std::ofstream out(out_path);
    out << "n,algorithm,time_ms,basic_ops\n";
    for (size_t n : {40u, 80u, 160u, 240u, 320u, 480u, 640u, 960u, 1280u, 2560u, 5120u, 10240u, 20480u, 40960u, 81920u}) {
        Num A = random_num(rng, n), B = random_num(rng, n);
        auto classic = [&] { return classical_multiply(A, B); };
        auto pure = [&] { return karatsuba_multiply(A, B, MIN_CUTOFF); };
        auto hybrid = [&] { return karatsuba_multiply(A, B, DEFAULT_CUTOFF); };
        out << n << ",classical," << measure_ms(classic) << ',' << count_ops(classic) << '\n';
        out << n << ",karatsuba_pure," << measure_ms(pure) << ',' << count_ops(pure) << '\n';
        out << n << ",karatsuba_hybrid," << measure_ms(hybrid) << ',' << count_ops(hybrid) << '\n';
    }
    std::cout << "đã đo crossover\n";
    return 0;
}

int main(int argc, char** argv) {
    std::string mode = argc > 1 ? argv[1] : "";
    if (mode == "scale" && argc == 4) return run_scale(argv[2], argv[3]);
    if (mode == "cutoff" && argc == 3) return run_cutoff(argv[2]);
    if (mode == "crossover" && argc == 3) return run_crossover(argv[2]);
    std::cerr << "Cách dùng:\n"
              << "  " << argv[0] << " scale <thư_mục_data> <csv_ra>\n"
              << "  " << argv[0] << " cutoff <csv_ra>\n"
              << "  " << argv[0] << " crossover <csv_ra>\n";
    return 2;
}
