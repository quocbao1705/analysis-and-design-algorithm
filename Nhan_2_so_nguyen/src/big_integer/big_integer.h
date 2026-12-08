// big_integer.h — Khai báo chung cho bài "Nhân hai số nguyên lớn".
//
// Biểu diễn: số nguyên không âm lưu trong vector các "limb" cơ số 10^4,
// limb thấp nhất nằm ở đầu vector (a[0] là hàng đơn vị).
//   Ví dụ 12345678 -> {5678, 1234}
//
// Hai giải thuật:
//   classical_multiply  (classical.cpp) : nhân cổ điển, Theta(n^2)
//   karatsuba_multiply  (karatsuba.cpp) : chia để trị, Theta(n^log2(3)) ~ n^1.585
#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdio>
#include <string>
#include <vector>

namespace big_integer {

using Num = std::vector<long long>;

constexpr long long BASE = 10000;       // cơ số của một limb
constexpr int BASE_DIGITS = 4;          // số chữ số thập phân trong một limb
constexpr size_t DEFAULT_CUTOFF = 32;   // ngưỡng mặc định (đơn vị: limb), xác định bằng thực nghiệm
constexpr size_t MIN_CUTOFF = 2;        // tách số 1-2 limb không có lợi, dùng nhân cổ điển

// Bộ đếm "phép toán cơ bản" = số phép nhân hai limb đã thực hiện.
// Dùng cho thực nghiệm (đồ thị theo số phép toán). Đặt về 0 trước khi đo.
inline long long g_basic_ops = 0;

// ---------- Hàm tiện ích dùng chung (inline) ----------

// Bỏ các limb 0 ở phần cao; luôn giữ ít nhất một limb.
inline void trim(Num& a) {
    while (a.size() > 1 && a.back() == 0) a.pop_back();
    if (a.empty()) a.push_back(0);
}

// Chuỗi chữ số thập phân -> Num
inline Num from_string(const std::string& s) {
    Num r;
    for (int i = static_cast<int>(s.size()); i > 0; i -= BASE_DIGITS) {
        int start = std::max(0, i - BASE_DIGITS);
        long long v = 0;
        for (int j = start; j < i; ++j) v = v * 10 + (s[j] - '0');
        r.push_back(v);
    }
    if (r.empty()) r.push_back(0);
    trim(r);
    return r;
}

// Num -> chuỗi chữ số thập phân (không có số 0 thừa ở đầu)
inline std::string to_string(Num a) {
    trim(a);
    std::string out = std::to_string(a.back());
    char buf[BASE_DIGITS + 8];
    for (int i = static_cast<int>(a.size()) - 2; i >= 0; --i) {
        std::snprintf(buf, sizeof buf, "%04lld", a[i]);
        out += buf;
    }
    return out;
}

// a + b
inline Num add(const Num& a, const Num& b) {
    Num r(std::max(a.size(), b.size()) + 1, 0);
    long long carry = 0;
    for (size_t i = 0; i < r.size(); ++i) {
        long long cur = carry;
        if (i < a.size()) cur += a[i];
        if (i < b.size()) cur += b[i];
        r[i] = cur % BASE;
        carry = cur / BASE;
    }
    trim(r);
    return r;
}

// a - b, yêu cầu a >= b
inline Num sub(const Num& a, const Num& b) {
    Num r(a.size(), 0);
    long long borrow = 0;
    for (size_t i = 0; i < a.size(); ++i) {
        long long cur = a[i] - borrow - (i < b.size() ? b[i] : 0);
        if (cur < 0) {
            cur += BASE;
            borrow = 1;
        } else {
            borrow = 0;
        }
        r[i] = cur;
    }
    trim(r);
    return r;
}

// ---------- Hai giải thuật nhân ----------

// Nhân cổ điển: nhân từng limb của a với từng limb của b, cộng dồn có nhớ. Theta(n*m).
Num classical_multiply(const Num& a, const Num& b);

// Karatsuba. Khi một trong hai số có số limb <= cutoff thì chuyển sang nhân cổ điển
// (phiên bản "lai"). cutoff = MIN_CUTOFF cho ra Karatsuba thuần túy (đệ quy gần tới tận đáy).
Num karatsuba_multiply(const Num& a, const Num& b, size_t cutoff = DEFAULT_CUTOFF);

}  // namespace big_integer
