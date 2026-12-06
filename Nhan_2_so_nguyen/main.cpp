// main.cpp — Chương trình chạy theo định dạng bài SPOJ MUL (Fast Multiplication).
//   Đầu vào : dòng 1 là N; N dòng sau, mỗi dòng gồm hai số nguyên X Y.
//   Đầu ra  : tích X*Y trên từng dòng.
//
// Cách dùng:
//   ./main              # mặc định dùng Karatsuba
//   ./main karatsuba
//   ./main classical
//   printf "2\n123 456\n99999 99999\n" | ./main
#include <iostream>
#include <string>

#include "big_integer.h"

int main(int argc, char** argv) {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    std::string algo = argc > 1 ? argv[1] : "karatsuba";
    if (algo != "karatsuba" && algo != "classical") {
        std::cerr << "Cách dùng: " << argv[0] << " [karatsuba|classical]\n";
        return 2;
    }

    int n = 0;
    std::cin >> n;
    std::string out;
    while (n-- > 0) {
        std::string x, y;
        std::cin >> x >> y;
        big_integer::Num a = big_integer::from_string(x), b = big_integer::from_string(y);
        big_integer::Num p = algo == "classical" ? big_integer::classical_multiply(a, b)
                                                 : big_integer::karatsuba_multiply(a, b);
        out += big_integer::to_string(p);
        out += '\n';
    }
    std::cout << out;
    return 0;
}
