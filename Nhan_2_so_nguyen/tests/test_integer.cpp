// test_integer.cpp — Kiểm thử đúng đắn cho 2 giải thuật nhân số nguyên.
//
// Chạy:  ./test_integer [thư_mục_data]       (mặc định: thư mục data/ của project)
// Mỗi tệp trong data/*.txt có dạng: dòng 1 = số ca T; mỗi ca gồm 3 dòng: a, b, đáp án.
// Chương trình kiểm tra:
//   1. Các ví dụ của đề LeetCode 43 (Multiply Strings).
//   2. Mọi tệp trong data/: cả nhân cổ điển và Karatsuba phải ra đúng đáp án.
//   3. Karatsuba với nhiều ngưỡng cutoff khác nhau (2, 3, 5, 8, 32) đều phải đúng.
// Trả về 0 nếu mọi thứ đúng, khác 0 nếu có lỗi.
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "big_integer.h"
#include "leetcode43.h"

#ifndef DATA_DIR
#define DATA_DIR "data"
#endif

namespace fs = std::filesystem;
using namespace big_integer;
using Clock = std::chrono::steady_clock;

static int g_failures = 0;

static double ms_since(Clock::time_point t0) {
    return std::chrono::duration<double, std::milli>(Clock::now() - t0).count();
}

static void test_leetcode43() {
    struct Case { const char *a, *b, *expected; };
    const Case cases[] = {
        {"2", "3", "6"},
        {"123", "456", "56088"},
        {"0", "0", "0"},
        {"0", "123456789", "0"},
        {"9", "9", "81"},
        {"99999", "99999", "9999800001"},
    };
    Solution sol;
    int bad = 0;
    for (const Case& c : cases) {
        std::string got = sol.multiply(c.a, c.b);
        if (got != c.expected) {
            ++bad;
            std::cout << "  SAI: multiply(" << c.a << ", " << c.b << ") = " << got
                      << ", mong đợi " << c.expected << "\n";
        }
    }
    g_failures += bad;
    std::cout << "[LeetCode 43] " << (sizeof cases / sizeof cases[0]) << " ví dụ: "
              << (bad == 0 ? "PASS" : "FAIL") << "\n\n";
}

static void test_data_files(const fs::path& dir) {
    std::vector<fs::path> files;
    for (const auto& e : fs::directory_iterator(dir))
        if (e.path().extension() == ".txt") files.push_back(e.path());
    std::sort(files.begin(), files.end());
    if (files.empty()) {
        std::cout << "Không tìm thấy tệp test trong " << dir << " (chạy data/gen_tests.py trước)\n";
        ++g_failures;
        return;
    }

    std::printf("%-26s %5s %14s %14s  %s\n", "Tệp test", "Số ca", "Cổ điển (ms)",
                "Karatsuba (ms)", "Kết quả");
    int total_cases = 0;
    for (const fs::path& f : files) {
        std::ifstream in(f);
        int T = 0;
        in >> T;
        double t_classic = 0, t_kara = 0;
        int bad = 0;
        for (int i = 0; i < T; ++i) {
            std::string a, b, expected;
            in >> a >> b >> expected;
            Num A = from_string(a), B = from_string(b);

            auto t0 = Clock::now();
            Num p1 = classical_multiply(A, B);
            t_classic += ms_since(t0);

            t0 = Clock::now();
            Num p2 = karatsuba_multiply(A, B);
            t_kara += ms_since(t0);

            if (to_string(p1) != expected) ++bad;
            if (to_string(p2) != expected) ++bad;

            // Kiểm tra thêm: Karatsuba đúng với mọi ngưỡng cutoff (chỉ số nhỏ cho nhanh).
            if (a.size() <= 10000) {
                for (size_t cutoff : {2, 3, 5, 8, 32})
                    if (to_string(karatsuba_multiply(A, B, cutoff)) != expected) ++bad;
            }
        }
        total_cases += T;
        g_failures += bad;
        std::printf("%-26s %5d %14.3f %14.3f  %s\n", f.filename().string().c_str(), T,
                    t_classic, t_kara, bad == 0 ? "PASS" : "FAIL");
    }
    std::cout << "\nTổng cộng " << total_cases << " ca test trong " << files.size() << " tệp.\n";
}

int main(int argc, char** argv) {
    fs::path dir = argc > 1 ? argv[1] : DATA_DIR;
    test_leetcode43();
    test_data_files(dir);
    std::cout << (g_failures == 0 ? "KẾT QUẢ: TẤT CẢ ĐÚNG" : "KẾT QUẢ: CÓ LỖI") << "\n";
    return g_failures == 0 ? 0 : 1;
}
